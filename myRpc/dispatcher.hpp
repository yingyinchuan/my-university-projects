#pragma once

#include "common.hpp"

#include "netflux.hpp"
#include "message.hpp"

namespace bitRpc
{
    class Callback
    {
    public:
        using ptr = std::shared_ptr<Callback>;

        virtual void onMessage(const Connection::ptr &conn, Message::ptr &msg) = 0;
    };

    template <typename T>
    class TypedCallback : public Callback
    {
    public:
        // 不同类型的消息处理方法需要不同的Message参数类型，然而这些类型都继承自一个基类。
        // 使用一个抽象类封装处理方法，并在具体实现中完成Message参数的类型转换。
        // 抽象方法的参数使用Message基类，这样所有处理方法都能使用相同类型的基类参数。

        using ptr = std::shared_ptr<TypedCallback<T>>;
        using MessageCallback = std::function<void(const Connection::ptr &conn, std::shared_ptr<T> &msg)>;

        TypedCallback(const MessageCallback &handler) : handler_(handler) {}

        void onMessage(const Connection::ptr &conn, Message::ptr &msg) override
        {
            auto typedMsg = std::dynamic_pointer_cast<T>(msg);
            handler_(conn, typedMsg);
        }

    private:
        MessageCallback handler_;
    };

    class Dispatcher
    {
    public:
        using ptr = std::shared_ptr<Dispatcher>;

        template <typename T>
        void registerHandler(MType mtype, const typename TypedCallback<T>::MessageCallback &handler)
        {
            std::unique_lock<std::mutex> lock(mutex_);

            handlers_.insert(std::make_pair(mtype, std::make_shared<TypedCallback<T>>(handler)));
        }

        void onMessage(const Connection::ptr &conn, Message::ptr &msg)
        {
            std::unique_lock<std::mutex> lock(mutex_);

            auto it = handlers_.find(msg->mtype());
            if (it != handlers_.end())
            {
                it->second->onMessage(conn, msg);
            }
            else
            {
                std::cerr << "未知类型消息：" << static_cast<int>(msg->mtype()) << std::endl;
                conn->shutdown();
            }
        }

    private:
        std::mutex mutex_;
        // 容器无法存储不同类型的对象，用一个抽象类封装
        std::unordered_map<MType, Callback::ptr> handlers_;
    };
}