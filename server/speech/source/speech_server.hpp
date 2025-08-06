#pragma once

#include <brpc/server.h>
#include <butil/logging.h>

#include "asr.hpp"
#include "etcd.hpp"
#include "logger.hpp"
#include "speech.pb.h"

namespace bite_im {
    class SpeechServiceImpl : public SpeechService {
    public:
        SpeechServiceImpl(const ASRClient::ptr& client) :
            asr_client_(client) {
        }
        ~SpeechServiceImpl() {}
        void SpeechRecognition(google::protobuf::RpcController* controller,
            const SpeechRecognitionReq* request,
            SpeechRecognitionRsp* response,
            ::google::protobuf::Closure* done) {
            brpc::ClosureGuard rpc_guard(done);
            // 取出语音数据
            std::string data = request->speech_content(), err;
            // 调用语音sdk模块得到响应
            std::string text = asr_client_->recognize(data, err);
            if (text.empty()) {
                LOG_ERROR("{} 语音识别失败", request->request_id());
                response->set_request_id(request->request_id());
                response->set_success(false);
                response->set_errmsg("语音识别失败:" + err);
                return;
            }
            // 组织响应
            response->set_request_id(request->request_id());
            response->set_success(true);
            response->set_recognition_result(text);
        }

    private:
        ASRClient::ptr asr_client_;
    };

    class SpeechServer {
    public:
        using ptr = std::shared_ptr<SpeechServer>;
        SpeechServer(const ASRClient::ptr& asr_client,
            const Registry::ptr& reg_client,
            const std::shared_ptr<brpc::Server>& server)
            : asr_client_(asr_client), reg_client_(reg_client), rpc_server_(server) {
        }
        ~SpeechServer() {}
        void start() {
            rpc_server_->RunUntilAskedToQuit();
        }

    private:
        ASRClient::ptr asr_client_;
        Registry::ptr reg_client_;
        std::shared_ptr<brpc::Server> rpc_server_;
    };

    class SpeechServerBuilder {
    public:
        void make_asr_object(const std::string& app_id,
            const std::string& api_key,
            const std::string& secret_key)
        {
            asr_client_ = std::make_shared<ASRClient>(app_id, api_key, secret_key);
        }

        void make_rpc_server(uint16_t port, int32_t timeout, uint8_t num_threads)
        {
            if (!asr_client_) {
                LOG_ERROR("ASR未初始化");
                abort();
            }

            rpc_server_ = std::make_shared<brpc::Server>();

            SpeechServiceImpl* speech_service = new SpeechServiceImpl(asr_client_);
            int ret = rpc_server_->AddService(speech_service,
                brpc::ServiceOwnership::SERVER_OWNS_SERVICE);
            if (ret == -1) {
                LOG_ERROR("添加Rpc服务失败");
                abort();
            }

            brpc::ServerOptions options;
            options.idle_timeout_sec = timeout;
            options.num_threads = num_threads;
            ret = rpc_server_->Start(port, &options);
            if (ret == -1) {
                LOG_ERROR("启动服务器失败");
                abort();
            }
        }

        void make_reg_object(const std::string& reg_endpoint,
            const std::string& service_name,
            const std::string& access_endpoint)
        {
            reg_client_ = std::make_shared<Registry>(reg_endpoint);
            reg_client_->registry(service_name, access_endpoint);
        }

        SpeechServer::ptr build()
        {
            if (!asr_client_) {
                LOG_ERROR("ASR未初始化");
                abort();
            }
            if (!reg_client_) {
                LOG_ERROR("REG未初始化");
                abort();
            }
            if (!rpc_server_) {
                LOG_ERROR("RPC未初始化");
                abort();
            }

            SpeechServer::ptr server =
                std::make_shared<SpeechServer>(asr_client_, reg_client_, rpc_server_);
            return server;
        }

    private:
        ASRClient::ptr asr_client_;
        Registry::ptr reg_client_;
        std::shared_ptr<brpc::Server> rpc_server_;
    };
}
