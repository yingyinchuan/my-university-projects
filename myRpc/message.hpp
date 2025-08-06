#pragma once

#include "common.hpp"

#include "fields.hpp"
#include "abstract.hpp"

namespace bitRpc
{
    using Address = std::pair<std::string, int>;

    static const std::map<RCode, std::string> err_map{
        {RCode::SUCCESS, "操作成功"},
        {RCode::PARERR, "解析错误"},
        {RCode::TYPEER, "类型错误"},
        {RCode::MSGERR, "非法消息"},
        {RCode::DISCON, "连接断开"},
        {RCode::PARAME, "参数无效"},
        {RCode::SVCERR, "查无服务"},
        {RCode::OPTERR, "无效操作"},
        {RCode::TOPERR, "查无主题"},
        {RCode::INTERR, "内部错误"}};

    static std::string errReason(RCode code)
    {
        auto it = err_map.find(code);
        if (it == err_map.end())
            return "未知错误";

        return it->second;
    }

    std::string generate_uuid()
    {
        uuid_t bin_uuid;
        uuid_generate_random(bin_uuid);
        char str_uuid[37];
        uuid_unparse_lower(bin_uuid, str_uuid);
        return std::string(str_uuid);
    }

    class JsonMessage : public Message
    {
    public:
        using ptr = std::shared_ptr<JsonMessage>;

        std::string serialize() override
        {
            try
            {
                return data_.dump();
            }
            catch (const std::exception &e)
            {
                std::cerr << "序列化失败: " << e.what() << std::endl;
                return std::string();
            }
        }

        bool unserialize(const std::string &msg) override
        {
            try
            {
                data_ = json::parse(msg);
                return true;
            }
            catch (const std::exception &e)
            {
                std::cerr << "反序列化失败: " << e.what() << std::endl;
                return false;
            }
        }

        bool check() override
        {
            return data_.contains(RCODE) &&
                   data_[RCODE].is_number_integer();
        }

    protected:
        json data_;
    };

    class JsonRequest : public JsonMessage
    {
    public:
        using ptr = std::shared_ptr<JsonRequest>;
    };

    class JsonResponse : public JsonMessage
    {
    public:
        using ptr = std::shared_ptr<JsonResponse>;

        bool check() override
        {
            if (!data_.contains(RCODE))
            {
                std::cerr << "响应中缺少 RCODE。" << std::endl;
                return false;
            }

            if (!data_[RCODE].is_number_integer())
            {
                std::cerr << "RCODE 不是整数类型。" << std::endl;
                return false;
            }

            return true;
        }

        RCode rcode() const
        {
            return static_cast<RCode>(data_[RCODE].get<int>());
        }

        void setRCode(RCode rcode)
        {
            data_[RCODE] = static_cast<int>(rcode);
        }
    };

    class RpcRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<RpcRequest>;

        bool check() override
        {
            if (!data_.contains(METHOD) ||
                !data_[METHOD].is_string())
            {
                std::cerr << "RPC 请求中缺少 METHOD 或 METHOD 不是字符串类型。" << std::endl;
                return false;
            }

            if (!data_.contains(PARAMS) ||
                !data_[PARAMS].is_object())
            {
                std::cerr << "RPC 请求中缺少 PARAMS 或 PARAMS 不是对象类型。" << std::endl;
                return false;
            }

            return true;
        }

        std::string method() const
        {
            return data_[METHOD].get<std::string>();
        }

        void setMethod(const std::string &method_name)
        {
            data_[METHOD] = method_name;
        }

        json param() const
        {
            return data_[PARAMS];
        }

        void setParams(const json &params)
        {
            data_[PARAMS] = params;
        }
    };

    class TopicRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<TopicRequest>;

        bool check() override
        {
            if (!data_.contains(TOPIC_KEY) ||
                !data_[TOPIC_KEY].is_string())
            {
                std::cerr << "主题请求中缺少 TOPIC_KEY 或 TOPIC_KEY 不是字符串类型。" << std::endl;
                return false;
            }

            if (!data_.contains(OPTYPE) ||
                !data_[OPTYPE].is_number_integer())
            {
                std::cerr << "主题请求中缺少 OPTYPE 或 OPTYPE 不是整数类型。" << std::endl;
                return false;
            }

            if (static_cast<TopicOptype>(data_[OPTYPE].get<int>()) == TopicOptype::TOPIC_PUBLISH &&
                (!data_.contains(TOPIC_MSG) || !data_[TOPIC_MSG].is_string()))
            {
                std::cerr << "主题发布请求中缺少 TOPIC_MSG 或 TOPIC_MSG 不是字符串类型。" << std::endl;
                return false;
            }

            return true;
        }

        std::string topicKey() const
        {
            return data_[TOPIC_KEY].get<std::string>();
        }

        void setTopicKey(const std::string &key)
        {
            data_[TOPIC_KEY] = key;
        }

        TopicOptype optype() const
        {
            return static_cast<TopicOptype>(data_[OPTYPE].get<int>());
        }

        void setOptype(TopicOptype optype)
        {
            data_[OPTYPE] = static_cast<int>(optype);
        }

        std::string topicMsg() const
        {
            return data_[TOPIC_MSG].get<std::string>();
        }

        void setTopicMsg(const std::string &msg)
        {
            data_[TOPIC_MSG] = msg;
        }
    };

    class ServiceRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<ServiceRequest>;

        bool check() override
        {
            if (!data_.contains(METHOD) ||
                !data_[METHOD].is_string())
            {
                std::cerr << "服务请求中缺少 METHOD 或 METHOD 不是字符串类型。" << std::endl;
                return false;
            }

            if (!data_.contains(OPTYPE) ||
                !data_[OPTYPE].is_number_integer())
            {
                std::cerr << "服务请求中缺少 OPTYPE 或 OPTYPE 不是整数类型。" << std::endl;
                return false;
            }

            if (static_cast<ServiceOptype>(data_[OPTYPE].get<int>()) != ServiceOptype::SERVICE_DISCOVERY &&
                (!data_.contains(HOST) || !data_[HOST].is_object() ||
                 !data_[HOST].contains(HOST_IP) || !data_[HOST][HOST_IP].is_string() ||
                 !data_[HOST].contains(HOST_PORT) || !data_[HOST][HOST_PORT].is_number_integer()))
            {
                std::cerr << "服务请求中的 HOST 信息不正确。" << std::endl;
                return false;
            }

            return true;
        }

        std::string method() const
        {
            return data_[METHOD].get<std::string>();
        }

        void setMethod(const std::string &name)
        {
            data_[METHOD] = name;
        }

        ServiceOptype optype() const
        {
            return static_cast<ServiceOptype>(data_[OPTYPE].get<int>());
        }

        void setOptype(ServiceOptype optype)
        {
            data_[OPTYPE] = static_cast<int>(optype);
        }

        Address host() const
        {
            Address addr;
            addr.first = data_[HOST][HOST_IP].get<std::string>();
            addr.second = data_[HOST][HOST_PORT].get<int>();
            return addr;
        }

        void setHost(const Address &host)
        {
            json value;
            value[HOST_IP] = host.first;
            value[HOST_PORT] = host.second;
            data_[HOST] = value;
        }
    };

    class RpcResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<RpcResponse>;

        bool check() override
        {
            if (!data_.contains(RCODE) ||
                !data_[RCODE].is_number_integer())
            {
                std::cerr << "响应中缺少 RCODE 或 RCODE 不是整数类型。" << std::endl;
                return false;
            }

            if (!data_.contains(RESULT))
            {
                std::cerr << "响应中缺少 RESULT。" << std::endl;
                return false;
            }

            return true;
        }

        json result() const
        {
            return data_[RESULT];
        }

        void setResult(const json &result)
        {
            data_[RESULT] = result;
        }
    };

    class TopicResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<TopicResponse>;
    };

    class ServiceResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<ServiceResponse>;

        bool check() override
        {
            if (!data_.contains(RCODE) ||
                !data_[RCODE].is_number_integer())
            {
                std::cerr << "服务响应中缺少 RCODE 或 RCODE 不是整数类型。" << std::endl;
                return false;
            }

            if (!data_.contains(OPTYPE) ||
                !data_[OPTYPE].is_number_integer())
            {
                std::cerr << "服务响应中缺少 OPTYPE 或 OPTYPE 不是整数类型。" << std::endl;
                return false;
            }

            if (static_cast<ServiceOptype>(data_[OPTYPE].get<int>()) == ServiceOptype::SERVICE_DISCOVERY &&
                (!data_.contains(METHOD) || !data_[METHOD].is_string() ||
                 !data_.contains(HOST) || !data_[HOST].is_array()))
            {
                std::cerr << "服务发现响应中的 METHOD 或 HOST 字段不正确。" << std::endl;
                return false;
            }

            return true;
        }

        ServiceOptype optype() const
        {
            return static_cast<ServiceOptype>(data_[OPTYPE].get<int>());
        }

        void setOptype(ServiceOptype optype)
        {
            data_[OPTYPE] = static_cast<int>(optype);
        }

        std::string method() const
        {
            return data_[METHOD].get<std::string>();
        }

        void setMethod(const std::string &method)
        {
            data_[METHOD] = method;
        }

        void setHost(const std::vector<Address> &addrs)
        {
            data_[HOST] = json::array(); // 清空现有数据
            for (const auto &addr : addrs)
            {
                json value;
                value[HOST_IP] = addr.first;
                value[HOST_PORT] = addr.second;
                data_[HOST].push_back(value);
            }
        }

        std::vector<Address> hosts() const
        {
            std::vector<Address> addrs;
            for (const auto &item : data_[HOST])
            {
                Address addr;
                addr.first = item[HOST_IP].get<std::string>();
                addr.second = item[HOST_PORT].get<int>();
                addrs.emplace_back(addr);
            }
            return addrs;
        }
    };

    class MessageFactory
    {
    public:
        static Message::ptr create(MType mtype)
        {
            switch (mtype)
            {
            case MType::RQU_RPC:
                return std::make_shared<RpcRequest>();
            case MType::RSP_RPC:
                return std::make_shared<RpcResponse>();
            case MType::RQU_TOP:
                return std::make_shared<TopicRequest>();
            case MType::RSP_TOP:
                return std::make_shared<TopicResponse>();
            case MType::RQU_SRV:
                return std::make_shared<ServiceRequest>();
            case MType::RSP_SRV:
                return std::make_shared<ServiceResponse>();
            default:
                std::cerr << "未知的 MType: " << static_cast<int>(mtype) << std::endl;
                return nullptr;
            }
        }

        template <typename T, typename... Args>
        static std::shared_ptr<T> create(Args &&...args)
        {
            return std::make_shared<T>(std::forward<Args>(args)...);
        }
    };
}
