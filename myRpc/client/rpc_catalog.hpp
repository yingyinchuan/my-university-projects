#pragma once

#include "../common.hpp"
#include "requestor.hpp"

namespace bitRpc
{
    namespace client
    {
        class Provider
        {
        public:
            using ptr = std::shared_ptr<Provider>;

            Provider(const Requestor::ptr &requestor)
                : requestor_(requestor) {}

            bool registryMethod(const Connection::ptr &conn, const std::string &method, const Address &host)
            {
                auto rqu_msg = MessageFactory::create<ServiceRequest>();

                rqu_msg->setId(generate_uuid());
                rqu_msg->setMType(MType::RQU_SRV);
                rqu_msg->setMethod(method);
                rqu_msg->setHost(host);
                rqu_msg->setOptype(ServiceOptype::SERVICE_REGISTRY);

                Message::ptr rsp_msg;
                bool ret = requestor_->send(conn, rqu_msg, rsp_msg);
                if (ret == false)
                {
                    std::cerr << method.c_str() << "服务注册失败" << std::endl;
                    return false;
                }

                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(rsp_msg);
                if (service_rsp.get() == nullptr)
                {
                    std::cerr << "响应实列化失败" << std::endl;
                    return false;
                }

                if (service_rsp->rcode() != RCode::SUCCESS)
                {
                    std::cerr << "服务注册错误：" << errReason(service_rsp->rcode()).c_str() << std::endl;
                    return false;
                }

                return true;
            }

        private:
            Requestor::ptr requestor_;
        };

        class Consumer
        {
        public:
            using OfflineCallback = std::function<void(const Address &)>;
            using ptr = std::shared_ptr<Consumer>;

            Consumer(const Requestor::ptr &requestor, const OfflineCallback &cb)
                : requestor_(requestor), offline_cb_(cb) {}

            bool discoveryMethod(const Connection::ptr &conn, const std::string &method, Address &host)
            {
                {
                    std::unique_lock<std::mutex> lock(mtx_);

                    auto it = method_hosts_.find(method);
                    if (it != method_hosts_.end())
                    {
                        if (!it->second->empty())
                        {
                            host = it->second->chooseHost();
                            return true;
                        }
                    }
                }

                auto rqu_msg = MessageFactory::create<ServiceRequest>();

                rqu_msg->setId(generate_uuid());
                rqu_msg->setMType(MType::RQU_SRV);
                rqu_msg->setMethod(method);
                rqu_msg->setOptype(ServiceOptype::SERVICE_DISCOVERY);

                Message::ptr rsp_msg;
                bool ret = requestor_->send(conn, rqu_msg, rsp_msg);
                if (ret == false)
                {
                    std::cerr << "服务发现失败" << std::endl;
                    return false;
                }

                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(rsp_msg);
                if (service_rsp.get() == nullptr)
                {
                    std::cerr << "响应实列化失败" << std::endl;
                    return false;
                }

                if (service_rsp->rcode() != RCode::SUCCESS)
                {
                    std::cerr << "服务发现错误：" << errReason(service_rsp->rcode()).c_str() << std::endl;
                    return false;
                }

                std::unique_lock<std::mutex> lock(mtx_);

                auto method_host = std::make_shared<MethodHost>(service_rsp->hosts());
                if (method_host->empty())
                {
                    std::cerr << "未能成功发现主机提供服务：" << method.c_str() << std::endl;
                    return false;
                }

                host = method_host->chooseHost();
                method_hosts_.insert(std::make_pair(method, method_host));
                return true;
            }

            // 请求上线或者下线服务
            void OnServiceRequest(const Connection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto optype = msg->optype();
                std::string method = msg->method();

                std::unique_lock<std::mutex> lock(mtx_);

                if (optype == ServiceOptype::SERVICE_ONLINE)
                {
                    auto it = method_hosts_.find(method);
                    if (it == method_hosts_.end())
                    {
                        auto method_host = std::make_shared<MethodHost>();
                        method_host->addHost(msg->host());
                        method_hosts_.insert(std::make_pair(method, method_host));
                    }
                    else
                    {
                        it->second->addHost(msg->host());
                    }
                }
                else if (optype == ServiceOptype::SERVICE_OFFLINE)
                {
                    auto it = method_hosts_.find(method);
                    if (it == method_hosts_.end())
                        return;

                    it->second->removeHost(msg->host());
                    offline_cb_(msg->host());
                }
            }

        private:
            class MethodHost
            {
            public:
                using ptr = std::shared_ptr<MethodHost>;

                MethodHost() : idx_(0) {}
                MethodHost(const std::vector<Address> &hosts)
                    : hosts_(hosts.begin(), hosts.end()), idx_(0) {}

                void addHost(const Address &host)
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    hosts_.emplace_back(host);
                }

                void removeHost(const Address &host)
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    hosts_.remove(host);
                }

                Address chooseHost()
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    if (hosts_.empty())
                        return Address();

                    auto it = hosts_.begin();
                    std::advance(it, idx_++ % hosts_.size());

                    return *it;
                }

                bool empty()
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    return hosts_.empty();
                }

            private:
                std::mutex mtx_;
                size_t idx_;
                std::list<Address> hosts_;
            };

            OfflineCallback offline_cb_;
            std::mutex mtx_;
            std::unordered_map<std::string, MethodHost::ptr> method_hosts_;
            Requestor::ptr requestor_;
        };
    }
}