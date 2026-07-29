#include"Channel.hpp"
#include"EventLoop.hpp"
#include"Logger.hpp"

#include<sys/epoll.h>
const int Channel::kNoneEvent = 0;                  // 没有感兴趣的事情
const int Channel::kReadEvent = EPOLLIN | EPOLLPRI; // 对读事件感兴趣
const int Channel::kWriteEvent = EPOLLOUT;          // 对写事件感兴趣
Channel::Channel(EventLoop *loop, int fd)
    :loop_(loop)
    ,fd_(fd)
    ,events_(0)
    ,revents_(0)
    ,index_(-1)
    ,tied_(false)
    {}
Channel::~Channel(){}
void Channel:: tie(const std::shared_ptr<void> &obj)
{
    tie_ = obj;
    tied_ = true;
}
//当改变channel所表示的fd的事件后，需要update在poller更新
void Channel::update()
{
    // 通过channel所属的eventloop,调用poller的相应方法，注册fd的事件
    
    loop_->updateChannel(this);
    
   
}
//在channel所属的eventloop中删除当前的channel(没有事件)
void Channel::remove()
{
    loop_->removeChannel(this);
    
}
//fd得到poller通知处理事件
void Channel::handleEvent(TimeStamp receiveTime)
{
    std::shared_ptr<void> guard;
    if(tied_)
    {
        guard = tie_.lock();
        if(guard)
        {
            handleEventWithGrand(receiveTime);
        }
    }
    else
    {
        handleEventWithGrand(receiveTime);
    }
}
//根据poller通知的channel发生的事件，由channel调用相应的回调操作
void Channel::handleEventWithGrand(TimeStamp receiveTime)
{
    LOG_INFO("channel handleEvent revents: %d", revents_);
    if ((revents_ & EPOLLHUP) && !(revents_ & EPOLLIN))
    {
        if(closeCallback_)
        {
            closeCallback_();
        }
    }
    if(revents_&EPOLLERR)
    {
        if(errorCallback_)
        {
            errorCallback_();
        }
    }
    if(revents_&(EPOLLIN|EPOLLPRI))
    {
        if(readCallback_)
        {
            readCallback_(receiveTime);
        }
    }
    if(revents_&EPOLLOUT)
    {
        if(writeCallback_)
        {
            writeCallback_();
        }
    }
}