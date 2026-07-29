#pragma once
#include"nocopyable.hpp"
#include"Timestamp.hpp"


#include<vector>
#include<unordered_map>
//muduo库多路事件分发器的核心IO复用模块
class Channel;
class EventLoop;
class Poller : nocopyable
{
public:
    using ChannelList = std::vector<Channel *>;
    Poller(EventLoop *loop);
    virtual ~Poller();
    //给所有IO复用的保留统一的接口
    virtual TimeStamp poll(int timeout,ChannelList* activeChannels)=0;
    virtual void updateChannel(Channel* channel)=0;
    virtual void removeChannel(Channel *channel)=0;
    //判断channel是否在当前Poller中
    virtual bool hasChannel(Channel *channel) const;
    //eventloop 可以通过该接口获取默认的IO复用的具体实现
    static Poller *newDefaultPoller(EventLoop *loop);

protected:
    //map的key ：sockfd value:fd所属的chanel通道类型
    using ChannelMap = std::unordered_map<int, Channel *>;
    ChannelMap channels_;

private:
    EventLoop *ownerLoop_;//定义poller所属的事件循环eventloop
};