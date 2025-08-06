#include <brpc/channel.h>
#include <iostream>

#include "test.pb.h"

int main(int argc, char* argv[]) {
    // 构造channel信道连接服务器
    brpc::Channel channel;
    brpc::ChannelOptions options;
    options.connect_timeout_ms = -1;
    options.timeout_ms = -1;
    options.max_retry = 3;
    options.protocol = "baidu_std"; // 序列化协议
    int ret = channel.Init("127.0.0.1:8090", &options);
    if (ret == -1) {
        std::cout << "failed to init channel" << std::endl;
        return -1;
    }
    // 构造stub对象用于rpc调用
    example::EchoService_Stub stub(&channel);
    // 进行rpc调用
    example::EchoRequest req;
    req.set_message("hello bit");

    brpc::Controller cntl;
    example::EchoResponse rsp;
    stub.Echo(&cntl, &req, &rsp, nullptr);

    if (cntl.Failed()) {
        std::cout << "failed to init rpc" << std::endl;
        return -1;
    }

    std::cout << "response:" << rsp.message() << std::endl;
    return 0;
}