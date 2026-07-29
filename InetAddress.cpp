#include"InetAddress.hpp"

#include <arpa/inet.h>
#include<strings.h>
#include<string.h>


 InetAddress::InetAddress(uint16_t port, std::string ip ) {
    bzero(&addr_, sizeof(addr_));
    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(port);
    addr_.sin_addr.s_addr = inet_addr(ip.c_str());
}

std::string InetAddress::toIp() const {
    char buf[64]{};
    ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
    return buf;
}
std::string InetAddress::toIpPort() const {
     char buf[64]{};
   
    if( ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf))==nullptr)
    {
        return {};
    }
    std::string ip_port{};
    ip_port.reserve(64);
    ip_port.append(buf);
    ip_port.push_back(':');
    uint16_t port =ntohs(addr_.sin_port) ;
    ip_port.append(std::to_string(port));
    return ip_port;
}
int16_t InetAddress::toPort() const {
    return ntohs(addr_.sin_port);
}
