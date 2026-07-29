#include<myMuduo/TcpServer.hpp>
#include<string>
class EchoServer
{
    public:
        EchoServer(EventLoop* loop,const InetAddress& addr,const std::string &name)
        :server_(loop,addr,name)
        ,loop_(loop)
        {
            server_.setConnectionCallback([this](const TcpConnectionPtr &conn)
                                          { onConnection(conn); });
            server_.setMessageCallback([this](const TcpConnectionPtr &conn, Buffer *buf, TimeStamp receiveTime)
         
            { onMessage(conn, buf, receiveTime); });
            server_.setThreadNum(3);
        }
        void start()
        {
            server_.start();
        }
    private:
        EventLoop *loop_;
        TcpServer server_;
        void onConnection(const TcpConnectionPtr& conn)
        {   
            if(conn->connected())
            {
                LOG_INFO("Conn UP:%s\n", conn->peerAddress().toIpPort().c_str());
            }
        }
        void onMessage(const TcpConnectionPtr&conn,Buffer* buf,TimeStamp receiveTime)
        {
            std::string msg = buf->retrieveAllAsString();
            conn->send(msg);
            conn->shutdown();
        }
        
};
int main()
{
    EventLoop loop;
    InetAddress addr(8888);
    EchoServer server(&loop, addr, "E-1");
    server.start();
    loop.loop();
    return 0;
}