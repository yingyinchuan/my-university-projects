#pragma once

#include "common.hpp"

#include "fields.hpp"

namespace bitRpc
{
    using json = nlohmann::json;

    class Message
    {
    public:
        using ptr = std::shared_ptr<Message>;

        virtual ~Message() = default;

        virtual void setId(const std::string &id) { rid_ = id; }
        virtual std::string rid() const { return rid_; }
        virtual void setMType(MType mtype) { mtype_ = mtype; }
        virtual MType mtype() const { return mtype_; }
        virtual std::string serialize() = 0;
        virtual bool unserialize(const std::string &msg) = 0;
        virtual bool check() = 0;

    private:
        MType mtype_;
        std::string rid_;
    };

    class Buffer
    {
    public:
        using ptr = std::shared_ptr<Buffer>;

        virtual ~Buffer() = default;

        virtual size_t readableBytes() const = 0;
        virtual int32_t peekInt32() const = 0;
        virtual void retrieveInt32() = 0;
        virtual int32_t readInt32() = 0;
        virtual std::string retrieveAsString(size_t len) = 0;
    };

    class Protocol
    {
    public:
        using ptr = std::shared_ptr<Protocol>;

        virtual ~Protocol() = default;

        virtual bool canProcessed(const Buffer::ptr &buf) const = 0;
        virtual bool onMessage(const Buffer::ptr &buf, Message::ptr &msg) = 0;
        virtual std::string serialize(const Message::ptr &msg) const = 0;
    };

    class Connection
    {
    public:
        using ptr = std::shared_ptr<Connection>;

        virtual ~Connection() = default;

        virtual void send(const Message::ptr &msg) = 0;
        virtual void shutdown() = 0;
        virtual bool connected() const = 0;
    };

    using ConnectionCallback = std::function<void(const Connection::ptr &)>;
    using CloseCallback = std::function<void(const Connection::ptr &)>;
    using MessageCallback = std::function<void(const Connection::ptr &, Message::ptr &)>;

    class Server
    {
    public:
        using ptr = std::shared_ptr<Server>;

        virtual ~Server() = default;

        void setConnectionCallback(const ConnectionCallback &cb)
        {
            cb_connection_ = cb;
        }

        void setCloseCallback(const CloseCallback &cb)
        {
            cb_close_ = cb;
        }

        void setMessageCallback(const MessageCallback &cb)
        {
            cb_message_ = cb;
        }

        virtual void start() = 0;

    protected:
        ConnectionCallback cb_connection_;
        CloseCallback cb_close_;
        MessageCallback cb_message_;
    };

    class Client
    {
    public:
        using ptr = std::shared_ptr<Client>;

        virtual ~Client() = default;

        void setConnectionCallback(const ConnectionCallback &cb)
        {
            cb_connection_ = cb;
        }

        void setCloseCallback(const CloseCallback &cb)
        {
            cb_close_ = cb;
        }

        void setMessageCallback(const MessageCallback &cb)
        {
            cb_message_ = cb;
        }

        virtual void connect() = 0;
        virtual void shutdown() = 0;
        virtual bool send(const Message::ptr &msg) = 0;
        virtual Connection::ptr connection() = 0;
        virtual bool connected() const = 0;

    protected:
        ConnectionCallback cb_connection_;
        CloseCallback cb_close_;
        MessageCallback cb_message_;
    };
}
