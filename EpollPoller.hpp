#pragma once
#include"Poller.hpp"
#include"Timestamp.hpp"

#include<vector>
#include<sys/epoll.h>
/*
epoll的使用
epoll_create
epoll_ctl add/mod/del
epoll_wait
*/
class EPollPoller : public Poller
{
    public:
        EPollPoller(EventLoop *loop);
        ~EPollPoller() override;
        //重写基类的抽象方法
        TimeStamp poll(int timeoutMsg, ChannelList *activeChannels) override;
        void updateChannel(Channel *channel) override;
        void removeChannel(Channel *channel) override;

    private:
        static const int kInitEventListSize = 16;
        //填写活跃的链接
        void fillActiveChannels(int numEvents, ChannelList *activeChannels) const;
        //更新channel
        void update(int operation, Channel *channel);
        using EventList = std::vector<epoll_event>;

        int epollfd_;
        EventList events_;
};