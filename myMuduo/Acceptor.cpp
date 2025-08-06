#include "Accepter.hpp"
#include "EventLoop.hpp"

Accepter::Accepter(EventLoop* loop, int port)
    :socket_(CreateServer(port)), loop_(loop), channel_(loop, socket_.Sockfd())
{
    channel_.SetReadCallBack(bind(&Accepter::HandleRead, this));
    channel_.EnableRead();
}

void Accepter::SetAccepterCallBack(const AccepterCallBack& cb)
{
    accept_callback = cb;
}

void Accepter::HandleRead()
{
    int newfd = socket_.Accept();
    if (newfd < 0) return;

    if (accept_callback) accept_callback();
}

int Accepter::CreateServer(int port)
{
    bool ret = socket_.CreateServer(port);
    assert(ret == true);

    return socket_.Sockfd();
}