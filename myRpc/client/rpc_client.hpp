#pragma once

#include "../dispatcher.hpp"
#include "requestor.hpp"
#include "rpc_caller.hpp"
#include "rpc_catalog.hpp"
#include "rpc_topic.hpp"

namespace bitRpc
{
    namespace client
    {
        class RegistryClient
        {
        public:
            using ptr = std::shared_ptr<RegistryClient>;

            RegistryClient(const std::string &ip, int port)
                : requestor_(std::make_shared<Requestor>()),
                  provider_(std::make_shared<Provider>(requestor_)),
                  dispatcher_(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&Requestor::onResponse, requestor_.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                dispatcher_->registerHandler<Message>(MType::RSP_SRV, rsp_cb);

                auto msg_cb = std::bind(&Dispatcher::onMessage, dispatcher_.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                client_ = ClientFactory::create(ip, port);
                client_->setMessageCallback(msg_cb);
                client_->connect();
            }

            bool registryMethod(const std::string &method, const Address &host)
            {
                return provider_->registryMethod(client_->connection(), method, host);
            }

        private:
            Requestor::ptr requestor_;
            Provider::ptr provider_;
            Dispatcher::ptr dispatcher_;
            Client::ptr client_;
        };

        class DiscoveryClient
        {
        public:
            using ptr = std::shared_ptr<DiscoveryClient>;

            DiscoveryClient(const std::string &ip, int port, const Consumer::OfflineCallback &cb)
                : requestor_(std::make_shared<Requestor>()),
                  consumer_(std::make_shared<Consumer>(requestor_, cb)),
                  dispatcher_(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&Requestor::onResponse, requestor_.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                dispatcher_->registerHandler<Message>(MType::RSP_SRV, rsp_cb);

                auto rqu_cb = std::bind(&Consumer::OnServiceRequest, consumer_.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                dispatcher_->registerHandler<ServiceRequest>(MType::RQU_SRV, rqu_cb);

                auto msg_cb = std::bind(&Dispatcher::onMessage, dispatcher_.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                client_ = ClientFactory::create(ip, port);
                client_->setMessageCallback(msg_cb);
                client_->connect();
            }

            bool discoveryMethod(const std::string &method, Address &host)
            {
                return consumer_->discoveryMethod(client_->connection(), method, host);
            }

        private:
            Requestor::ptr requestor_;
            Consumer::ptr consumer_;
            Dispatcher::ptr dispatcher_;
            Client::ptr client_;
        };

        class RpcClient
        {
        public:
            using ptr = std::shared_ptr<RpcClient>;

            RpcClient(bool enableDiscovery, const std::string &ip, int port)
                : enableDiscovery_(enableDiscovery),
                  requestor_(std::make_shared<Requestor>()),
                  dispatcher_(std::make_shared<Dispatcher>()),
                  caller_(std::make_shared<RpcCaller>(requestor_))
            {

                auto rsp_cb = std::bind(&client::Requestor::onResponse, requestor_.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                dispatcher_->registerHandler<Message>(MType::RSP_RPC, rsp_cb);

                if (enableDiscovery_)
                {
                    auto offline_cb = std::bind(&RpcClient::delClient, this, std::placeholders::_1);
                    discovery_client_ = std::make_shared<DiscoveryClient>(ip, port, offline_cb);
                }
                else
                {
                    auto message_cb = std::bind(&Dispatcher::onMessage, dispatcher_.get(),
                                                std::placeholders::_1, std::placeholders::_2);
                    rpc_client_ = ClientFactory::create(ip, port);
                    rpc_client_->setMessageCallback(message_cb);
                    rpc_client_->connect();
                }
            }

            bool call(const std::string &method, const json &params, json &result)
            {
                // 获取服务提供者：1. 服务发现；  2. 固定服务提供者
                Client::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                // 3. 通过客户端连接，发送rpc请求
                return caller_->call(client->connection(), method, params, result);
            }

            bool call(const std::string &method, const json &params, RpcCaller::JsonAsyncResponse &result)
            {
                Client::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                // 3. 通过客户端连接，发送rpc请求
                return caller_->call(client->connection(), method, params, result);
            }

            bool call(const std::string &method, const json &params, RpcCaller::JsonResponseCallback &cb)
            {
                Client::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                // 3. 通过客户端连接，发送rpc请求
                return caller_->call(client->connection(), method, params, cb);
            }

        private:
            struct AddressHash
            {
                size_t operator()(const Address &host) const
                {
                    std::string addr = host.first + std::to_string(host.second);
                    return std::hash<std::string>{}(addr);
                }
            };

            bool enableDiscovery_;
            DiscoveryClient::ptr discovery_client_;

            Requestor::ptr requestor_;
            RpcCaller::ptr caller_;

            Dispatcher::ptr dispatcher_;
            // 用来发现未启用服务
            Client::ptr rpc_client_;

            std::mutex mtx_;
            // 用于服务发现的客户端连接池
            std::unordered_map<Address, Client::ptr, AddressHash> rpc_clients_;

            Client::ptr newClient(const Address &host)
            {
                auto message_cb = std::bind(&Dispatcher::onMessage, dispatcher_.get(),
                                            std::placeholders::_1, std::placeholders::_2);
                auto client = ClientFactory::create(host.first, host.second);
                client->setMessageCallback(message_cb);
                client->connect();
                putClient(host, client);
                return client;
            }

            Client::ptr getClient(const Address &host)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                auto it = rpc_clients_.find(host);
                if (it == rpc_clients_.end())
                {
                    return Client::ptr();
                }
                return it->second;
            }

            Client::ptr getClient(const std::string method)
            {
                Client::ptr client;
                if (enableDiscovery_)
                {
                    // 1. 通过服务发现，获取服务提供者地址信息
                    Address host;
                    bool ret = discovery_client_->discoveryMethod(method, host);
                    if (ret == false)
                    {
                        std::cout << "当前 %s 服务" << method.c_str() << "没有找到服务提供者" << std::endl;
                        return Client::ptr();
                    }

                    if (getClient(host).get() == nullptr)
                        client = newClient(host);
                }
                else
                {
                    client = rpc_client_;
                }

                return client;
            }

            void putClient(const Address &host, Client::ptr &client)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                rpc_clients_.insert(std::make_pair(host, client));
            }

            void delClient(const Address &host)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                rpc_clients_.erase(host);
            }
        };

        class TopicClient
        {
        public:
            TopicClient(const std::string &host, int port)
                : _requestor(std::make_shared<Requestor>()),
                  _dispatcher(std::make_shared<Dispatcher>()),
                  _topic_manager(std::make_shared<TopicManager>(_requestor))
            {

                auto rsp_cb = std::bind(&Requestor::onResponse, _requestor.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<Message>(MType::RSP_TOP, rsp_cb);

                auto msg_cb = std::bind(&TopicManager::onPublish, _topic_manager.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<TopicRequest>(MType::RQU_TOP, msg_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(),
                                            std::placeholders::_1, std::placeholders::_2);
                _rpc_client = ClientFactory::create(bitRpc::HOST, bitRpc::HOST_PORT);
                _rpc_client->setMessageCallback(message_cb);
                _rpc_client->connect();
            }
            bool create(const std::string &key)
            {
                return _topic_manager->create(_rpc_client->connection(), key);
            }
            bool remove(const std::string &key)
            {
                return _topic_manager->remove(_rpc_client->connection(), key);
            }
            bool subscribe(const std::string &key, const TopicManager::SubCallback &cb)
            {
                return _topic_manager->subscribe(_rpc_client->connection(), key, cb);
            }
            bool cancel(const std::string &key)
            {
                return _topic_manager->cancel(_rpc_client->connection(), key);
            }
            bool publish(const std::string &key, const std::string &msg)
            {
                return _topic_manager->publish(_rpc_client->connection(), key, msg);
            }
            void shutdown()
            {
                _rpc_client->shutdown();
            }

        private:
            Requestor::ptr _requestor;
            TopicManager::ptr _topic_manager;
            Dispatcher::ptr _dispatcher;
            Client::ptr _rpc_client; // 用于未启用服务发现
        };
    }
}