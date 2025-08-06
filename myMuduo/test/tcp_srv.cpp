#include "../Socket.hpp"
#include "../Poller.hpp"
#include "../EventLoop.hpp"
#include "../Channel.hpp"
#include "../Connection.hpp"
#include "../Buffer.hpp"

int conn_id = 0;

unordered_map<int, shared_ptr<Connection>> conns_;

void ConnectionDestory(const shared_ptr<Connection>& conn)
{
    conns_.erase(conn->conn_id);
}

void OnConnection(const shared_ptr<Connection>& conn)
{
    cout << "Accepted new connection, conn_id: " << conn->conn_id
        << " " << "pointer:" << conn.get() << endl;
}

void OnMessage(const shared_ptr<Connection>& conn, Buffer* buf)
{
    int len = buf->ReadAbleSize();
    string msg(buf->ReadAsString(len));
    //   cout << "11111111111111111111111111111111111111111111111111111" << endl;
    cout << "Recv:" << msg << endl;
    //  cout << "11111111111111111111111111111111111111111111111111111" << endl;
    conn->Send("Hello Client");
    //conn->Shutdown();
}

void Acceptor(EventLoop* evloop, shared_ptr<Channel> lst_channel)
{
    if (!lst_channel) return; // 确保 lst_channel 有效
    int fd = lst_channel->fd_;
    int newfd = accept(fd, NULL, NULL);
    if (newfd < 0)
    {
        perror("accept failed");
        return;
    }

    // 设置 newfd 为非阻塞模式
    int flags = fcntl(newfd, F_GETFL, 0);
    if (flags < 0)
    {
        perror("fcntl get failed");
        close(newfd);
        return;
    }
    if (fcntl(newfd, F_SETFL, flags | O_NONBLOCK) < 0)
    {
        perror("fcntl set failed");
        close(newfd);
        return;
    }

    cout << "conn_id be created:" << conn_id << endl;
    auto cli_connection = make_shared<Connection>(evloop, newfd, conn_id);
    cli_connection->SetMessageCallback(bind(OnMessage, placeholders::_1, placeholders::_2));
    cli_connection->SetSrvClosedCallback(bind(ConnectionDestory, placeholders::_1));
    cli_connection->SetConnectedCallback(bind(OnConnection, placeholders::_1));

    cli_connection->EnableInactiveRelease(3);
    cli_connection->Established(); // Channel开始监控读事件

    conns_.insert(make_pair(conn_id++, cli_connection));
}

int main()
{
    EventLoop evloop;
    Socket lst_sock;
    lst_sock.CreateServer(8500);
    auto lst_channel = make_shared<Channel>(&evloop, lst_sock.Sockfd());
    lst_channel->SetReadCallBack(bind(Acceptor, &evloop, lst_channel));
    lst_channel->EnableRead();
    lst_channel->Update();

    lst_channel->ownerLoop()->StartLoop();

    cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << endl;
    lst_sock.Close();
    return 0;
}