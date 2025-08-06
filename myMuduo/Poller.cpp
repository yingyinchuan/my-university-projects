// #include "Poller.hpp"
// #include "Channel.hpp"

// #include <sys/epoll.h>

// Poller::Poller(int evs) : epollfd_(epoll_create(1)), evs_(evs)
// {
//     if (epollfd_ < 0)
//     {
//         perror("epoll create failed");
//         abort();
//     }
//     if (evs <= 0)
//     {
//         cerr << "Invalid number of events: " << evs << endl;
//         abort();
//     }
// }

// void Poller::UpdateEvent(Channel* channel)
// {
//     if (!channel)
//     {
//         cout << "UpdateEvent called with nullptr channel." << endl;
//         return;
//     }

//     int fd = channel->fd_;
//     if (fd < 0)
//     {
//         cout << "UpdateEvent called with invalid fd: " << fd << endl;
//         return;
//     }

//     if (!HasChannel(channel))
//     {
//         cout << "Adding new channel with fd: " << fd << endl;
//         channels_.emplace(fd, channel);
//         Update(channel, EPOLL_CTL_ADD);
//     }
//     else
//     {
//         cout << "Modifying existing channel with fd: " << fd << endl;
//         Update(channel, EPOLL_CTL_MOD);
//     }
// }

// void Poller::RemoveEvent(Channel* channel)
// {
//     if (!channel)
//     {
//         cout << "RemoveEvent called with nullptr channel." << endl;
//         return;
//     }

//     int fd = channel->fd_;
//     if (fd < 0)
//     {
//         cout << "RemoveEvent called with invalid fd: " << fd << endl;
//         return;
//     }

//     auto it = channels_.find(fd);
//     if (it != channels_.end())
//     {
//         cout << "Removing channel with fd: " << fd << endl;
//         channels_.erase(it);
//         Update(channel, EPOLL_CTL_DEL);
//     }
//     else
//     {
//         cout << "RemoveEvent called but fd: " << fd << " not found in channels_." << endl;
//     }
// }

// void Poller::Poll(vector<Channel*>& actives)
// {
//     if (evs_.empty())
//     {
//         cerr << "Poll called with empty event vector." << endl;
//         abort();
//     }

//     int nfds = epoll_wait(epollfd_, evs_.data(), evs_.size(), -1);
//     if (nfds < 0)
//     {
//         if (errno == EINTR) return;
//         perror("epoll_wait failed");
//         abort();
//     }

//     for (int i = 0; i < nfds && !channels_.empty(); i++)
//     {
//         auto it = channels_.find(evs_[i].data.fd);
//         if (it == channels_.end())
//         {
//             cerr << "Warning: fd not found in channels_ during Poll." << endl;
//             continue;
//         }
//         assert(it != channels_.end() && "fd not found in channels_ during Poll");
//         it->second->SetREvents(evs_[i].events);
//         actives.push_back(it->second);
//     }
// }

// void Poller::Update(Channel* channel, int op)
// {
//     if (!channel)
//     {
//         cerr << "Update called with nullptr channel." << endl;
//         return;
//     }

//     int fd = channel->fd_;
//     if (fd < 0)
//     {
//         cerr << "Update called with invalid fd: " << fd << endl;
//         return;
//     }

//     struct epoll_event ev;
//     ev.events = channel->Events();
//     ev.data.fd = fd;

//     if (epoll_ctl(epollfd_, op, fd, &ev) < 0)
//     {
//         perror("epoll_ctl failed");
//         if (errno == ENOENT && op == EPOLL_CTL_MOD)
//         {
//             If modifying but not found, try adding
//             cout << "EPOLL_CTL_MOD failed, trying EPOLL_CTL_ADD for fd: " << fd << endl;
//             if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, fd, &ev) < 0)
//             {
//                 perror("epoll_ctl add failed after mod failed");
//                 cerr << "epoll_ctl add failed after mod failed for fd: " << fd << endl;
//             }
//         }
//         else if (errno == ENOENT && op == EPOLL_CTL_DEL)
//         {
//             If deleting but not found, ignore
//             cout << "EPOLL_CTL_DEL failed, fd: " << fd << " not found. Ignoring." << endl;
//         }
//         else
//         {
//             For other errors, abort or handle appropriately
//             cerr << "epoll_ctl operation failed for fd: " << fd << " with op: " << op << " and errno: " << strerror(errno) << endl;
//             abort();
//         }
//     }
// }

// bool Poller::HasChannel(Channel* channel)
// {
//     if (!channel)
//     {
//         return false;
//     }

//     auto it = channels_.find(channel->fd_);
//     if (it == channels_.end())
//         return false;
//     else
//         return true;
// }

#include "Poller.hpp"
#include "Channel.hpp"

#include <sys/epoll.h>

Poller::Poller(int evs) : epollfd_(epoll_create(1)), evs_(evs)
{
    if (epollfd_ < 0)
    {
        perror("epoll create failed");
        abort();
    }
}

void Poller::UpdateEvent(Channel* channel)
{
    if (!HasChannel(channel))
    {
        channels_.emplace(channel->fd_, channel);
        return Update(channel, EPOLL_CTL_ADD);
    }
    Update(channel, EPOLL_CTL_MOD);
}

void Poller::RemoveEvent(Channel* channel)
{
    auto it = channels_.find(channel->fd_);
    if (it != channels_.end())
    {
        channels_.erase(it);
        Update(channel, EPOLL_CTL_DEL);
    }
}

void Poller::Poll(vector<Channel*>& actives)
{
    int nfds = epoll_wait(epollfd_, evs_.data(), evs_.size(), -1);
    if (nfds < 0)
    {
        if (errno == EINTR) return;
        perror(strerror(errno));
        abort();
    }

    for (int i = 0; i < nfds; i++)
    {
        auto it = channels_.find(evs_[i].data.fd);
        assert(it != channels_.end());
        it->second->SetREvents(evs_[i].events);
        actives.push_back(it->second);
    }
}

void Poller::Update(Channel* channel, int op)
{
    int fd = channel->fd_;
    struct epoll_event ev;
    ev.events = channel->Events();
    ev.data.fd = channel->fd_;
    if (epoll_ctl(epollfd_, op, fd, &ev) < 0)
    {
        perror("epoll_ctl failed");
    }
}

bool Poller::HasChannel(Channel* channel)
{
    auto it = channels_.find(channel->fd_);
    if (it == channels_.end())
        return false;
    else
        return true;
}