#include "ThreadPool.hpp"
#include "LoopThread.hpp"

void ThreadPool::CreateHelper()
{
    if (helper_thread_count == 0)
        return;

    threads_.resize(helper_thread_count);
    evloops_.resize(helper_thread_count);

    for (int i = 0; i < helper_thread_count; i++)
    {
        threads_[i] = new LoopThread();
        evloops_[i] = threads_[i]->GetLoop();
    }
}

EventLoop* ThreadPool::NextLoop()
{
    if (helper_thread_count == 0)
        return baseLoop_;

    next_loop_idx = (next_loop_idx + 1) % helper_thread_count;
    return evloops_[next_loop_idx];
}