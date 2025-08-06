#include "TimerWheel.hpp"
#include "EventLoop.hpp"

#include <sys/timerfd.h>

class TimerTask
{
public:
    TimerTask(uint64_t id, uint32_t delay, taskFunc cb, TimerWheel* wheel)
        : taskid_(id), timeout_(delay), ownerWheel(wheel), callback_(cb)
    {}
    ~TimerTask() { if (callback_) callback_(); release_(); }

    void setRelease(releaseFunc cb) { release_ = cb; }
    const uint32_t& DelayTime() const { return timeout_; }
    void Cancel() { callback_ = nullptr; }

private:
    uint64_t taskid_;
    uint32_t timeout_;

    TimerWheel* ownerWheel;
    taskFunc callback_;
    releaseFunc release_;
};

TimerWheel::TimerWheel(EventLoop* evloop, int capacity)
    : timerfd_(CreateTimerfd())
    , tick_(0)
    , capacity_(capacity)
    , wheel_(capacity)
    , loop_(evloop)
    , timer_channel(new Channel(evloop, timerfd_))
{
    timer_channel->EnableRead();
    timer_channel->SetReadCallBack(bind(&TimerWheel::OnTime, this));
    timer_channel->Update();
}

void TimerWheel::TaskAdd(uint64_t id, uint32_t delay, taskFunc cb)
{
    Ptr ptr(new TimerTask(id, delay, move(cb), this));
    ptr->setRelease(bind(&TimerWheel::RemoveTask, this, id));
    tasks_.emplace(id, WeakPtr(ptr));
    int pos = (tick_ + ptr->DelayTime()) % capacity_;
    wheel_[pos].push_back(ptr);
}

void TimerWheel::TaskCancel(uint64_t id)
{
    // auto it = tasks_.find(id);
    // if (it == tasks_.end())
    //     return;

    // it->second.lock()->Cancel();

    tasks_.find(id)->second.lock()->Cancel();
}

void TimerWheel::TaskRefresh(uint64_t id)
{
    auto it = tasks_.find(id);
    if (it == tasks_.end())
        return;

    Ptr ptr = it->second.lock();
    int pos = (tick_ + ptr->DelayTime()) % capacity_;
    wheel_[pos].push_back(ptr);
}

bool TimerWheel::HasTimer(uint64_t id) const
{
    return tasks_.find(id) == tasks_.end();
}

void TimerWheel::RunTimerTask()
{
    tick_ = (tick_ + 1) % capacity_;
    wheel_[tick_].clear();
}

void TimerWheel::RemoveTask(uint64_t id)
{
    auto it = tasks_.find(id);
    if (it != tasks_.end())
        tasks_.erase(it);
}

int TimerWheel::CreateTimerfd()
{
    int timerfd = timerfd_create(CLOCK_MONOTONIC, 0);
    if (timerfd < 0)
    {
        perror("timerfd_create error");
        abort();
    }
    struct itimerspec itime;
    itime.it_value.tv_sec = 1;
    itime.it_value.tv_nsec = 0;//第一次超时时间为1s后
    itime.it_interval.tv_sec = 1;
    itime.it_interval.tv_nsec = 0; //第一次超时后，每次超时的间隔时
    timerfd_settime(timerfd, 0, &itime, NULL);

    return timerfd;
}

void TimerWheel::OnTime()
{
    ReadTimerfd();
    RunTimerTask();
}

void TimerWheel::ReadTimerfd()
{
    uint64_t times;
    int ret = read(timerfd_, &times, 8);
    if (ret < 0)
    {
        perror("timerfd_read error");
        abort();
    }
}