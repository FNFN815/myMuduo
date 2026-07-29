#include"TcpServer.hpp"


#include<strings.h>
#include<memory>
#include <cstdio>

static EventLoop* CheckLoopNotNull(EventLoop* loop)
{
    if(loop==nullptr)
    {
        LOG_FATAL("%s:%s:%d MAIN LOOP IS NULL \n", __FILE__, __FUNCTION__, __LINE__);
    }
    return loop;
}

TcpServer::TcpServer(EventLoop *loop, const InetAddress &listenAddr, const std::string &name, Option option)
    : loop_(CheckLoopNotNull(loop))
    , ipPort_(listenAddr.toIpPort())
    , name_(name)
    , acceptor_(new Acceptor(loop, listenAddr, option == kReusePort))
    , threadPool_(new EventLoopThreadPool(loop, name_)), connectioncallback_()
    , messagecallback_()
    , nextConnId_(1)
    ,started_(0)
{   
    //当有新用户连接时，会执行TcpServer::newConnection()
    acceptor_->setNewConnectionCallback(
        [this](int sockfd, const InetAddress &peerAddr)
        {
            newConnection(sockfd, peerAddr);
        });
    // acceptor_->setNewConnectionCallback(std::bind(TcpServer::newConnection
    //,this,std::placeholders::_1,std::placeholders::_2));
}
TcpServer::~TcpServer()
{
    for(auto &item:connections_)
    {   
        //局部的shared_ptr,出作用域后自动释放new TcpConnection 对象资源
        TcpConnectionPtr conn(item.second);
        item.second.reset();
        conn->getLoop()->runInLoop([conn]()
                                   { conn->connectDestroyed(); });
    }
}
//有一个新用户的连接，acceptor执行回调
void TcpServer::newConnection(int sockfd, const InetAddress &peerAddress)
{
    //轮询算法，选择一个subloop
    EventLoop *ioLoop = threadPool_->getNextLoop();
    char buf[64]{};
    snprintf(buf, sizeof buf, "-%s#%d", ipPort_.c_str(), nextConnId_);
    ++nextConnId_;
    std::string connName = name_ + buf;
    LOG_INFO("TcpServer::newConnection [%s] - new connection [%s] from %s\n"
        , name_.c_str()
        , connName.c_str()
        , peerAddress.toIpPort().c_str()
    );
    //通过sockfd获取绑定的本机ip,port
    sockaddr_in local;
    ::bzero(&local, sizeof local);
    socklen_t addrLen = sizeof local;
    if(::getsockname(sockfd,(sockaddr*)&local,&addrLen)<0)
    {
        LOG_ERROR("get local addr error %s :%s : %d", __FILE__, __FUNCTION__, __LINE__);
    }
    InetAddress localAddr(local);
    //根据连接成功的sockfd,chuangjianTcpConnection 对象
    TcpConnectionPtr conn(new TcpConnection(ioLoop,connName,sockfd,localAddr,peerAddress));
    connections_[connName] = conn;

    //下面的回调是用户设置的 tcpsever ->tcpconnection ->channnel -> poller ->channel
    conn->setConnectionCallback(connectioncallback_);
    conn->setMessageCallback(messagecallback_);
    conn->setWriteCompleteCallback(writecompletecallback_);
    conn->setCloseCallback([this](const TcpConnectionPtr& connPtr)
                           { removeConnection(connPtr); });
    ioLoop->runInLoop(std::bind(&TcpConnection::connectEstablished,conn));
    ioLoop->runInLoop([conn]()
                      { conn->connectEstablished(); });
}

void TcpServer::setThreadNum(int numThreads)
{
    threadPool_->setThread(numThreads);
}
void TcpServer::start()
{
    LOG_INFO("TcpServer::start started_:%d \n", (int)started_);
    if (started_++ == 0) // 防止tcpserver启动多次
    {
        threadPool_->start(threadinitcallback_);
        loop_->runInLoop([this]()
                         {   
                            LOG_INFO("About to call acceptor_->listen()\n");
                            acceptor_->listen(); });
        LOG_INFO("About to call acceptor_->listen()\n");
        // loop_->runInLoop(std::bind(&Acceptor::listen, acceptor_.get()));
    }

}
void TcpServer::removeConnection(const TcpConnectionPtr &conn)
{
    loop_->runInLoop([this,conn]()
                     { removeConnectionInLoop(conn); });
}
void TcpServer::removeConnectionInLoop(const TcpConnectionPtr &conn)
{
    LOG_INFO("TcpServer::removeConnectionInLoop[%s] connect [%s]\n", name_.c_str(), conn->name().c_str());
    connections_.erase(conn->name());
    EventLoop *ioLoop = conn->getLoop();
    ioLoop->queueInLoop([conn]()
                        { conn->connectDestroyed(); });
}