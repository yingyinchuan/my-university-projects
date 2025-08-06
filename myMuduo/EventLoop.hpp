#pragma once

#include "Common.hpp"
#include "Poller.hpp"
#include "TimerWheel.hpp"

class Channel;
class EventLoop : noncopyable
{
    using Functor = function<void()>;
public:
    EventLoop();
    ~EventLoop() { close(event_fd); }

    void StartLoop();
    // 判断调用是否属于当前线程
    bool IsInLoop();
    void AssertInLoop();

    void RunInLoop(const Functor& cb);
    // 将操作压入任务池
    void QueueInLoop(const Functor& cb);

    void UpdateEvent(Channel* channel);
    void RemoveEvent(Channel* channel);

    void RunAllTask();
    void TaskAdd(uint64_t id, uint32_t delay, taskFunc cb);
    void TaskCancel(uint64_t id);
    void TaskRefresh(uint64_t id);

private:
    thread::id thread_id;
    const int event_fd;
    mutex mtx_;
    unique_ptr<Channel> event_channel;
    Poller poller_;
    vector<Functor> tasks_;

    void ReadEventfd();
    void WeakUpEventfd();

    bool HasTimer(uint64_t id);
    static int CreateEventfd();
public:
    TimerWheel timer_wheel;
};