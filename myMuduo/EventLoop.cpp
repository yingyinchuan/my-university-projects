#include "EventLoop.hpp"
#include "Channel.hpp"

#include <sys/eventfd.h>

EventLoop::EventLoop()
    : thread_id(this_thread::get_id())
    , event_fd(CreateEventfd())
    , event_channel(make_unique<Channel>(this, event_fd))
    , timer_wheel(this)
{
    event_channel->SetReadCallBack(bind(&EventLoop::ReadEventfd, this));
    event_channel->EnableRead();
    event_channel->Update();
}

void EventLoop::StartLoop()
{
    while (true)
    {
        // 执行任务
        RunAllTask();
        // 事件监控
        vector<Channel*> actives;
        poller_.Poll(actives);
        // 事件处理
        for (auto active : actives)
            active->HandleEvent();
    }
}

// 判断调用是否属于当前线程
bool EventLoop::IsInLoop()
{
    return this_thread::get_id() == thread_id;
}

void EventLoop::AssertInLoop()
{
    assert(this_thread::get_id() == thread_id);
}

// 在当前线程当中执行任务
void EventLoop::RunInLoop(const Functor& cb)
{
    if (IsInLoop())
        cb(); // 直接执行任务
    else
        QueueInLoop(cb);
}

// 将操作压入任务池
void EventLoop::QueueInLoop(const Functor& cb)
{
    {
        unique_lock<mutex> lock(mtx_);
        tasks_.push_back(cb);
    }
    // 给eventfd写入数据
    WeakUpEventfd();
}

void EventLoop::RunAllTask()
{
    vector<Functor> functor;
    {
        unique_lock<mutex> lock(mtx_);
        tasks_.swap(functor);
    }
    for (const auto& func : functor)
        func();
}

void EventLoop::UpdateEvent(Channel* channel)
{
    poller_.UpdateEvent(channel);
}

void EventLoop::RemoveEvent(Channel* channel)
{
    poller_.RemoveEvent(channel);
}

void EventLoop::TaskAdd(uint64_t id, uint32_t delay, taskFunc cb)
{
    RunInLoop(bind(&TimerWheel::TaskAdd, &timer_wheel, id, delay, cb));
}

void EventLoop::TaskCancel(uint64_t id)
{
    RunInLoop(bind(&TimerWheel::TaskCancel, &timer_wheel, id));
}

void EventLoop::TaskRefresh(uint64_t id)
{
    RunInLoop(bind(&TimerWheel::TaskRefresh, &timer_wheel, id));
}

int EventLoop::CreateEventfd()
{
    int efd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (efd < 0)
    {
        perror("create eventfd failed");
        abort();
    }
    return efd;
}

void EventLoop::ReadEventfd()
{
    uint64_t res;
    int ret = read(event_fd, &res, sizeof(res));
    if (ret < 0)
    {
        if (errno == EINTR || errno == EAGAIN)
            return;
        perror("read eventfd failed");
        abort();
    }
}

void EventLoop::WeakUpEventfd()
{
    uint64_t val = 1;
    int ret = write(event_fd, &val, sizeof(val));
    if (ret < 0)
    {
        if (errno == EINTR)
            return;
        perror("write eventfd failed");
        abort();
    }
}

bool EventLoop::HasTimer(uint64_t id)
{
    return timer_wheel.HasTimer(id);
}