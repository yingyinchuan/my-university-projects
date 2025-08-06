#pragma once

#include "../common.hpp"

#include "../netflux.hpp"
#include "../message.hpp"

namespace bitRpc
{
    namespace server
    {
        enum class ValueType
        {
            INTEGER,
            NUMBER,
            STRING,
            ARRARY,
            OBJECT,
            BOOLEAN,
        };

        using ParamDescribe = std::pair<std::string, ValueType>;
        using ServiceCallback = std::function<void(const json &, json &)>;

        class ServiceDescribe
        {
        public:
            using ptr = std::shared_ptr<ServiceDescribe>;

            ServiceDescribe(std::string &&method, std::vector<ParamDescribe> &&desc, ValueType vtype, ServiceCallback &&handler)
                : method_name_(std::move(method)), params_desc_(std::move(desc)), return_vtype_(vtype), callback_(handler)
            {
            }

            const std::string &method() const
            {
                return method_name_;
            }

            bool paramCheck(const json &params)
            {
                for (auto &desc : params_desc_)
                {
                    if (!params.contains(desc.first))
                    {
                        std::cerr << desc.first.c_str() << "参数字段缺失" << std::endl;
                        return false;
                    }

                    if (!check(desc.second, params[desc.first]))
                    {
                        std::cerr << desc.first.c_str() << "类型校验失败" << std::endl;
                        return false;
                    }
                }

                return true;
            }

            bool call(const json &params, json &result)
            {
                callback_(params, result);
                if (!check(return_vtype_, result))
                {
                    std::cerr << "服务响应校验失败" << std::endl;
                    return false;
                }

                return true;
            }

        private:
            std::string method_name_;
            std::vector<ParamDescribe> params_desc_;
            ValueType return_vtype_;
            ServiceCallback callback_;

            bool check(ValueType vtype, const json &val)
            {
                switch (vtype)
                {
                case ValueType::INTEGER:
                    return val.is_number_integer();
                case ValueType::NUMBER:
                    return val.is_number();
                case ValueType::STRING:
                    return val.is_string();
                case ValueType::ARRARY:
                    return val.is_array();
                case ValueType::OBJECT:
                    return val.is_object();
                case ValueType::BOOLEAN:
                    return val.is_boolean();
                default:
                    return false;
                }
            }
        };

        class SDescribeBuilder
        {
        public:
            void setMethodName(std::string name)
            {
                method_name_ = name;
            }

            void addParamDesc(const std::string &name, ValueType vtype)
            {
                params_desc_.push_back(ParamDescribe(name, vtype));
            }

            void setReturnType(ValueType vtype)
            {
                return_vtype_ = vtype;
            }

            void setHandler(const ServiceCallback &handler)
            {
                callback_ = handler;
            }

            ServiceDescribe::ptr build()
            {
                return std::make_shared<ServiceDescribe>(
                    std::move(method_name_), std::move(params_desc_), return_vtype_, std::move(callback_));
            }

        private:
            std::string method_name_;
            std::vector<ParamDescribe> params_desc_;
            ValueType return_vtype_;
            ServiceCallback callback_;
        };

        class ServiceManager
        {
        public:
            using ptr = std::shared_ptr<ServiceManager>;

            void insert(const ServiceDescribe::ptr &desc)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                services_.insert(std::make_pair(desc->method(), desc));
            }

            ServiceDescribe::ptr select(const std::string &method)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                auto it = services_.find(method);
                if (it == services_.end())
                {
                    return ServiceDescribe::ptr();
                }

                return it->second;
            }

            void remove(const std::string &method)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                services_.erase(method);
            }

        private:
            std::mutex mtx_;
            std::unordered_map<std::string, ServiceDescribe::ptr> services_;
        };

        class RpcRouter
        {
        public:
            using ptr = std::shared_ptr<RpcRouter>;
            RpcRouter() : service_manager_(std::make_shared<ServiceManager>()) {}

            void onRpcRequst(const Connection::ptr &conn, RpcRequest::ptr &request)
            {
                auto service = service_manager_->select(request->method());
                if (service.get() == nullptr)
                {
                    std::cerr << "对应服务缺失：" << request->method().c_str() << std::endl;
                    return response(conn, request, json(), RCode::SVCERR);
                }

                if (service->paramCheck(request->param()) == false)
                {
                    std::cerr << "参数校验失败：" << request->method().c_str() << std::endl;
                    return response(conn, request, json(), RCode::PARERR);
                }

                json result;
                if (service->call(request->param(), result) == false)
                {
                    std::cerr << "结果校验失败：" << request->method().c_str() << std::endl;
                    return response(conn, request, json(), RCode::TYPEER);
                }

                response(conn, request, result, RCode::SUCCESS);
            }

            void registryService(const ServiceDescribe::ptr &service)
            {
                service_manager_->insert(service);
            }

            void deregisterService(const std::string &service)
            {
                service_manager_->remove(service);
            }

        private:
            ServiceManager::ptr service_manager_;

            void response(const Connection::ptr &conn, const RpcRequest::ptr &req, const json &result, RCode rcode)
            {
                auto msg = MessageFactory::create<RpcResponse>();
                msg->setId(req->rid());
                msg->setRCode(rcode);
                msg->setResult(result);
                msg->setMType(MType::RSP_RPC);
                conn->send(msg);
            }
        };
    }
}