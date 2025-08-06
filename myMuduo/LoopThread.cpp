#include "LoopThread.hpp"
#include "EventLoop.hpp"

LoopThread::LoopThread()
    :loop_(nullptr), loopthread_(thread(&LoopThread::ThreadEntry, this))
{

}

EventLoop* LoopThread::GetLoop()
{
    EventLoop* loop = nullptr;
    {
        unique_lock<mutex> lock(mtx_);
        cond_.wait(lock, [&]() {return loop_ != nullptr;});
        loop = loop_;
    }
    return loop;
}

void LoopThread::ThreadEntry()
{
    EventLoop loop;
    {
        unique_lock<mutex> lock(mtx_);
        loop_ = &loop;
        cond_.notify_all();
    }
    loop_->StartLoop();
}
