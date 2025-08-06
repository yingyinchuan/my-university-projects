#pragma once

#include "common.hpp"

#include "fields.hpp"
#include "abstract.hpp"
#include "message.hpp"

#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/Buffer.h>
#include <muduo/base/CountDownLatch.h>
#include <muduo/net/EventLoopThread.h>
#include <muduo/net/TcpClient.h>

namespace bitRpc
{
    using namespace muduo;

    class MuduoBuffer : public Buffer
    {
    public:
        using ptr = std::shared_ptr<MuduoBuffer>;

        MuduoBuffer(net::Buffer *buf) : buf_(buf) {}

        size_t readableBytes() const override
        {
            return buf_->readableBytes();
        }

        int32_t peekInt32() const override
        {
            return buf_->peekInt32();
        }

        void retrieveInt32() override
        {
            buf_->retrieveInt32();
        }

        int32_t readInt32() override
        {
            return buf_->readInt32();
        }

        std::string retrieveAsString(size_t len) override
        {
            return buf_->retrieveAsString(len);
        }

    private:
        net::Buffer *buf_;
    };

    class BufferFactory
    {
    public:
        template <typename... Args>
        static Buffer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoBuffer>(std::forward<Args>(args)...);
        }
    };

    class LVProtocol : public Protocol
    {
    public:
        using ptr = std::shared_ptr<LVProtocol>;

        bool canProcessed(const Buffer::ptr &buf) const override
        {
            const size_t lenFieldsLength = 4;
            if (buf->readableBytes() < lenFieldsLength)
                return false;

            int32_t total_len_n = buf->peekInt32();
            int32_t total_len = ntohl(total_len_n);
            if (buf->readableBytes() < static_cast<size_t>(total_len) + lenFieldsLength)
                return false;

            return true;
        }

        bool onMessage(const Buffer::ptr &buf, Message::ptr &msg) override
        {
            const size_t lenFieldsLength = 4;
            const size_t mtypeFieldsLength = 4;
            const size_t idlenFieldsLength = 4;

            int32_t total_len_n = buf->readInt32();
            int32_t total_len = ntohl(total_len_n);

            int32_t mtype_n = buf->readInt32();
            MType mtype = static_cast<MType>(ntohl(mtype_n));

            int32_t idlen_n = buf->readInt32();
            int32_t idlen = ntohl(idlen_n);

            int32_t data_len = total_len - mtypeFieldsLength - idlenFieldsLength - idlen;
            if (data_len < 0)
            {
                std::cerr << "遇到无效的数据长度。" << std::endl;
                return false;
            }

            std::string id = buf->retrieveAsString(idlen);
            std::string data = buf->retrieveAsString(data_len);

            msg = MessageFactory::create(mtype);

            if (!msg)
            {
                std::cerr << "无法为 MType 创建消息对象: " << static_cast<int>(mtype) << std::endl;
                return false;
            }

            if (!msg->unserialize(data))
            {
                std::cerr << "消息数据反序列化失败。" << std::endl;
                return false;
            }

            msg->setId(id);
            msg->setMType(mtype);

            return true;
        }

        std::string serialize(const Message::ptr &msg) const override
        {
            std::string data = msg->serialize();
            std::string id = msg->rid();

            int32_t mtype_h = static_cast<int32_t>(msg->mtype());
            int32_t mtype_n = htonl(mtype_h); // 转换为网络字节序

            int32_t idlen = static_cast<int32_t>(id.size());
            int32_t idlen_n = htonl(idlen); // 转换为网络字节序

            int32_t total_len = 4 + 4 + id.size() + data.size(); // mtype + idlen + id + data
            int32_t total_len_n = htonl(total_len);              // 转换为网络字节序

            std::string result;
            result.reserve(4 + 4 + 4 + id.size() + data.size());
            result.append(reinterpret_cast<char *>(&total_len_n), 4);
            result.append(reinterpret_cast<char *>(&mtype_n), 4);
            result.append(reinterpret_cast<char *>(&idlen_n), 4);
            result.append(id);
            result.append(data);

            return result;
        }
    };

    class ProtocolFactory
    {
    public:
        template <typename... Args>
        static Protocol::ptr create(Args &&...args)
        {
            return std::make_shared<LVProtocol>(std::forward<Args>(args)...);
        }
    };

    class MuduoConnection : public Connection
    {
    public:
        using ptr = std::shared_ptr<MuduoConnection>;

        MuduoConnection(const net::TcpConnectionPtr &conn, Protocol::ptr protocol)
            : protocol_(protocol), conn_(conn)
        {
        }

        void send(const Message::ptr &msg) override
        {
            if (conn_->connected())
            {
                conn_->send(protocol_->serialize(msg));
            }
            else
            {
                std::cerr << "尝试在断开连接的连接上发送消息。" << std::endl;
            }
        }

        void shutdown() override
        {
            conn_->shutdown();
        }

        bool connected() const override
        {
            return conn_->connected();
        }

    private:
        Protocol::ptr protocol_;
        net::TcpConnectionPtr conn_;
    };

    class ConnectionFactory
    {
    public:
        template <typename... Args>
        static Connection::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoConnection>(std::forward<Args>(args)...);
        }
    };

    class MuduoServer : public Server
    {
    public:
        using ptr = std::shared_ptr<MuduoServer>;

        MuduoServer(int port)
            : server_(&baseLoop_, net::InetAddress("0.0.0.0", port), "MuduoServer", net::TcpServer::kReusePort),
              protocol_(ProtocolFactory::create())
        {
        }

        void start() override
        {
            server_.setConnectionCallback(
                [this](const net::TcpConnectionPtr &conn)
                { this->onConnection(conn); });
            server_.setMessageCallback(
                [this](const net::TcpConnectionPtr &conn, net::Buffer *buf, muduo::Timestamp ts)
                { this->onMessage(conn, buf, ts); });

            server_.start();  // 开始监听
            baseLoop_.loop(); // 开始事件循环
        }

    private:
        void onConnection(const net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接已建立。" << std::endl;
                auto muduo_conn = ConnectionFactory::create(conn, protocol_);

                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    conns_.emplace(conn.get(), muduo_conn);
                }

                if (cb_connection_)
                    cb_connection_(muduo_conn);
            }
            else
            {
                std::cout << "连接已关闭。" << std::endl;
                Connection::ptr muduo_conn;

                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    auto it = conns_.find(conn.get());

                    if (it == conns_.end())
                        return;

                    muduo_conn = it->second;
                    conns_.erase(it);
                }

                if (cb_close_)
                    cb_close_(muduo_conn);
            }
        }

        void onMessage(const net::TcpConnectionPtr &conn, net::Buffer *buf, muduo::Timestamp)
        {
            std::cout << "接收到数据，开始处理..." << std::endl;

            auto base_buf = BufferFactory::create(buf);

            while (true)
            {
                if (!protocol_->canProcessed(base_buf))
                {
                    // 数据不足
                    if (base_buf->readableBytes() > maxDataSize)
                    {
                        conn->shutdown();
                        std::cout << "缓冲区中的数据过大。" << std::endl;
                        return;
                    }
                    break;
                }

                Message::ptr msg;
                if (!protocol_->onMessage(base_buf, msg))
                {
                    conn->shutdown();
                    std::cout << "缓冲区中的数据处理错误。" << std::endl;
                    return;
                }

                Connection::ptr base_conn;
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    auto it = conns_.find(conn.get());
                    if (it == conns_.end())
                    {
                        conn->shutdown();
                        return;
                    }
                    base_conn = it->second;
                }

                if (cb_message_)
                    cb_message_(base_conn, msg);
            }
        }

        const int32_t maxDataSize = (1 << 16);
        Protocol::ptr protocol_;
        net::EventLoop baseLoop_;
        net::TcpServer server_;
        std::mutex mutex_;
        std::unordered_map<net::TcpConnection *, Connection::ptr> conns_;
    };

    class ServerFactory
    {
    public:
        template <typename... Args>
        static Server::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoServer>(std::forward<Args>(args)...);
        }
    };

    class MuduoClient : public Client
    {
    public:
        using ptr = std::shared_ptr<MuduoClient>;

        MuduoClient(const std::string &sip, int sport)
            : protocol_(ProtocolFactory::create()),
              loopthread_(),
              baseLoop_(loopthread_.startLoop()),
              client_(baseLoop_, net::InetAddress(sip, sport), "MuduoClient"),
              downlatch_(1)
        {
        }

        void connect() override
        {
            std::cout << "设置回调并连接到服务器。" << std::endl;
            client_.setConnectionCallback(
                [this](const net::TcpConnectionPtr &conn)
                { this->onConnection(conn); });
            client_.setMessageCallback(
                [this](const net::TcpConnectionPtr &conn, net::Buffer *buf, muduo::Timestamp ts)
                { this->onMessage(conn, buf, ts); });

            client_.connect();
            downlatch_.wait();
        }

        void shutdown() override
        {
            client_.disconnect();
        }

        bool send(const Message::ptr &msg) override
        {
            if (!connected())
            {
                std::cerr << "连接尚未建立！" << std::endl;
                return false;
            }

            conn_->send(msg);
            return true;
        }

        Connection::ptr connection() override
        {
            return conn_;
        }

        bool connected() const override
        {
            return (conn_ && conn_->connected());
        }

    private:
        void onConnection(const net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "已连接到服务器。" << std::endl;
                conn_ = ConnectionFactory::create(conn, protocol_);
                downlatch_.countDown(); // 连接建立信号

                if (cb_connection_)
                    cb_connection_(conn_);
            }
            else
            {
                std::cout << "与服务器断开连接。" << std::endl;
                if (cb_close_)
                    cb_close_(conn_);
                conn_.reset();
            }
        }

        void onMessage(const net::TcpConnectionPtr &conn, net::Buffer *buf, muduo::Timestamp)
        {
            std::cout << "接收到数据，开始处理..." << std::endl;

            auto base_buf = BufferFactory::create(buf);
            while (true)
            {
                if (!protocol_->canProcessed(base_buf))
                {
                    if (base_buf->readableBytes() > maxDataSize)
                    {
                        conn->shutdown();
                        std::cout << "缓冲区中的数据过大。" << std::endl;
                        return;
                    }
                    break;
                }

                Message::ptr msg;
                if (!protocol_->onMessage(base_buf, msg))
                {
                    conn->shutdown();
                    std::cout << "缓冲区中的数据处理错误。" << std::endl;
                    return;
                }

                if (cb_message_)
                    cb_message_(conn_, msg);
            }
        }

        const size_t maxDataSize = (1 << 16);
        Protocol::ptr protocol_;
        Connection::ptr conn_;
        CountDownLatch downlatch_;
        net::EventLoopThread loopthread_;
        net::EventLoop *baseLoop_;
        net::TcpClient client_;
    };

    class ClientFactory
    {
    public:
        template <typename... Args>
        static Client::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoClient>(std::forward<Args>(args)...);
        }
    };
}
