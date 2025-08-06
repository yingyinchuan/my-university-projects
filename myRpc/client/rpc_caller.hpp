#pragma once

#include "requestor.hpp"

namespace bitRpc
{
    namespace client
    {
        class RpcCaller
        {
        public:
            using ptr = std::shared_ptr<RpcCaller>;
            using JsonAsyncResponse = std::future<json>;
            using JsonResponseCallback = std::function<void(const json)>;

            RpcCaller(Requestor::ptr &requestor) : requestor_(requestor) {}

            bool call(const Connection::ptr &conn, const std::string &method,
                      const json &params, json &result)
            {
                std::cerr << "同步调用处理中..." << std::endl;

                auto rqu_msg = MessageFactory::create<RpcRequest>();

                rqu_msg->setId(generate_uuid());
                rqu_msg->setMType(MType::RQU_RPC);
                rqu_msg->setMethod(method);
                rqu_msg->setParams(params);

                Message::ptr rsp_msg;
                bool ret = requestor_->send(conn, std::dynamic_pointer_cast<Message>(rqu_msg), rsp_msg);

                if (ret == false)
                {
                    std::cerr << "同步调用时失败" << std::endl;
                    return false;
                }

                std::cerr << "响应结果获取中..." << std::endl;

                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(rsp_msg);
                if (!rpc_rsp_msg)
                {
                    std::cerr << "响应实列化失败" << std::endl;
                    return false;
                }

                if (rpc_rsp_msg->rcode() != RCode::SUCCESS)
                {
                    std::cerr << "RPC处理时错误：" << errReason(rpc_rsp_msg->rcode()) << std::endl;
                    return false;
                }

                result = rpc_rsp_msg->result();
                std::cerr << "RPC同步调用成功" << std::endl;
                return true;
            }

            bool call(const Connection::ptr &conn, const std::string &method,
                      const json &params, JsonAsyncResponse &result)
            {
                std::cerr << "异步调用处理中..." << std::endl;

                auto rqu_msg = MessageFactory::create<RpcRequest>();

                rqu_msg->setId(generate_uuid());
                rqu_msg->setMType(MType::RQU_RPC);
                rqu_msg->setMethod(method);
                rqu_msg->setParams(params);

                auto rsp_promise = std::make_shared<std::promise<json>>();
                result = rsp_promise->get_future();
                Requestor::RequestCallback cb =
                    std::bind(&RpcCaller::AsyncCall, this, rsp_promise, std::placeholders::_1);

                bool ret = requestor_->send(conn, std::dynamic_pointer_cast<Message>(rqu_msg), cb);

                if (ret == false)
                {
                    std::cerr << "异步调用时失败" << std::endl;
                    return false;
                }
                return true;
            }

            bool call(const Connection::ptr &conn, const std::string &method,
                      const json &params, JsonResponseCallback &cb)
            {
                std::cerr << "异步调用处理中..." << std::endl;

                auto rqu_msg = MessageFactory::create<RpcRequest>();

                rqu_msg->setId(generate_uuid());
                rqu_msg->setMType(MType::RQU_RPC);
                rqu_msg->setMethod(method);
                rqu_msg->setParams(params);

                Requestor::RequestCallback rqu_cb =
                    std::bind(&RpcCaller::Callback, this, cb, std::placeholders::_1);
                bool ret = requestor_->send(conn, std::dynamic_pointer_cast<Message>(rqu_msg), rqu_cb);
                if (ret == false)
                {
                    std::cerr << "回调请求时失败" << std::endl;
                    return false;
                }
                return true;
            }

        private:
            Requestor::ptr requestor_;

            void AsyncCall(std::shared_ptr<std::promise<json>> result, const Message::ptr &msg)
            {
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(msg);
                if (!rpc_rsp_msg)
                {
                    std::cerr << "响应实列化失败" << std::endl;
                    return;
                }

                if (rpc_rsp_msg->rcode() != RCode::SUCCESS)
                {
                    std::cerr << "RPC处理时错误：" << errReason(rpc_rsp_msg->rcode()) << std::endl;
                    return;
                }

                result->set_value(rpc_rsp_msg->result());
            }

            void Callback(const JsonResponseCallback &cb, const Message::ptr &msg)
            {
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(msg);
                if (!rpc_rsp_msg)
                {
                    std::cerr << "响应实列化失败" << std::endl;
                    return;
                }
                if (rpc_rsp_msg->rcode() != RCode::SUCCESS)
                {
                    std::cerr << "RPC处理时错误：" << errReason(rpc_rsp_msg->rcode()) << std::endl;
                    return;
                }
                cb(rpc_rsp_msg->result());
            }
        };
    }
}