#include "Channel.hpp"
#include "EventLoop.hpp"

void Channel::HandleEvent()
{
    if (revents_ & (EPOLLIN | EPOLLRDHUP | EPOLLPRI))
    {
        if (event_callback) event_callback();
        if (read_callback) read_callback();
    }
    if (revents_ & EPOLLOUT)
    {
        if (event_callback) event_callback();
        if (write_callback) write_callback();
    }
    else if (revents_ & EPOLLERR)
    {
        if (event_callback) event_callback();
        if (error_callback) error_callback();
    }
    else if (revents_ & EPOLLHUP)
    {
        if (event_callback) event_callback();
        if (close_callback) close_callback();
    }
}

void Channel::Remove() { loop_->RemoveEvent(this); }
void Channel::Update() { loop_->UpdateEvent(this); }