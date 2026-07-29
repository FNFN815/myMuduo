#include"Acceptor.hpp"
#include"Logger.hpp"

#include <sys/socket.h>
#include <sys/types.h> 
#include<errno.h>
#include<unistd.h>

static int createNonblocking()
{
    int sockfd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, IPPROTO_TCP);
    if(sockfd<0)
    {
        LOG_FATAL("%s:%s:%d LISTEN SOCKET CREATE FATAL :%d \n", __FILE__, __FUNCTION__, __LINE__, errno);
    }
    return sockfd;
}

Acceptor::Acceptor(EventLoop *loop, const InetAddress &listenAddr, bool reuseport)
        :loop_(loop)
        ,acceptSocket_(createNonblocking())
        ,acceptChannel_(loop,acceptSocket_.fd())//socket
        ,listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(true);
    acceptSocket_.bindAddress(listenAddr);//bind
    acceptChannel_.setReadCallback([this](TimeStamp)
                                   { handleRead(); });
}
Acceptor::~Acceptor()
{
    acceptChannel_.disableAll();
    acceptChannel_.remove();

}

void Acceptor::listen()
{
    //std::cout << "Acceptor::listen begin" << std::endl;
    listenning_ = true;
    acceptSocket_.listen();
    acceptChannel_.enableReading();
    //std::cout << "Acceptor::listen end" << std::endl;
    LOG_INFO("Acceptor::listen end\n");
}
//listenfd有事件发生，新用户链接
void Acceptor::handleRead()
{
    InetAddress peerAddr;      
    int connfd = acceptSocket_.accept(&peerAddr);
    if(connfd>=0)
    {
        if(newConnectionCallback_)
        {
            newConnectionCallback_(connfd, peerAddr);//轮询找到subloop,唤醒，分发当前新客户channel
        }
        else
        {
            ::close(connfd);
        }
    }
    else
    {
         LOG_ERROR("%s:%s:%d ACCEPT ERROR :%d \n", __FILE__, __FUNCTION__, __LINE__, errno);
         if (errno==EMFILE)
         {
             LOG_FATAL("%s:%s:%d ACCEPT EMFILE ERROR :%d \n", __FILE__, __FUNCTION__, __LINE__, errno);
         }
         
    }
}