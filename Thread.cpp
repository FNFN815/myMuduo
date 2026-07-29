#include"Thread.hpp"
#include"CurrentThread.hpp"

#include<semaphore.h>
#include <cstdio>

std::atomic_int Thread::numCreated_{0};

Thread::Thread(ThreadFunc func, const std::string &name )
    : started_(false)
    , joined_(false)
    , tid_(0)
    , func_(std::move(func))
    , name_(name)
{
    setDefaultName();
}
Thread::~Thread()
{
    if(started_&&!joined_)
    {
        thread_->detach();
    }
}

void Thread::start()
{
    started_ = true;
    sem_t sem;
    sem_init(&sem, false, 0);
    // 开启线程
    thread_ = std::make_shared<std::thread>([this,&sem]{ 
                                                            
            //获取线程tid
            tid_ =CurrentThread::tid();
            sem_post(&sem);
            // 开启一个新线程，专门执行改线程函数
            func_(); 
        });
    //等待获取上面创建的新线程tid
    sem_wait(&sem);
    sem_destroy(&sem);
}
void Thread::join()
{
    joined_ = true;
    thread_->join();
}

void Thread::setDefaultName()
{
    int num = ++numCreated_;
    if(name_.empty())
    {
        char buf[32]{};
        snprintf(buf, sizeof buf, "Thread:%d", num);
        name_ = buf;
    }
}