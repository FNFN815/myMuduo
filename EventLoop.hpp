#pragma once
#include"nocopyable.hpp"
#include"Timestamp.hpp"
#include"CurrentThread.hpp"

#include<functional>
#include<vector>
#include<atomic>
#include<memory>
#include<mutex>

class Channel;
class Poller;

// 事件循环类包括Channel,Poller
class EventLoop:nocopyable
{
    public:
        using Functor = std::function<void(void)>;
       
        EventLoop();
        ~EventLoop();
        //开启事件循环
        void loop();
        //退出事件循环
        void quit();
        TimeStamp pollReturnTime() { return pollReturnTime_; }
        //在当前loop中执行cb
        void runInLoop(Functor cb);
        // 把cb放入队列中，唤醒loop所在线程
        void queueInLoop(Functor cb);
        // 唤醒loop所在的线程
        void wakeup();
        //eventloop 方法->poller 方法
        void updateChannel(Channel *channel);
        void removeChannel(Channel *channel);
        bool hasChannel(Channel *channel);
        //判断eventloop对象是否在自己的线程里面
        bool isInLoopThread() const { return threadId_ == CurrentThread::tid(); }

    private:
        void handleRead();//wakeup
        void doPendingFuctors();//执行回调
        using ChannelList = std::vector<Channel *>;
        std::atomic_bool looping_; // 原子操作
        std::atomic_bool quit_;    // 退出循环

        const pid_t threadId_;     // 记录当前loop所在线程的id
        TimeStamp pollReturnTime_; // poller返回发生事件的channels的时间点
        std::unique_ptr<Poller> poller_;
        int wakeupFd_; // 当mainloop获取一个新用户的channel，通过轮询选择subloop,通过该成员唤醒
        std::unique_ptr<Channel> wakeupChannel_;
        ChannelList activeChannels_;

        std::atomic_bool callingPendingFuctors_; // 标识当前loop是否有需要执行的回调操作
        std::vector<Functor> pendingFuctors_;//存储loop所有的回调操作
        std::mutex mutex_;//用来包含vector的线程安全
};
