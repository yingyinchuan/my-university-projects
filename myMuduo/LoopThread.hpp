#pragma once

#include "Common.hpp"

class EventLoop;
class LoopThread
{
public:
    LoopThread();
    EventLoop* GetLoop();

private:
    mutex mtx_;
    condition_variable cond_;
    EventLoop* loop_;
    thread loopthread_;

    void ThreadEntry();
};