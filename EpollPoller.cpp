#include"EpollPoller.hpp"
#include"Logger.hpp"
#include"Channel.hpp"

#include<errno.h>
#include<unistd.h>
#include<string.h>
//channel 未添加到poller
const int kNew = -1;//channel index_ 初始-1
//channel 添加到poller
const int kAdded = 1;
//channel 从poller删除
const int kDeleted = 2;
EPollPoller::EPollPoller(EventLoop *loop)
:Poller(loop)
,epollfd_(::epoll_create1(EPOLL_CLOEXEC))
,events_(kInitEventListSize)//vector<epoll_event>
{
    if(epollfd_<0)
    {
        LOG_FATAL("EPOLLPOLLER::EPOLLPOLLER create error:%d \n",errno);
    }
}
EPollPoller::~EPollPoller()
{
    ::close(epollfd_);
}
// 重写基类的抽象方法
TimeStamp EPollPoller:: poll(int timeoutMsg, ChannelList *activeChannels) 
{   
    //应该用LOG_DEBUG
    LOG_INFO("func=%s -> fd total count: %lu\n",__FUNCTION__ ,channels_.size());
    int numEvents=::epoll_wait(epollfd_,&*events_.begin(),static_cast<int>(events_.size()),timeoutMsg);
    int saveErrno = errno;
    TimeStamp now(TimeStamp::now());
    if(numEvents>0)
    {
        LOG_INFO("%d EVENTS HAPPENED :\n", numEvents);
        fillActiveChannels(numEvents, activeChannels);
        if (numEvents == static_cast<int>(events_.size()))
        {
            events_.resize(events_.size() * 2);
        }
    }
    else if(numEvents==0)
    {
        LOG_DEBUG("%s timeout\n", __FUNCTION__);
    }
    else
    {
        if(saveErrno!=EINTR)
        {
            errno = saveErrno;
            LOG_ERROR("EPOLLPOLLER::POLL()\n");
        }
    }
    return now;
}
//channel update remove->eventloop update remove channel->poller
void EPollPoller::updateChannel(Channel *channel) 
{
    const int index = channel->index();
    LOG_INFO("func=%s ,FD=%d, EVENTS=%d, INDEX=%d\n",__FUNCTION__,channel->fd(), channel->events(), index);
    if(index==kNew||index==kDeleted)
    {
        if(index==kNew)
        {
            int fd = channel->fd();
            if(index==kNew)
            {
                channels_[fd] = channel;
            }
            channel->set_index(kAdded);
            update(EPOLL_CTL_ADD, channel);
        }
        else
        {
            int fd = channel->fd();
            if(channel->isNoneEvent())
            {
                update(EPOLL_CTL_DEL, channel);
                channel->set_index(kDeleted);
            }
            else
            {
                update(EPOLL_CTL_MOD, channel);
            }
        }
    }
}
//从poller中删除channel
void EPollPoller::removeChannel(Channel *channel) 
{
    int fd = channel->fd();
    channels_.erase(fd);
    int index = channel->index();
    LOG_INFO("func=%s ,FD=%d, EVENTS=%d, INDEX=%d\n",__FUNCTION__,channel->fd(), channel->events(), index);
    if(index==kAdded)
    {
        update(EPOLL_CTL_DEL, channel);
    }
    channel->set_index(kNew);
}
// 填写活跃的链接
void EPollPoller::fillActiveChannels(int numEvents, ChannelList *activeChannels) const
{
    for (int i = 0; i < numEvents;++i)
    {
        Channel *channel = static_cast<Channel*>(events_[i].data.ptr);
        channel->set_revents(events_[i].events);
        activeChannels->push_back(channel);//eventloop得到poller返回的发生事件发生的channel列表
    }
}
// 更新channel
void EPollPoller::update(int operation, Channel *channel)
{
    epoll_event event; 
    int fd = channel->fd();
    memset(&event, 0, sizeof(event));
    //event.data.fd = fd;
    event.events = channel->events();
    event.data.ptr = channel;
   

    if(::epoll_ctl(epollfd_,operation,fd,&event)<0)
    {
        if(operation==EPOLL_CTL_DEL)
        {
            LOG_ERROR("EPOLL_CTL DEL ERROR: %d\n", errno);
        }
        else
        {
            LOG_FATAL("EPOLL_CTL ADD/MOD ERROR:%d\n", errno);
        }
    }

}