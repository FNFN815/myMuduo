#include"EventLoop.hpp"
#include"Logger.hpp"
#include"Channel.hpp"
#include"Poller.hpp"

#include<sys/eventfd.h>
#include<unistd.h>
#include<fcntl.h>
#include<errno.h>
#include<memory>
//防止一个线程创建多个线程
__thread EventLoop *t_loopInThisThread = nullptr;
//定义默认的Poller IO复用接口的超时时间
const int kPollTimeMs = 10000;
//创建wakefd，用来通知唤醒subReactor处理新的channel
int createEventfd()
{
    int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if(evtfd<0)
    {
        LOG_FATAL("FAILED IN EVENTFD ERROR:%d \n", errno);
    }
    return evtfd;
}
EventLoop::EventLoop()
    : looping_(false)
    , quit_(false)
    , callingPendingFuctors_(false)
    , threadId_(CurrentThread::tid())
    , poller_(Poller::newDefaultPoller(this))
    , wakeupFd_(createEventfd())
    , wakeupChannel_(new Channel(this, wakeupFd_))
    
{
    LOG_DEBUG("EVENTLOOP CREATED %p in THREAD %d\n", this, threadId_);
    if(t_loopInThisThread)
    {
        LOG_FATAL("ANOTHER EVENTLOOP %p EXIST IN THIS THREAD %d \n", t_loopInThisThread, threadId_);
    }
    else
    {
        t_loopInThisThread = this;
    }
    //设置wakeupfd的事件类型以及发生事件后的回调操作
    wakeupChannel_->setReadCallback([this](TimeStamp) -> void
                                    { handleRead(); });
    //代替  wakeupChannel_->setReadCallback(std::bind(EventLoop::handleRead,this));
    //每一个eventloop都将监听wakeupchannel的EPOLLIN读事件
    wakeupChannel_->enableReading();
}
EventLoop::~EventLoop()
{
    wakeupChannel_->disableAll();
    wakeupChannel_->remove();
    ::close(wakeupFd_);
    t_loopInThisThread = nullptr;
}
void EventLoop::handleRead()
{
    uint64_t one = 1;
    ssize_t n = read(wakeupFd_, &one, sizeof one);
    if(n!=sizeof one)
    {
        LOG_ERROR("EVENTLOOP::HANDLEREAD() READS %ld BYTES INSTEAD OF 8", n);
    }
}
// 开启事件循环
void EventLoop::loop()
{
    looping_ = true;
    quit_ = false;
    LOG_INFO("EVENTLOOP %p START LOOPING\n", this);
    while(!quit_)
    {
        activeChannels_.clear();
        pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);
        for(Channel* channel:activeChannels_)
        {   
            //poller监听那些channel发生事件，然后上报eventloop,通知channel处理相应事件
            channel->handleEvent(pollReturnTime_);
        }
        //执行当前EventLoop事件循环的回调操作 :subloop被唤醒之前，mainloop注册的回调
        doPendingFuctors();
    }
    LOG_INFO("EVENTLOOP %p STOP LOOPING \n", this);
    looping_ = false;

}
// 退出事件循环
//1.loop在自己的线程中调用quit
//2.在非loop的线程调用loop的quit
void EventLoop::quit()
{   
    //1.
    quit_ = true;
    //2.
    if(!isInLoopThread())
    {   
        wakeup();
    }
}
// 在当前loop中执行cb
void EventLoop::runInLoop(Functor cb) 
{
    if(isInLoopThread())//在当前loop线程中执行
    {
        cb();
    }
    else//非loop线程中执行,唤醒loop所在线程
    {
        queueInLoop(cb);
    }
}
// 把cb放入队列中，唤醒loop所在线程
void EventLoop::queueInLoop(Functor cb) 
{  
    {
        std::unique_lock<std::mutex> lock(mutex_);
        pendingFuctors_.emplace_back(cb);
    }
    //唤醒相应执行回调操作的loop线程
    if(!isInLoopThread()||callingPendingFuctors_)//当前loop正在执行回调，但是又有了新的回调，直接从wait中唤醒
    {
        wakeup();
    }
}
// eventloop 方法->poller 方法
void EventLoop::updateChannel(Channel *channel)
{
    poller_->updateChannel(channel);
}
void EventLoop::removeChannel(Channel *channel)
{
    poller_->removeChannel(channel);
}
bool EventLoop::hasChannel(Channel *channel)
{
    return poller_->hasChannel(channel);
}
// 唤醒loop所在的线程 先wakeupfd_写一个数据，wakeupfd_发生读事件，当前loop线程唤醒
void EventLoop::wakeup()
{
    uint64_t one = 1;
    ssize_t n = ::write(wakeupFd_, &one, sizeof one);
    if(n!=sizeof one)
    {
        LOG_ERROR("EVENTLOOP::WAKEUP() WRITE %lu BYTES INSTEAD OF 8\n", n);
    }
}
// 执行回调
void EventLoop::doPendingFuctors() 
{
    std::vector<Functor> functors;
    callingPendingFuctors_ = true;
    {
        std::unique_lock<std::mutex> lock(mutex_);//一次性读完pendingFuctor,降低争夺锁时的时间
        functors.swap(pendingFuctors_);

    }
    for(const Functor& functor:functors)
    {
        functor();//执行当前loop需要执行的回调操作
    }
    callingPendingFuctors_ = false;
}