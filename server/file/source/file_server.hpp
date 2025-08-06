#pragma once

#include <brpc/server.h>
#include <butil/logging.h>

#include "etcd.hpp"
#include "logger.hpp"
#include "utils.hpp"
#include "file.pb.h"

namespace bite_im {
    class FileServiceImpl : public FileService {
    public:
        FileServiceImpl(const std::string& path)
            :storage_path_(path) {
            umask(0);
            mkdir(storage_path_.c_str(), 0775);

            if (storage_path_.back() != '/')
                storage_path_.push_back('/');
        }
        ~FileServiceImpl() {}

        void GetSingleFile(google::protobuf::RpcController* controller,
            const GetSingleFileReq* request,
            GetSingleFileRsp* response,
            ::google::protobuf::Closure* done) {
            brpc::ClosureGuard rpc_guard(done);

            response->set_request_id(request->request_id());
            // 取出请求当中的文件id
            std::string fid = request->file_id();
            std::string filename = storage_path_ + fid;
            // 将文件id作为文件名，读取文件数据
            std::string body;
            bool ret = readFile(filename, body);
            if (ret == false) {
                response->set_success(false);
                response->set_errmsg("读取文件失败");
                LOG_ERROR("读取文件失败");
                return;
            }
            // 组织响应
            response->set_success(true);
            response->mutable_file_data()->set_file_id(fid);
            response->mutable_file_data()->set_file_content(body);
        }

        void GetMultiFile(google::protobuf::RpcController* controller,
            const GetMultiFileReq* request,
            GetMultiFileRsp* response,
            ::google::protobuf::Closure* done) {
            brpc::ClosureGuard rpc_guard(done);

            response->set_request_id(request->request_id());
            for (int i = 0; i < request->file_id_list_size(); i++)
            {
                std::string fid = request->file_id_list(i);
                std::string filename = storage_path_ + fid;
                std::string body;
                bool ret = readFile(filename, body);
                if (ret == false) {
                    response->set_success(false);
                    response->set_errmsg("读取文件失败");
                    LOG_ERROR("读取文件失败");
                    return;
                }
                FileDownloadData data;
                data.set_file_id(fid);
                data.set_file_content(body);
                response->mutable_file_data()->insert({ fid, data });
            }
            response->set_success(true);
        }

        void PutSingleFile(google::protobuf::RpcController* controller,
            const PutSingleFileReq* request,
            PutSingleFileRsp* response,
            ::google::protobuf::Closure* done) {
            brpc::ClosureGuard rpc_guard(done);

            response->set_request_id(request->request_id());
            std::string fid = uuid();
            std::string filename = storage_path_ + fid;
            std::string body = request->file_data().file_content();
            bool ret = writeFile(filename, body);
            if (ret == false) {
                response->set_success(false);
                response->set_errmsg("写入文件失败");
                LOG_ERROR("写入文件失败");
                return;
            }
            // 组织响应
            response->set_success(true);
            response->mutable_file_info()->set_file_id(fid);

            response->mutable_file_info()->set_file_size(request->file_data().file_size());
            response->mutable_file_info()->set_file_name(request->file_data().file_name());
        }

        void PutMultiFile(google::protobuf::RpcController* controller,
            const PutMultiFileReq* request,
            PutMultiFileRsp* response,
            ::google::protobuf::Closure* done) {
            brpc::ClosureGuard rpc_guard(done);

            response->set_request_id(request->request_id());
            for (int i = 0; i < request->file_data_size(); i++)
            {
                std::string fid = uuid();
                std::string filename = storage_path_ + fid;
                std::string body = request->file_data(i).file_content();

                bool ret = writeFile(filename, body);
                if (ret == false) {
                    response->set_success(false);
                    response->set_errmsg("写入文件失败");
                    LOG_ERROR("写入文件失败");
                    return;
                }
                // 组织响应
                FileMessageInfo* info = response->add_file_info();

                info->set_file_id(fid);
                info->set_file_size(request->file_data(i).file_size());
                info->set_file_name(request->file_data(i).file_name());
            }
            response->set_success(true);
        }

    private:
        std::string storage_path_;
    };

    class FileServer {
    public:
        using ptr = std::shared_ptr<FileServer>;
        FileServer(const Registry::ptr& reg_client,
            const std::shared_ptr<brpc::Server>& server)
            : reg_client_(reg_client), rpc_server_(server) {
        }
        ~FileServer() {}

        void start() {
            rpc_server_->RunUntilAskedToQuit();
        }


    private:
        Registry::ptr reg_client_;
        std::shared_ptr<brpc::Server> rpc_server_;
    };

    class FileServerBuilder {
    public:

        void make_rpc_server(
            uint16_t port, int32_t timeout, uint8_t num_threads,
            const std::string& path = "./data")
        {
            rpc_server_ = std::make_shared<brpc::Server>();

            FileServiceImpl* file_service = new FileServiceImpl(path);
            int ret = rpc_server_->AddService(file_service,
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

        FileServer::ptr build()
        {
            if (!reg_client_) {
                LOG_ERROR("REG未初始化");
                abort();
            }
            if (!rpc_server_) {
                LOG_ERROR("RPC未初始化");
                abort();
            }

            FileServer::ptr server =
                std::make_shared<FileServer>(reg_client_, rpc_server_);
            return server;
        }

    private:
        Registry::ptr reg_client_;
        std::shared_ptr<brpc::Server> rpc_server_;
    };
}
