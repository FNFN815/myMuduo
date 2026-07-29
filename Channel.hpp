#pragma once
#include"nocopyable.hpp"
#include"Timestamp.hpp"


#include<functional>
#include<memory>
//channel 理解是通道，封装socketfd ,event(感兴趣的事情)如 EPOLLIN ,EPOLLOUT
//以及poller返回的具体事件
class EventLoop;
class TimeStamp;
class Channel : nocopyable
{
public:
    using EventCallback = std::function<void()>;
    using ReadCallback = std::function<void(TimeStamp)>;
    Channel(EventLoop *loop, int fd);
    ~Channel();
    //fd得到poller通知后，处理事件
    void handleEvent(TimeStamp receiveTime);
    // 设置回调函数
    void setReadCallback(ReadCallback cb)   { readCallback_ = std::move(cb);  }
    void setWriteCallback(EventCallback cb) { writeCallback_ = std::move(cb); }
    void setCloseCallback(EventCallback cb) { closeCallback_ = std::move(cb); }
    void setErrorCallback(EventCallback cb) { errorCallback_ = std::move(cb); }
    //防止当channel被手动remove，仍在执行remove操作
    void tie(const std::shared_ptr<void> &);

    int fd() const { return fd_; }
    int events() const { return events_; }
    void set_revents(int revt) { revents_ = revt; }
    bool isNoneEvent() { return events_ == kNoneEvent; }
    //设置fd相应的事件
    void enableReading() { events_ |= kReadEvent;update();}
    void disableReading() { events_ &= ~kReadEvent;update();}
    void enableWriting() { events_ |= kWriteEvent;update();}
    void disableWriting() { events_ &= ~kWriteEvent;update();}
    void disableAll() { events_ = kNoneEvent;update();}
    //返回相应状态
    bool isNoneEvent() const { return events_ == kNoneEvent; }
    bool isReading() const { return events_ & kReadEvent; }
    bool isWriting() const { return events_ & kWriteEvent; }

    int index() const { return index_; }
    void set_index(int index) { index_ = index; }

    //one loop per thread
    EventLoop *ownerLoop() { return loop_; }
    void remove();

private: 
    void update();
    void handleEventWithGrand(TimeStamp receiveTime);
    static const int kNoneEvent;  // 没有感兴趣的事情
    static const int kReadEvent;  // 对读事件感兴趣
    static const int kWriteEvent; // 对写事件感兴趣
    EventLoop *loop_;             // 事件循环
    const int fd_;                // fd,poller监听的对象
    int events_;                  // 注册fd，感兴趣的事件
    int revents_;                 // poller 返回具体的事件
    int index_;
    std::weak_ptr<void> tie_;     // 监听对象的存活
    bool tied_;
    //channel可以知道fd最终发生的具体事件revents_，所以由它调用相应的事件回调
    ReadCallback readCallback_;
    EventCallback writeCallback_;
    EventCallback closeCallback_;
    EventCallback errorCallback_;
};