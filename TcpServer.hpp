#pragma once

#include"nocopyable.hpp"
#include"EventLoop.hpp"
#include"Acceptor.hpp"
#include"InetAddress.hpp"
#include"EventLoopThreadPool.hpp"
#include"Callbacks.hpp"
#include"Logger.hpp"
#include"TcpConnection.hpp"
#include"Buffer.hpp"

#include<functional>
#include<string>
#include<memory>
#include<atomic>
#include<unordered_map>

//对外的服务器使用的类
class TcpServer:nocopyable
{
    public:
        using ThreadInitCallback = std::function<void(EventLoop *loop)>;
        enum Option
        {
            kNoReusePort,
            kReusePort
        };
        TcpServer(EventLoop *loop, const InetAddress &listenAddr,const std::string& name ,Option=kNoReusePort);
        ~TcpServer();
        //设置底层subloop个数
        void setThreadNum(int numThreads);
        void setThreadInitCallback(const ThreadInitCallback &cb) { threadinitcallback_ = cb; }
        void start();
        void setConnectionCallback(const ConnectionCallback &cb) { connectioncallback_ = cb; }
        void setMessageCallback(const MessageCallback &cb) { messagecallback_ = cb; }
        void setWriteCompleteCallback(const WriteCompleteCallback &cb) { writecompletecallback_ = cb; }


    private:
        void newConnection(int sockfd, const InetAddress &peerAddress);
        void removeConnection(const TcpConnectionPtr &conn);
        void removeConnectionInLoop(const TcpConnectionPtr &conn);
        using ConnectionMap = std::unordered_map<std::string, TcpConnectionPtr>;
        EventLoop *loop_;
        const std::string ipPort_;
        const std::string name_;
        std::unique_ptr<Acceptor> acceptor_;//mainloop中，监听新连接
        std::shared_ptr<EventLoopThreadPool> threadPool_;
        ConnectionCallback connectioncallback_;//有新连接的回调
        MessageCallback messagecallback_;//有读写消息的回调
        WriteCompleteCallback writecompletecallback_;//消息发送完的回调
        ThreadInitCallback threadinitcallback_;//loop线程初始化的回调
        std::atomic_int started_;
        int nextConnId_;
        ConnectionMap connections_;
};