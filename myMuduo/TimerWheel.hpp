#pragma once

#include "Common.hpp"
#include "Channel.hpp"

using taskFunc = function<void()>;
using releaseFunc = function<void()>;

class EventLoop;
class TimerTask;
class TimerWheel : public noncopyable
{
    using Ptr = shared_ptr<TimerTask>;
    using WeakPtr = weak_ptr<TimerTask>;
public:
    TimerWheel(EventLoop* evloop, int capacity = 60);
    ~TimerWheel() { close(timerfd_); }
    const int timerfd_;

    bool HasTimer(uint64_t id) const;
    void TaskAdd(uint64_t id, uint32_t delay, taskFunc cb);
    void TaskCancel(uint64_t id);
    void TaskRefresh(uint64_t id);

private:
    int tick_, capacity_;
    vector<vector<Ptr>> wheel_;

    static int CreateTimerfd();
    void ReadTimerfd();

    EventLoop* loop_;
    unique_ptr<Channel> timer_channel;

    void RunTimerTask();
    void OnTime();
    void RemoveTask(uint64_t id);
public:
    unordered_map<uint64_t, WeakPtr> tasks_;
};