#pragma once

#include "../common.hpp"

#include "../netflux.hpp"
#include "../message.hpp"

namespace bitRpc
{
    namespace client
    {
        class Requestor
        {
        public:
            using ptr = std::shared_ptr<Requestor>;
            using RequestCallback = std::function<void(const Message::ptr &)>;
            using AsyncResponse = std::future<Message::ptr>;

            void onResponse(const Connection::ptr &conn, Message::ptr &msg) // 该Message是响应
            {
                std::string rid = msg->rid();
                RequestDescribe::ptr rdp = getDescribe(rid); // 响应rid唯一对应请求rid

                if (rdp.get() == nullptr)
                {
                    std::cerr << "不存在请求对应该响应：" << rid.c_str() << std::endl;
                    return;
                }

                if (rdp->rtype == RType::RQU_ASYNC)
                {
                    rdp->response.set_value(msg);
                }
                else if (rdp->rtype == RType::RQU_CALLBACK)
                {
                    if (rdp->callback)
                        rdp->callback(msg);
                }
                else
                {
                    std::cerr << "尚未知的请求响应类型：" << rid.c_str() << std::endl;
                    return;
                }

                delDescribe(rid);
            }

            bool send(const Connection::ptr &conn, const Message::ptr &rqu, AsyncResponse &async_rsp)
            {
                RequestDescribe::ptr rdp = newDescribe(rqu, RType::RQU_ASYNC);
                if (rdp.get() == nullptr)
                {
                    std::cerr << "构造请求描述对象失败" << std::endl;
                    return false;
                }

                conn->send(rqu);
                async_rsp = rdp->response.get_future();

                return true;
            }

            bool send(const Connection::ptr &conn, const Message::ptr &rqu, Message::ptr &rsp)
            {
                AsyncResponse rsp_future;
                bool ret = send(conn, rqu, rsp_future);
                if (ret == false)
                    return false;

                rsp = rsp_future.get();
                return true;
            }

            bool send(const Connection::ptr &conn, const Message::ptr &rqu, const RequestCallback &cb)
            {
                RequestDescribe::ptr rdp = newDescribe(rqu, RType::RQU_CALLBACK, cb);
                if (rdp.get() == nullptr)
                {
                    std::cerr << "构造请求描述对象失败" << std::endl;
                    return false;
                }

                conn->send(rqu);
                return true;
            }

        private:
            struct RequestDescribe
            {
                using ptr = std::shared_ptr<RequestDescribe>;
                Message::ptr request;
                RType rtype;
                std::promise<Message::ptr> response;
                RequestCallback callback;
            };

            RequestDescribe::ptr newDescribe(const Message::ptr &request, RType rtype,
                                             const RequestCallback &cb = RequestCallback())
            {
                std::unique_lock<std::mutex> lock(mtx_);
                RequestDescribe::ptr desc = std::make_shared<RequestDescribe>();
                desc->request = request;
                desc->rtype = rtype;

                if (rtype == RType::RQU_CALLBACK && cb)
                    desc->callback = cb;

                request_desc_.insert(std::make_pair(request->rid(), desc));
                return desc;
            }

            RequestDescribe::ptr getDescribe(const std::string &rid)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                auto it = request_desc_.find(rid);
                if (it == request_desc_.end())
                    return RequestDescribe::ptr();

                return it->second;
            }

            RequestDescribe::ptr delDescribe(const std::string &rid)
            {
                std::unique_lock<std::mutex> lock(mtx_);
                request_desc_.erase(rid);
            }

            std::mutex mtx_;
            std::unordered_map<std::string, RequestDescribe::ptr> request_desc_;
        };
    }
}