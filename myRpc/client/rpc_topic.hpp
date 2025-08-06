#pragma once

#include "../common.hpp"
#include "requestor.hpp"

namespace bitRpc
{
    namespace client
    {
        class TopicManager
        {
        public:
            using SubCallback = std::function<void(const std::string &key, const std::string &msg)>;
            using ptr = std::shared_ptr<TopicManager>;
            TopicManager(const Requestor::ptr &requestor) : _requestor(requestor) {}
            bool create(const Connection::ptr &conn, const std::string &key) // 修改: BaseConnection -> Connection
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_CREATE);
            }
            bool remove(const Connection::ptr &conn, const std::string &key) // 修改: BaseConnection -> Connection
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_REMOVE);
            }
            bool subscribe(const Connection::ptr &conn, const std::string &key, const SubCallback &cb) // 修改: BaseConnection -> Connection
            {
                addSubscribe(key, cb);
                bool ret = commonRequest(conn, key, TopicOptype::TOPIC_SUBSCRIBE);
                if (ret == false)
                {
                    delSubscribe(key);
                    return false;
                }
                return true;
            }
            bool cancel(const Connection::ptr &conn, const std::string &key) // 修改: BaseConnection -> Connection
            {
                delSubscribe(key);
                return commonRequest(conn, key, TopicOptype::TOPIC_CANCEL);
            }
            bool publish(const Connection::ptr &conn, const std::string &key, const std::string &msg) // 修改: BaseConnection -> Connection
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_PUBLISH, msg);
            }
            void onPublish(const Connection::ptr &conn, const TopicRequest::ptr &msg) // 修改: BaseConnection -> Connection
            {
                // 1. 从消息中取出操作类型进行判断，是否是消息请求
                auto type = msg->optype();
                if (type != TopicOptype::TOPIC_PUBLISH)
                {
                    std::cerr << "收到了错误类型的主题操作！" << std::endl;
                    return;
                }
                // 2. 取出消息主题名称，以及消息内容
                std::string topic_key = msg->topicKey();
                std::string topic_msg = msg->topicMsg();
                // 3. 通过主题名称，查找对应主题的回调处理函数，有在处理，无在报错
                auto callback = getSubscribe(topic_key);
                if (!callback)
                {
                    std::cerr << "收到了 " << topic_key << " 主题消息，但是该消息无主题处理回调！" << std::endl;
                    return;
                }
                return callback(topic_key, topic_msg);
            }

        private:
            void addSubscribe(const std::string &key, const SubCallback &cb)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _topic_callbacks.insert(std::make_pair(key, cb));
            }
            void delSubscribe(const std::string &key)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _topic_callbacks.erase(key);
            }
            const SubCallback getSubscribe(const std::string &key)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _topic_callbacks.find(key);
                if (it == _topic_callbacks.end())
                {
                    return SubCallback();
                }
                return it->second;
            }
            bool commonRequest(const Connection::ptr &conn, const std::string &key, // 修改: BaseConnection -> Connection
                               TopicOptype type, const std::string &msg = "")
            {
                // 1. 构造请求对象，并填充数据
                auto msg_req = MessageFactory::create<TopicRequest>();
                msg_req->setId(bitRpc::generate_uuid()); // 修改: 使用 bitRpc::generate_uuid() 替换 common::getUUID()
                msg_req->setMType(MType::RQU_TOP);
                msg_req->setOptype(type);
                msg_req->setTopicKey(key);
                if (type == TopicOptype::TOPIC_PUBLISH)
                {
                    msg_req->setTopicMsg(msg);
                }
                // 2. 向服务端发送请求，等待响应
                Message::ptr msg_rsp;
                bool ret = _requestor->send(conn, msg_req, msg_rsp);
                if (ret == false)
                {
                    std::cerr << "主题操作请求失败！" << std::endl;
                    return false;
                }
                // 3. 判断请求处理是否成功
                auto topic_rsp_msg = std::dynamic_pointer_cast<TopicResponse>(msg_rsp);
                if (!topic_rsp_msg)
                {
                    std::cerr << "主题操作响应，向下类型转换失败！" << std::endl;
                    return false;
                }
                if (topic_rsp_msg->rcode() != RCode::SUCCESS)
                {
                    std::cerr << "主题操作请求出错：" << errReason(topic_rsp_msg->rcode()) << std::endl;
                    return false;
                }
                return true;
            }

        private:
            std::mutex _mutex;
            std::unordered_map<std::string, SubCallback> _topic_callbacks;
            Requestor::ptr _requestor;
        };
    }
}