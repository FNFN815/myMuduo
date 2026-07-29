#include"Poller.hpp"
#include"Channel.hpp"

Poller::Poller(EventLoop* loop)
    :ownerLoop_(loop){}
Poller::~Poller() = default;
bool Poller::hasChannel(Channel* channel) const
{
    auto it = channels_.find(channel->fd());
    return it != channels_.end() && channel == it->second;
}