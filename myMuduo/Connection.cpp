#include "Connection.hpp"
#include "EventLoop.hpp"

Connection::Connection(EventLoop* loop, int sockfd, uint64_t connid)
    : sockfd_(sockfd)
    , conn_id(connid)
    , socket_(sockfd)
    , loop_(loop)
    , inactive_release(false)
    , statu_(Connecting)
    , channel_(loop, sockfd)
{
    channel_.SetReadCallBack(bind(&Connection::HandleRead, this));
    channel_.SetWriteCallBack(bind(&Connection::HandleWrite, this));
    channel_.SetErrorCallBack(bind(&Connection::HandleError, this));
    channel_.SetCloseCallBack(bind(&Connection::HandleClose, this));
    channel_.SetEventCallBack(bind(&Connection::HandleEvent, this));
}

Connection::~Connection()
{
    cout << "release connection:" << this << endl;
}

void Connection::Established()
{
    loop_->RunInLoop(bind(&Connection::EstablishedInLoop, this));
}

void Connection::Send(const string& data)
{
    loop_->RunInLoop(bind(&Connection::SendInLoop, this, data));
}

void Connection::Shutdown()
{
    loop_->RunInLoop(bind(&Connection::ShutdownInLoop, this));
}

void Connection::EnableInactiveRelease(uint32_t sec)
{
    loop_->RunInLoop(bind(&Connection::EnableInactiveReleaseInLoop, this, sec));
}

void Connection::CancelInactiveRelease()
{
    loop_->RunInLoop(bind(&Connection::CancelInactiveReleaseInLoop, this));
}

void Connection::Upgrade
(
    const Any& context,
    const AnyCallBack& connectCB,
    const AnyCallBack& closedCB,
    const AnyCallBack& eventCB,
    const MsgCallBack& messageCB
)
{
    loop_->AssertInLoop();
    loop_->RunInLoop
    (
        bind(&Connection::UpgradeInLoop,
            this, context, connectCB,
            closedCB, eventCB, messageCB)
    );
}

const int kBufferSize = 65536;
void Connection::HandleRead()
{
    char buf[kBufferSize];
    ssize_t ret = socket_.NonBlockRecv(buf, kBufferSize);
    if (ret < 0)
    {
        ShutdownInLoop();
        return;
    }
    in_buffer.Write(buf, ret);

    if (in_buffer.ReadAbleSize() > 0)
    {
        message_callback(shared_from_this(), &in_buffer);
    }
}

void Connection::HandleWrite()
{
    ssize_t ret = socket_.NonBlockSend(out_buffer.ReaderPosition(), out_buffer.ReadAbleSize());
    if (ret < 0)
    {
        HandleError();
        return;
    }
    char sendedMsg[ret];
    out_buffer.Read(sendedMsg, ret);
    // cout << "sended:" << sendedMsg << endl;

    if (out_buffer.ReadAbleSize() == 0)
    {
        channel_.DisableWrite();
        if (statu_ == DisConnecting)
            ReleaseInLoop();
    }
}

void Connection::HandleClose()
{
    if (in_buffer.ReadAbleSize() > 0)
        message_callback(shared_from_this(), &in_buffer);

    ReleaseInLoop();
}

void Connection::HandleError()
{
    HandleClose();
}

void Connection::HandleEvent()
{
    if (inactive_release == true) loop_->TaskRefresh(conn_id);
    if (event_callback) event_callback(shared_from_this());
}

void Connection::EstablishedInLoop()
{
    assert(statu_ == Connecting);
    statu_ = Connected;
    channel_.EnableRead();
    if (connect_callback) connect_callback(shared_from_this());
}

void Connection::ReleaseInLoop()
{
    statu_ = DisConnected;
    channel_.Remove();
    socket_.Close();

    if (closed_callback) closed_callback(shared_from_this());
    if (server_closed_callback) server_closed_callback(shared_from_this());
}

void Connection::SendInLoop(const string& data)
{
    if (statu_ == DisConnected) return;

    out_buffer.Write(data.data(), data.size());
    if (!channel_.WriteAble())
        channel_.EnableWrite();
}

void Connection::ShutdownInLoop()
{
    // 关闭函数对缓冲区的数据只处理一次
    statu_ = DisConnecting;
    if (in_buffer.ReadAbleSize() > 0)
        message_callback(shared_from_this(), &in_buffer);

    if (out_buffer.ReadAbleSize() > 0)
    {
        if (!channel_.WriteAble())
            channel_.EnableWrite();
    }

    if (out_buffer.ReadAbleSize() == 0)
    {
        CancelInactiveReleaseInLoop();
        ReleaseInLoop();
    }
}

void Connection::EnableInactiveReleaseInLoop(uint32_t sec)
{
    inactive_release = true;

    if (loop_->timer_wheel.HasTimer(conn_id))
        loop_->TaskRefresh(conn_id);
    else
        loop_->TaskAdd(conn_id, sec, bind(&Connection::ReleaseInLoop, this));
}

void Connection::CancelInactiveReleaseInLoop()
{
    inactive_release = false;

    loop_->TaskCancel(conn_id);
}

void Connection::UpgradeInLoop
(
    const Any& context,
    const AnyCallBack& connectCB,
    const AnyCallBack& closedCB,
    const AnyCallBack& eventCB,
    const MsgCallBack& messageCB
)
{
    context_ = context;
    connect_callback = connectCB;
    closed_callback = closedCB;
    event_callback = eventCB;
    message_callback = messageCB;
}