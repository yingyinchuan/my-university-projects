#pragma once
#include "Common.hpp"

class EventLoop;
class Channel;
class Poller : public noncopyable
{
public:
    Poller(int evs = 1024);
    ~Poller() { close(epollfd_); }
    const int epollfd_;

    void UpdateEvent(Channel* channel);
    void RemoveEvent(Channel* channel);

    void Poll(vector<Channel*>& actives);

private:
    vector<struct epoll_event> evs_;
    unordered_map<int, Channel*> channels_;
    EventLoop* ownerLoop_;

    // 对epoll直接操作
    void Update(Channel* channel, int op);
    bool HasChannel(Channel* channel);
};