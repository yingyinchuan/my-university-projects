#include "Common.hpp"
#include "Socket.hpp"
#include "Channel.hpp"
#include "Buffer.hpp"
#include "AnyType.hpp"

enum ConnStatu
{
    DisConnected,
    Connected,
    DisConnecting,
    Connecting,
};

class EventLoop;
class Connection : public noncopyable
    , public enable_shared_from_this<Connection>
{
    using PtrConnection = shared_ptr<Connection>;
    using MsgCallBack = function<void(const PtrConnection&, Buffer*)>;
    using AnyCallBack = function<void(const PtrConnection&)>;
public:
    const int sockfd_;
    const uint64_t conn_id;
    Connection(EventLoop* loop, int sockfd, uint64_t connid);
    ~Connection();

    bool IsConnected() { return statu_ == Connected; }
    void SetContext(const Any& context) { context_ = context; }
    Any* GetContext() { return &context_; }

    void SetConnectedCallback(const AnyCallBack cb) { connect_callback = cb; }
    void SetClosedCallback(const AnyCallBack cb) { closed_callback = cb; }
    void SetEventCallback(const AnyCallBack cb) { event_callback = cb; }
    void SetSrvClosedCallback(const AnyCallBack cb) { server_closed_callback = cb; }
    void SetMessageCallback(const MsgCallBack cb) { message_callback = cb; }

    void Established();
    void Send(const string& data);
    void Shutdown();
    void EnableInactiveRelease(uint32_t sec);
    void CancelInactiveRelease();
    void Upgrade
    (
        const Any& context,
        const AnyCallBack& connectCB,
        const AnyCallBack& closedCB,
        const AnyCallBack& eventCB,
        const MsgCallBack& messageCB
    );

private:
    Socket socket_;
    EventLoop* loop_;
    bool inactive_release;
    ConnStatu statu_;
    Channel channel_;
    Buffer in_buffer;
    Buffer out_buffer;

    Any context_;
    AnyCallBack connect_callback;
    AnyCallBack event_callback;
    MsgCallBack message_callback;
    AnyCallBack closed_callback;

    AnyCallBack server_closed_callback;

    void HandleRead();
    void HandleWrite();
    void HandleClose();
    void HandleError();
    void HandleEvent();

    void EstablishedInLoop();
    void ReleaseInLoop();
    void SendInLoop(const string& data);
    void ShutdownInLoop();
    void EnableInactiveReleaseInLoop(uint32_t sec);
    void CancelInactiveReleaseInLoop();
    void UpgradeInLoop
    (
        const Any& context,
        const AnyCallBack& connectCB,
        const AnyCallBack& closedCB,
        const AnyCallBack& eventCB,
        const MsgCallBack& messageCB
    );
};