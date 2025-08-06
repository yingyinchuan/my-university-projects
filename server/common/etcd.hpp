#pragma once
#include <etcd/Client.hpp>
#include <etcd/KeepAlive.hpp>
#include <etcd/Watcher.hpp>
#include <memory>
#include <functional>
#include "logger.hpp"

namespace bite_im {
    // 服务注册客户端
    class Registry {
    public:
        using ptr = std::shared_ptr<Registry>;

        Registry(const std::string& etcd_endpoint,
            std::chrono::seconds ttl = std::chrono::seconds(60))
            : client_(std::make_shared<etcd::Client>(etcd_endpoint)),
            keepalive_(std::make_unique<etcd::KeepAlive>(*client_, ttl.count())),
            lease_id_(keepalive_->Lease())
        {
            // 验证租约是否有效
            if (lease_id_ == 0) {
                throw std::runtime_error("Failed to establish etcd keepalive: invalid lease ID");
            }
        }

        ~Registry() {
            if (keepalive_) {
                keepalive_->Cancel();
            }
        }

        bool registry(const std::string& service_key,
            const std::string& service_value) {
            try {
                etcd::Response response = client_->put(service_key, service_value, lease_id_).get();

                if (!response.is_ok()) {
                    LOG_ERROR("Service registration failed for {}: {}",
                        service_key, response.error_message());
                    return false;
                }

                LOG_INFO("Service registered: {} -> {}", service_key, service_value);
                return true;
            }
            catch (const std::exception& e) {
                LOG_ERROR("Exception during service registration: {}", e.what());
                return false;
            }
        }

        // 禁用复制和移动
        Registry(const Registry&) = delete;
        Registry& operator=(const Registry&) = delete;

    private:
        std::shared_ptr<etcd::Client> client_;
        std::unique_ptr<etcd::KeepAlive> keepalive_;
        int64_t lease_id_;
    };

    // 服务发现客户端
    class Discovery {
    public:
        using ptr = std::shared_ptr<Discovery>;
        using ServiceCallback = std::function<void(const std::string&, const std::string&)>;

        Discovery(const std::string& etcd_endpoint,
            const std::string& service_prefix,
            ServiceCallback on_service_added,
            ServiceCallback on_service_removed)
            : client_(std::make_shared<etcd::Client>(etcd_endpoint)),
            on_added_(std::move(on_service_added)),
            on_removed_(std::move(on_service_removed))
        {
            InitializeExistingServices(service_prefix);
            StartWatching(service_prefix);
        }

        ~Discovery() {
            if (watcher_) {
                watcher_->Cancel();
            }
        }

        // 禁用复制和移动
        Discovery(const Discovery&) = delete;
        Discovery& operator=(const Discovery&) = delete;

    private:
        void InitializeExistingServices(const std::string& prefix) {
            try {
                etcd::Response response = client_->ls(prefix).get();

                if (!response.is_ok()) {
                    LOG_ERROR("Failed to list existing services: {}", response.error_message());
                    return;
                }

                for (const auto& value : response.values()) {
                    if (on_added_) {
                        on_added_(value.key(), value.as_string());
                    }
                    LOG_DEBUG("Existing service: {} -> {}", value.key(), value.as_string());
                }
            }
            catch (const std::exception& e) {
                LOG_ERROR("Exception during service discovery init: {}", e.what());
            }
        }

        void StartWatching(const std::string& prefix) {
            watcher_ = std::make_unique<etcd::Watcher>(
                *client_,
                prefix,
                [this](const etcd::Response& resp) { HandleWatchResponse(resp); },
                true  // 递归监听
            );
        }

        void HandleWatchResponse(const etcd::Response& resp) {
            if (!resp.is_ok()) {
                LOG_ERROR("Watch error: {}", resp.error_message());
                return;
            }

            for (const auto& event : resp.events()) {
                switch (event.event_type()) {
                case etcd::Event::EventType::PUT:
                    if (event.kv().key().find("/") != std::string::npos) { // 忽略目录事件
                        if (on_added_) {
                            on_added_(event.kv().key(), event.kv().as_string());
                        }
                        LOG_INFO("Service added: {} -> {}", event.kv().key(), event.kv().as_string());
                    }
                    break;

                case etcd::Event::EventType::DELETE_:
                    if (event.prev_kv().key().find("/") != std::string::npos) {
                        if (on_removed_) {
                            on_removed_(event.prev_kv().key(), event.prev_kv().as_string());
                        }
                        LOG_INFO("Service removed: {} -> {}", event.prev_kv().key(), event.prev_kv().as_string());
                    }
                    break;

                default:
                    LOG_WARN("Unhandled event type: {}", static_cast<int>(event.event_type()));
                }
            }
        }

    private:
        std::shared_ptr<etcd::Client> client_;
        std::unique_ptr<etcd::Watcher> watcher_;
        ServiceCallback on_added_;
        ServiceCallback on_removed_;
    };
}