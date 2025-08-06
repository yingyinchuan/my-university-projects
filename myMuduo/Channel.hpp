#pragma once

#include "Common.hpp"

#include <sys/epoll.h>

class EventLoop;
class Channel : public noncopyable
{
public:
    Channel(EventLoop* loop, int fd)
        : fd_(fd), loop_(loop), events_(0), revents_(0) {}
    const int fd_;

    bool ReadAble() { return (events_ & EPOLLIN); }

    bool WriteAble() { return (events_ & EPOLLOUT); }

    void EnableRead() { events_ |= EPOLLIN; Update(); }

    void EnableWrite() { events_ |= EPOLLOUT; Update(); }

    void DisableAll() { events_ = 0; Update(); }

    void DisableRead() { events_ &= ~EPOLLIN; Update(); }

    void DisableWrite() { events_ &= ~EPOLLOUT; Update(); }

    uint32_t Events() const { return events_; }
    void SetREvents(uint32_t events) { revents_ = events; }
    void HandleEvent();

    void Remove();
    void Update();
    EventLoop* ownerLoop() const { return loop_; }

    using EventCallBack = function<void()>;
    void SetReadCallBack(const EventCallBack& cb)
    {
        read_callback = cb;
    }
    void SetWriteCallBack(const EventCallBack& cb)
    {
        write_callback = cb;
    }
    void SetErrorCallBack(const EventCallBack& cb)
    {
        error_callback = cb;
    }
    void SetCloseCallBack(const EventCallBack& cb)
    {
        close_callback = cb;
    }
    void SetEventCallBack(const EventCallBack& cb)
    {
        event_callback = cb;
    }

private:
    EventLoop* loop_;
    uint32_t events_, revents_;

    EventCallBack read_callback;
    EventCallBack write_callback;
    EventCallBack error_callback;
    EventCallBack close_callback;
    EventCallBack event_callback;
};