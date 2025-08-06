#pragma once

#include <ev.h>
#include <amqpcpp.h>
#include <amqpcpp/libev.h>
#include <openssl/ssl.h>
#include <openssl/opensslv.h>

#include "logger.hpp"

namespace bite_im {
    class MQClient
    {
        struct ev_loop* loop_{ nullptr };
        std::unique_ptr<AMQP::LibEvHandler> handler_;
        std::unique_ptr <AMQP::TcpConnection> connection_;
        std::unique_ptr <AMQP::TcpChannel> channel_;
        std::thread loop_thread_;

        // 用于优雅退出
        ev_async async_watcher_{};

    public:
        using MsgCb = std::function<void(const char*, size_t)>;

        MQClient(const std::string& user,
            const std::string& password,
            const std::string& endpoint)
        {
            loop_ = ev_loop_new(0);               // ← 自己创建
            handler_ = std::make_unique<AMQP::LibEvHandler>(loop_);
            std::string url = "amqp://" + user + ":" + password + "@" + endpoint + "/";
            AMQP::Address addr(url);
            connection_ = std::make_unique<AMQP::TcpConnection>(handler_.get(), addr);
            channel_ = std::make_unique<AMQP::TcpChannel>(connection_.get());

            // 起事件循环线程
            loop_thread_ = std::thread([this] { ev_run(loop_, 0); });
        }

        ~MQClient()
        {
            // 1. 在事件循环线程里触发 break
            ev_async_init(&async_watcher_, [](EV_P_ ev_async* w, int) {
                ev_break(EV_A_ EVBREAK_ALL);
                });
            ev_async_start(loop_, &async_watcher_);
            ev_async_send(loop_, &async_watcher_);

            // 2. 等待线程结束
            if (loop_thread_.joinable())
                loop_thread_.join();

            // 3. 安全销毁
            channel_.reset();
            connection_.reset();
            handler_.reset();
            ev_loop_destroy(loop_);
        }

        // MQClient(const std::string& user,
        //     const std::string& password,
        //     const std::string& endpoint)
        // {
        //     loop_ = EV_DEFAULT;
        //     handler_ = std::make_unique<AMQP::LibEvHandler>(loop_);
        //     std::string url = "amqp://" + user + ":" + password + "@" + endpoint + "/";
        //     AMQP::Address address(url);
        //     connection_ = std::make_unique<AMQP::TcpConnection>(handler_.get(), address);
        //     channel_ = std::make_unique<AMQP::TcpChannel>(connection_.get());

        //     loop_thread_ = std::thread([this]() {
        //         ev_run(loop_, 0);
        //         });
        // }

        // ~MQClient()
        // {
        //     struct ev_async async_watcher;
        //     ev_async_init(&async_watcher, &watcher_callback);
        //     ev_async_start(loop_, &async_watcher);
        //     ev_async_send(loop_, &async_watcher);
        //     loop_thread_.join();
        //     ev_loop_destroy(loop_);
        // }

        void declareComponents(const std::string& exchange,
            const std::string& queue,
            const std::string& routing_key = "routing_key",
            AMQP::ExchangeType type = AMQP::ExchangeType::direct)
        {
            // 声明交换机
            auto& exchange_deferred = channel_->declareExchange(exchange, type);
            exchange_deferred.onError([](const char* message) {
                LOG_ERROR("声明交换机失败 : {}", message);
                exit(0);
                });
            exchange_deferred.onSuccess([exchange]() {
                LOG_DEBUG("成功创建交换机 : {}", exchange);
                });
            // 声明队列
            auto& queue_deferred = channel_->declareQueue(queue);
            queue_deferred.onError([](const char* message) {
                LOG_ERROR("声明队列失败 : {}", message);
                exit(0);
                });
            queue_deferred.onSuccess([queue]() {
                LOG_DEBUG("成功创建队列 : {}", queue);
                });
            // 针对交换机和队列进行绑定
            auto& binding_deferred = channel_->bindQueue(exchange, queue, routing_key);
            binding_deferred.onError([exchange, queue](const char* message) {
                LOG_ERROR("交换机 {} 与队列 {} 绑定失败: {}", exchange, queue, message);
                exit(0);
                });
            binding_deferred.onSuccess([exchange, queue]() {
                LOG_DEBUG("交换机 {} 与队列 {} 绑定成功", exchange, queue);
                });
        }

        bool publish(const std::string& exchange,
            const std::string& msg,
            const std::string& routing_key = "routing_key")
        {
            bool ret = channel_->publish(exchange, routing_key, msg);
            if (!ret) {
                LOG_ERROR("向交换机 {} 发布消息失败", exchange);
            }

            return ret;
        }

        void consume(const std::string& queue, const MsgCb& cb)
        {
            channel_->consume(queue, "consume-tag")
                .onReceived([this, &cb](const AMQP::Message& msg,
                    uint64_t deliveryTag,
                    bool redelivered) {
                        cb(msg.body(), msg.bodySize());
                        channel_->ack(deliveryTag);
                    })
                .onError([&queue](const char* message) {
                LOG_ERROR("向队列 {} 订阅消息失败 : {}", queue, message);
                exit(0);
                    });
        }
    };
}