#pragma once

#include"nocopyable.hpp"
#include"InetAddress.hpp"
#include"Callbacks.hpp"
#include"Buffer.hpp"
#include"Timestamp.hpp"
#include"Socket.hpp"
#include"Channel.hpp"
#include"EventLoop.hpp"

#include<memory>
#include<string>
#include<atomic>
#include<string>





//tcpserver -->acceptor-->有新用户连接，通过accept函数得到connfd
//-->tcpconnection 设置回调-->channel-->poller-->channel回调操作
class TcpConnection : nocopyable,public std::enable_shared_from_this<TcpConnection>
{
    public:
        TcpConnection(EventLoop *loop,
                      const std::string &,
                      int sockfd,
                      const InetAddress &localAddr,
                      const InetAddress &peerAddr);
        ~TcpConnection();
        EventLoop *getLoop() const { return loop_; }
        const std::string &name() const { return name_; }
        const InetAddress &localAddress() const { return localAddr_; }
        const InetAddress &peerAddress() const { return peerAddr_; }
        bool connected() const { return  state_== kConnected; }
        bool disconnected() const { return state_ == kDisconnected; }
        //发送数据
        // void send(const void *message, int len);
        void send(const std::string& buf);
        // 关闭连接
        void shutdown();
        void setConnectionCallback(const ConnectionCallback &cb) { connectionCallback_ = cb; }
        void setMessageCallback(const MessageCallback &cb) { messageCallback_ = cb; }
        void setWriteCompleteCallback(const WriteCompleteCallback &cb) {writeCompleteCallback_ = cb; }
        void setHighWaterMarkCallback(const HighWaterMarkCallback &cb) {highWaterMarkCallback_= cb; }
        void setCloseCallback(const CloseCallback &cb) { closeCallback_ = cb; }
        //建立连接
        void connectEstablished();
        //销毁连接
        void connectDestroyed();
        enum StateE
        {
            kDisconnected,
            kConnecting,
            kConnected,
            kDisconnecting
        };
        void setState(StateE state)
        {
            state_ = state;
        }

    private:
            
        void handleRead(TimeStamp);
        void handleWrite();
        void handleClose();
        void handldeError();
        void sendInLoop(const void *message, size_t len);
        void shutdownInLoop();

        EventLoop *loop_; //->subloop
        const std::string name_;
        std::atomic_int state_;
        bool reading_;
        std::unique_ptr<Socket> socket_;
        std::unique_ptr<Channel> channel_;
        const InetAddress localAddr_;
        const InetAddress peerAddr_;
        ConnectionCallback connectionCallback_;
        MessageCallback messageCallback_;
        WriteCompleteCallback writeCompleteCallback_;
        CloseCallback closeCallback_;
        HighWaterMarkCallback highWaterMarkCallback_;
        size_t highWaterMark_;
        Buffer inputBuffer_;
        Buffer outputBuffer_;
};