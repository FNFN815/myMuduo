#pragma once

#include"nocopyable.hpp"
#include"Socket.hpp"
#include"Channel.hpp"

#include<functional>

class EventLoop;
class InetAddress;

class Acceptor:nocopyable
{
    public:
        using NewConnectionCallback = std::function < void(int sockfd, const InetAddress &)>;
        Acceptor(EventLoop *loop, const InetAddress &listenAddr, bool reuseport);
        ~Acceptor();
        void setNewConnectionCallback(const NewConnectionCallback& cb)
        {
            newConnectionCallback_ = cb;
        
        }
        bool listenning() const { return listenning_; }
        void listen();

    private:
        void handleRead();
        EventLoop *loop_; // accpetor使用用户定义的baseloop
        Socket acceptSocket_;
        Channel acceptChannel_;
        NewConnectionCallback newConnectionCallback_;
        bool listenning_;
};