#pragma once

#include "../common.hpp"
#include "../message.hpp"

namespace bitRpc
{
    namespace server
    {
        class ProviderManager
        {
            friend class CatalogManager;

        public:
            using ptr = std::shared_ptr<ProviderManager>;

            // 服务注册
            void addProvider(const Connection::ptr &conn, const Address &host, const std::string &method)
            {
                Provider::ptr provider;

                {
                    std::unique_lock<std::mutex> lock(mtx_);

                    auto it = conns_.find(conn);
                    if (it != conns_.end())
                    {
                        provider = it->second;
                    }
                    else
                    {
                        provider = std::make_shared<Provider>();
                        conns_.insert(std::make_pair(conn, provider));
                    }

                    auto &providers = providers_[method];
                    providers.insert(provider);
                }

                provider->addMethod(method);
            }

            auto getProvider(const Connection::ptr conn)
            {
                std::unique_lock<std::mutex> lock(mtx_);

                auto it = conns_.find(conn);
                if (it == conns_.end())
                    return Provider::ptr();

                return it->second;
            }

            void delProvider(const Connection::ptr conn)
            {
                std::unique_lock<std::mutex> lock(mtx_);

                auto it = conns_.find(conn);
                if (it == conns_.end())
                    return;

                for (auto &method : it->second->methods)
                {
                    auto &providers = providers_[method];
                    providers.erase(it->second);
                }

                conns_.erase(it);
            }

            std::vector<Address> methodHosts(const std::string &method)
            {
                std::unique_lock<std::mutex> lock(mtx_);

                auto it = providers_.find(method);
                if (it == providers_.end())
                    return std::vector<Address>();

                std::vector<Address> result;
                for (auto &provider : it->second)
                    result.emplace_back(provider->host);

                return result;
            }

        private:
            struct Provider
            {
                using ptr = std::shared_ptr<Provider>;

                std::mutex mtx_;
                Connection::ptr conn;
                Address host;
                std::vector<std::string> methods;

                Provider(const Connection::ptr &c, const Address &h)
                    : conn(c), host(h) {}

                void addMethod(const std::string &method)
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    methods.emplace_back(method);
                }
            };

            std::mutex mtx_;
            // 方法与所有提供者的映射
            std::unordered_map<std::string, std::unordered_set<Provider::ptr>> providers_;
            std::unordered_map<Connection::ptr, Provider::ptr> conns_;
        };

        class ConsumerManager
        {
            friend class CatalogManager;

        public:
            using ptr = std::shared_ptr<ConsumerManager>;

            auto addConsumer(const Connection::ptr &conn, const std::string &method)
            {
                Consumer::ptr consumer;

                {
                    std::unique_lock<std::mutex> lock(mtx_);

                    auto it = conns_.find(conn);
                    if (it != conns_.end())
                    {
                        consumer = it->second;
                    }
                    else
                    {
                        consumer = std::make_shared<Consumer>();
                        conns_.insert(std::make_pair(conn, consumer));
                    }

                    auto &consumers = consumers_[method];
                    consumers.insert(consumer);
                }

                consumer->addMethod(method);

                return consumer;
            }

            void delConsumer(const Connection::ptr &conn)
            {
                std::unique_lock<std::mutex> lock(mtx_);

                auto it = conns_.find(conn);
                if (it == conns_.end())
                    return;

                for (auto &method : it->second->methods)
                {
                    auto &consumers = consumers_[method];
                    consumers.erase(it->second);
                }
                conns_.erase(it);
            }

            void onlineNotify(const std::string &method, const Address &host)
            {
                notify(method, host, ServiceOptype::SERVICE_ONLINE);
            }

            void offlineNotify(const std::string &method, const Address &host)
            {
                notify(method, host, ServiceOptype::SERVICE_OFFLINE);
            }

        private:
            struct Consumer
            {
                using ptr = std::shared_ptr<Consumer>;

                std::mutex mtx_;
                Connection::ptr conn;
                std::vector<std::string> methods;

                Consumer(const Connection::ptr &c) : conn(c) {}

                void addMethod(const std::string &method)
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    methods.emplace_back(method);
                }
            };

            void notify(const std::string &method, const Address &host, ServiceOptype optype)
            {
                std::unique_lock<std::mutex> lock(mtx_);

                auto it = consumers_.find(method);
                if (it == consumers_.end())
                    return;

                auto msg_rqu = MessageFactory::create<ServiceRequest>();
                msg_rqu->setId(generate_uuid());
                msg_rqu->setMType(MType::RQU_SRV);
                msg_rqu->setMethod(method);
                msg_rqu->setHost(host);
                msg_rqu->setOptype(optype);

                for (auto &consumer : it->second)
                {
                    consumer->conn->send(msg_rqu);
                }
            }

            std::mutex mtx_;
            // 方法与所有消费者的映射
            std::unordered_map<std::string, std::unordered_set<Consumer::ptr>> consumers_;
            std::unordered_map<Connection::ptr, Consumer::ptr> conns_;
        };

        class CatalogManager
        {
        public:
            using ptr = std::shared_ptr<CatalogManager>;
            CatalogManager()
                : providers_(std::make_shared<ProviderManager>()), consumers_(std::make_shared<ConsumerManager>())
            {
            }

            void onServiceRequest(const Connection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                ServiceOptype optype = msg->optype();

                if (optype == ServiceOptype::SERVICE_REGISTRY)
                {
                    std::cout << msg->host().first.c_str() << ":" << msg->host().second
                              << "注册服务：" << msg->method().c_str() << std::endl;

                    providers_->addProvider(conn, msg->host(), msg->method());
                    consumers_->onlineNotify(msg->method(), msg->host());

                    return registryResponse(conn, msg);
                }
                else if (optype == ServiceOptype::SERVICE_DISCOVERY)
                {
                    std::cout << "客户端请求服务：" << msg->method().c_str() << std::endl;

                    consumers_->addConsumer(conn, msg->method());

                    return discoveryResponse(conn, msg);
                }
                else
                {
                    std::cout << "未知类型的服务操作请求" << std::endl;
                    return errorResponse(conn, msg);
                }
            }

            void onConnShutdown(const Connection::ptr &conn)
            {
                auto provider = providers_->getProvider(conn);

                if (provider.get() != nullptr)
                {
                    std::cout << provider->host.first.c_str() << ":" << provider->host.second
                              << "服务下线" << std::endl;

                    for (auto &method : provider->methods)
                        consumers_->offlineNotify(method, provider->host);

                    providers_->delProvider(conn);
                }

                consumers_->delConsumer(conn);
            }

        private:
            ProviderManager::ptr providers_;
            ConsumerManager::ptr consumers_;

            void registryResponse(const Connection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();

                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SRV);
                msg_rsp->setRCode(RCode::SUCCESS);
                msg_rsp->setOptype(ServiceOptype::SERVICE_REGISTRY);

                conn->send(msg_rsp);
            }

            void discoveryResponse(const Connection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();

                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SRV);
                msg_rsp->setOptype(ServiceOptype::SERVICE_DISCOVERY);

                std::vector<Address> hosts = providers_->methodHosts(msg->method());

                if (hosts.empty())
                {
                    msg_rsp->setRCode(RCode::SVCERR);
                    return conn->send(msg_rsp);
                }

                msg_rsp->setRCode(RCode::SUCCESS);
                msg_rsp->setMethod(msg->method());
                msg_rsp->setHost(hosts);

                return conn->send(msg_rsp);
            }

            void errorResponse(const Connection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();

                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SRV);
                msg_rsp->setRCode(RCode::OPTERR);
                msg_rsp->setOptype(ServiceOptype::SERVICE_UNKNOWN);

                conn->send(msg_rsp);
            }
        };
    }
}