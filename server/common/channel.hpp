#pragma once
#include <brpc/channel.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <atomic>
#include <memory>
#include "logger.hpp"

namespace bite_im {
    // 单个服务的信道管理类
    class ServiceChannel {
    public:
        using ptr = std::shared_ptr<ServiceChannel>;
        using ChannelPtr = std::shared_ptr<brpc::Channel>;

        explicit ServiceChannel(const std::string& name)
            : service_name_(name) {
        }

        // 添加或更新节点信道
        void append(const std::string& host) {
            auto channel = std::make_shared<brpc::Channel>();
            brpc::ChannelOptions options;
            options.connect_timeout_ms = -1;
            options.timeout_ms = -1;
            options.max_retry = 3;
            options.protocol = "baidu_std";

            if (channel->Init(host.c_str(), &options) != 0) {
                LOG_ERROR("初始化{}-{}信道失败!", service_name_, host);
                return;
            }

            std::lock_guard<std::mutex> lock(mutex_);
            // 检查是否已存在该主机
            auto it = host_index_.find(host);
            if (it != host_index_.end()) {
                // 更新现有信道
                channels_[it->second].second = channel;
                LOG_DEBUG("更新{}-{}信道", service_name_, host);
            }
            else {
                // 添加新信道
                host_index_[host] = channels_.size();
                channels_.emplace_back(host, channel);
            }
        }

        // 移除节点信道
        void remove(const std::string& host) {
            std::lock_guard<std::mutex> lock(mutex_);

            auto it = host_index_.find(host);
            if (it == host_index_.end()) {
                LOG_WARN("{}-{}节点删除信道时未找到记录", service_name_, host);
                return;
            }

            const size_t idx = it->second;
            if (idx != channels_.size() - 1) {
                // 将最后一个元素移动到被删除位置
                channels_[idx] = std::move(channels_.back());
                // 更新被移动元素的索引
                host_index_[channels_[idx].first] = idx;
            }

            // 移除最后一个元素
            channels_.pop_back();
            host_index_.erase(host);
        }

        // 通过RR轮转策略获取Channel
        ChannelPtr choose() {
            // 无锁读取大小
            if (channels_.empty()) {
                LOG_ERROR("当前没有能够提供{}服务的节点!", service_name_);
                return nullptr;
            }

            // 原子操作避免锁竞争
            const size_t idx = index_++;
            std::lock_guard<std::mutex> lock(mutex_);
            return channels_[idx % channels_.size()].second;
        }

    private:
        std::mutex mutex_;
        std::atomic<size_t> index_{ 0 };        // 原子计数器
        std::string service_name_;            // 服务名称

        // 使用pair存储，便于快速删除
        std::vector<std::pair<std::string, ChannelPtr>> channels_;
        std::unordered_map<std::string, size_t> host_index_; // 主机到索引的映射
    };

    // 总体服务信道管理类
    class ServiceManager {
    public:
        using ptr = std::shared_ptr<ServiceManager>;

        // 获取指定服务的节点信道
        ServiceChannel::ChannelPtr choose(const std::string& service_name) {
            std::lock_guard<std::mutex> lock(mutex_);
            auto it = services_.find(service_name);
            if (it != services_.end()) {
                return it->second->choose();
            }
            LOG_ERROR("当前没有注册{}服务的节点!", service_name);
            return nullptr;
        }

        // 声明关注的服务
        void declared(const std::string& service_name) {
            std::lock_guard<std::mutex> lock(mutex_);
            follow_services_.insert(service_name);
        }

        // 服务上线回调
        void onServiceOnline(const std::string& service_instance, const std::string& host) {
            const std::string service_name = getServiceName(service_instance);

            ServiceChannel::ptr channel;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                // 检查是否关注此服务
                if (follow_services_.find(service_name) == follow_services_.end()) {
                    LOG_DEBUG("忽略未关注服务{}-{}上线", service_name, host);
                    return;
                }

                // 获取或创建服务信道
                auto it = services_.find(service_name);
                if (it != services_.end()) {
                    channel = it->second;
                }
                else {
                    channel = std::make_shared<ServiceChannel>(service_name);
                    services_.emplace(service_name, channel);
                }
            }

            channel->append(host);
            LOG_DEBUG("添加{}-{}服务节点", service_name, host);
        }

        // 服务下线回调
        void onServiceOffline(const std::string& service_instance, const std::string& host) {
            const std::string service_name = getServiceName(service_instance);

            ServiceChannel::ptr channel;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                // 检查是否关注此服务
                if (follow_services_.find(service_name) == follow_services_.end()) {
                    LOG_DEBUG("忽略未关注服务{}-{}下线", service_name, host);
                    return;
                }

                auto it = services_.find(service_name);
                if (it != services_.end()) {
                    channel = it->second;
                }
            }

            if (channel) {
                channel->remove(host);
                LOG_DEBUG("移除{}-{}服务节点", service_name, host);
            }
            else {
                LOG_WARN("移除{}节点时未找到服务实例", service_name);
            }
        }

    private:
        std::string getServiceName(const std::string& service_instance) const {
            size_t pos = service_instance.find_last_of('/');
            if (pos != std::string::npos) {
                return service_instance.substr(0, pos);
            }
            return service_instance;
        }

    private:
        std::mutex mutex_;
        std::unordered_set<std::string> follow_services_;  // 关注的服务集合
        std::unordered_map<std::string, ServiceChannel::ptr> services_;  // 服务管理映射
    };

}  // namespace im