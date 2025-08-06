#pragma once

#include "Common.hpp"

class EventLoop;
class LoopThread;
class ThreadPool
{
public:
    ThreadPool(EventLoop* baseLoop)
        : helper_thread_count(0), next_loop_idx(0), baseLoop_(baseLoop) {}
    void SetHelperCount(int count) { helper_thread_count = count; }

    void CreateHelper();
    EventLoop* NextLoop();

private:
    int helper_thread_count;
    int next_loop_idx;
    EventLoop* baseLoop_;
    vector<LoopThread*> threads_;
    vector<EventLoop*> evloops_;
};