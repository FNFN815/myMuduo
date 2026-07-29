#include"Socket.hpp"
#include"Logger.hpp"

#include <sys/socket.h>
#include <sys/types.h> 
#include <unistd.h>
#include<strings.h>
#include <netinet/tcp.h>
#include<errno.h>
#include<string.h>
#include<iostream>

Socket::~Socket()
{
    close(sockfd_);
}
void Socket::bindAddress(const InetAddress &localaddr)
{
    if(0!=::bind(sockfd_,(sockaddr*)localaddr.getSockAddr(),sizeof(sockaddr_in) ))
    {
        LOG_FATAL("BIND SOCKFD:%d FAIL reason:%s\n", sockfd_,strerror(errno));
    }
}
void Socket::listen()
{
    if(0!=::listen(sockfd_,1024))
    {
        //std::cout << "LISTEN SOCKFD:%d FAIL \n"<< std::endl;
        LOG_FATAL("LISTEN SOCKFD:%d FAIL \n", sockfd_);
    }
    else
    {   
       // std::cout << "LISTEN SOCKFD:%d SUCCESS \n" << std::endl;
        LOG_INFO("LISTEN SOCKFD:%d SUCCESS \n", sockfd_);
    }
}
int Socket::accept(InetAddress *peeraddr)
{
    sockaddr_in addr;
    socklen_t len = sizeof addr;
    bzero(&addr, sizeof addr);
    int connfd = ::accept4(sockfd_, (sockaddr *)&addr, &len,SOCK_NONBLOCK|SOCK_CLOEXEC);
    if(connfd>=0)
    {
        peeraddr->setSockAddr(addr);
    }
    return connfd;
}
void Socket::shutdownWrite()
{
    if(::shutdown(sockfd_,SHUT_WR)<0)
    {
        LOG_ERROR("SHUTDOWN WRITE ERROR");
    }
}
void Socket::setTcpDelay(bool on)
{
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, IPPROTO_TCP, TCP_NODELAY, &optval, static_cast<socklen_t>(sizeof optval));
}
void Socket::setReuseAddr(bool on)
{
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &optval, static_cast<socklen_t>(sizeof optval));
}
void Socket::setReusePort(bool on)
{
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &optval, static_cast<socklen_t>(sizeof optval));
}
void Socket::setKeepAlive(bool on)
{
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, SOL_SOCKET,SO_KEEPALIVE, &optval, static_cast<socklen_t>(sizeof optval));
}