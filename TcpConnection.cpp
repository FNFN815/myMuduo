#include"TcpConnection.hpp"
#include"Logger.hpp"


#include<errno.h>
#include <sys/socket.h>
#include <sys/types.h> 
#include <unistd.h>
#include<strings.h>
#include <netinet/tcp.h>

static EventLoop* CheckLoopNotNull(EventLoop* loop)
{
    if(loop==nullptr)
    {
        LOG_FATAL("%s:%s:%d TcpConnection LOOP IS NULL \n", __FILE__, __FUNCTION__, __LINE__);
    }
    return loop;
}

TcpConnection::TcpConnection(EventLoop *loop,
                      const std::string &nameArg,
                      int sockfd,
                      const InetAddress &localAddr,
                      const InetAddress &peerAddr)
                      :loop_(CheckLoopNotNull(loop))
                      ,name_(nameArg)
                      ,state_(kConnecting)
                      ,reading_(true)
                      ,socket_(new Socket(sockfd))
                      ,channel_(new Channel(loop,sockfd))
                      ,localAddr_(localAddr)
                      ,peerAddr_(peerAddr)
                      ,highWaterMark_(64*1024*1024)//64M
{   
    //给channel设置相应的回调函数，poller给channel通知感兴趣的事件发生，channel执行回调操作
    channel_->setReadCallback([this](TimeStamp time)
                              { handleRead(time); });
    channel_->setWriteCallback([this]()
                               { handleWrite(); });
    channel_->setCloseCallback([this]()
                               { handleClose(); });
    channel_->setErrorCallback([this]()
                               { handldeError(); });
    LOG_INFO("TcpConnection::ctor[%s] at fd=%d\n", name_.c_str(), sockfd);
    socket_->setKeepAlive(true);
}
TcpConnection::~TcpConnection()
{
     LOG_INFO("TcpConnection::ctor[%s] at fd=%d state=%d\n", name_.c_str(), channel_->fd(),(int)state_);
}
void TcpConnection::handleRead(TimeStamp receiveTime)
{
    int saveErrno = 0;
    ssize_t n = inputBuffer_.readFd(channel_->fd(),&saveErrno);
    if(n>0)
    {
        //已经建立连接的用户有可读事件发生，调用用户传入的回调操作
        messageCallback_(shared_from_this(), &inputBuffer_, receiveTime);
    }
    else if(n==0)
    {
        handleClose();
    }
    else
    {
        errno = saveErrno;
        LOG_ERROR("TcpConnection::handleRead error");
        handldeError();
    }
}
void TcpConnection::handleWrite()
{   
    int saveErrno = 0;
    if(channel_->isWriting())
    {

        ssize_t n = outputBuffer_.writeFd(channel_->fd(), &saveErrno);
        if(n>0)
        {
            outputBuffer_.retrieve(n);
            if(outputBuffer_.readableBytes()==0)
            {
                channel_->disableWriting();
                if(writeCompleteCallback_)
                {
                    loop_->queueInLoop([this]()
                                       { writeCompleteCallback_(shared_from_this()); });
                }
                if(state_==kDisconnecting)
                {
                    shutdownInLoop();
                }
            }
        }
        else
        {
            LOG_ERROR("TcpConnection::handleWrite error\n");
        }
    }
    else
    {
        LOG_ERROR("TcpConnection fd=%d is down ,no more writing \n",channel_->fd());
    }
}
void TcpConnection::handleClose()
{
    LOG_INFO("TcpConnection::handleClose fd=%d state:%d", channel_->fd(), (int)state_);
    setState(kDisconnected);
    channel_->disableAll();
    TcpConnectionPtr connPtr(shared_from_this());
    connectionCallback_(connPtr);//执行连接关闭回调
    closeCallback_(connPtr);//关闭连接的回调
}
void TcpConnection::handldeError()
{
    int optval;
    socklen_t optlen = sizeof optval;
    int err = 0;
    if (::getsockopt(channel_->fd(), SOL_SOCKET, SO_ERROR, &optval, &optlen))
    {
        err = errno;

    }
    else
    {
        err = optval;
    }
    LOG_ERROR("TcpConnection::handldeError name:%s - SO_ERROR:%d \n",name_.c_str(),err);
}


// 发送数据

void TcpConnection::send(const std::string& buf)
{
    if(state_==kConnected)
    {
        if(loop_->isInLoopThread())
        {
            sendInLoop(buf.c_str(),buf.size());
        }
        else
        {
            loop_->runInLoop([this,buf]()
                             { sendInLoop(buf.c_str(), buf.size()); });
        }
    }
}
//发送数据，应用写的快，内核发送慢，需要把发送数据放入缓冲区，设置水位回调
void TcpConnection::sendInLoop(const void *data, size_t len)
{
    ssize_t nwrote = 0;
    ssize_t remaining = len;
    bool faultError = false;
    if(state_==kDisconnected)
    {
        LOG_INFO("disconnected, give up writing \n");
        return;
    }
    //channel第一次写数据,而且缓冲区没有数据
    if(!channel_->isWriting()&&outputBuffer_.readableBytes()==0)
    {
        nwrote = ::write(channel_->fd(), data, len);
        if(nwrote>=0)
        {
            remaining = len - nwrote;
            if(nwrote==0&&writeCompleteCallback_)
            {   //数据全部发送，不需要给channel设置epollout
                loop_->queueInLoop([this]()
                                   { writeCompleteCallback_(shared_from_this()); });
            }
        }
        else
        {
            nwrote = 0;
            if(errno!=EWOULDBLOCK)
            {
                LOG_ERROR("TcpConnection::sendInLoop\n");
                if(errno==EPIPE||errno==ECONNRESET)
                {
                    faultError = true;
                }
            }
        }
    }
    // 说明当前这一次write，并没有把数据全部发送出去，剩余的数据需要保存到缓冲区当中，然后给channel
    // 注册epollout事件，poller发现tcp的发送缓冲区有空间，会通知相应的sock-channel，调用writeCallback回调方法
    //也就是调用tcpconnection::handlewrite方法，把缓冲区数据全部发送
    if(!faultError&&remaining>0)
    {   
        //目前缓冲区待发送的数据长度
        size_t oldLen = outputBuffer_.readableBytes();
        if(oldLen+remaining>=highWaterMark_&&oldLen<highWaterMark_)
        {
            loop_->queueInLoop([this,oldLen,remaining]()
                               { highWaterMarkCallback_(shared_from_this(), oldLen + remaining); });
        }
        outputBuffer_.append((char *)data + nwrote, remaining);
        if(!channel_->isWriting())
        {
            channel_->enableWriting();//注册channel写事件,否则poller不会给channel通知epollout
        }
    }
}
// 建立连接
void TcpConnection::connectEstablished()
{
    setState(kConnected);
    channel_->tie(shared_from_this());
    channel_->enableReading();//先poller注册channel的读事件 --epollin
    //新连接建立执行回调
    connectionCallback_(shared_from_this());
}
// 销毁连接
void TcpConnection::connectDestroyed()
{
    if(state_==kConnected)
    {
        setState(kDisconnected);
        //把channel感兴趣的事情从poller 删除
        channel_->disableAll();
        connectionCallback_(shared_from_this());
    }
    channel_->remove();//把channel从poller中删除
}
// 关闭连接
void TcpConnection::shutdown()
{
    if(state_==kConnected)
    {
        setState(kDisconnecting);
        loop_->runInLoop([this]()
                         { shutdownInLoop(); });
    }
}
void TcpConnection::shutdownInLoop()
{
    if(!channel_->isWriting())
    {
        socket_->shutdownWrite();
    }
}