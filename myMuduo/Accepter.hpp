#pragma once

#include "Common.hpp"
#include "Socket.hpp"
#include "Channel.hpp"

using AccepterCallBack = function<void()>;

class EventLoop;
class Accepter
{
public:
    Accepter(EventLoop* loop, int port);
    void SetAccepterCallBack(const AccepterCallBack&);
private:
    Socket socket_;
    EventLoop* loop_;
    Channel channel_;

    AccepterCallBack accept_callback;
    void HandleRead();
    int CreateServer(int port);
};