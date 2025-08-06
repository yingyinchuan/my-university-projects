#include <brpc/server.h>
#include <butil/logging.h>
#include <iostream>

#include "test.pb.h"
// 1，继承echoservice创建一个子类，并实现rpc调用业务
class EchoServiceImpl : public example::EchoService {
public:
    EchoServiceImpl() {}
    ~EchoServiceImpl() {}
    void Echo(google::protobuf::RpcController* controller,
        const ::example::EchoRequest* request,
        ::example::EchoResponse* response,
        ::google::protobuf::Closure* done) {
        brpc::ClosureGuard rpc_guard(done);
        std::cout << "收到消息" << request->message() << std::endl;

        std::string str = request->message() + "响应";
        response->set_message(str);
    }
};

int main(int argc, char* argv[])
{
    // 关闭brpc默认日志
    logging::LoggingSettings settings;
    settings.logging_dest = logging::LoggingDestination::LOG_TO_NONE;
    logging::InitLogging(settings);
    // 2，构造服务器对象
    brpc::Server server;
    // 3，向服务器当中新增echoservice服务
    EchoServiceImpl echo_service;
    int ret = server.AddService(&echo_service, brpc::ServiceOwnership::SERVER_DOESNT_OWN_SERVICE);
    if (ret == -1) {
        std::cout << "failed to add service" << std::endl;
        return -1;
    }

    // 4，启动服务器
    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;
    options.num_threads = 1;
    ret = server.Start("0.0.0.0:8090", &options);
    if (ret == -1) {
        std::cout << "failed to start" << std::endl;
        return -1;
    }

    server.RunUntilAskedToQuit(); // 休眠等待运行结束
    return 0;
}
