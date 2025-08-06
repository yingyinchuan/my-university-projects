#include "../../../common/data_redis.hpp"
#include "../../../common/logger.hpp"
#include <gflags/gflags.h>
#include <iostream>

DEFINE_bool(run_mode, false, "程序的运行模式，false-调试； true-发布；");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志输出等级");

DEFINE_string(ip, "127.0.0.1", "这是服务器的IP地址，格式：127.0.0.1");
DEFINE_int32(port, 6379, "这是服务器的端口, 格式: 8080");
DEFINE_int32(db, 0, "库的编号：默认0号");
DEFINE_bool(keep_alive, true, "是否进行长连接保活");

void session_test(const std::shared_ptr<sw::redis::Redis>& client) {
    bite_im::Session ss(client);
    ss.append("会话1", "用户1");
    ss.append("会话2", "用户2");
    ss.append("会话3", "用户3");
    ss.append("会话4", "用户4");
    ss.append("会话5", "用户5");

    ss.remove("会话2");
    ss.remove("会话3");

    auto user1 = ss.uid("会话1");
    if (user1) std::cout << *user1 << std::endl;
    auto user2 = ss.uid("会话2");
    if (user2) std::cout << *user2 << std::endl;
    auto user3 = ss.uid("会话3");
    if (user3) std::cout << *user3 << std::endl;
    auto user4 = ss.uid("会话4");
    if (user4) std::cout << *user4 << std::endl;
    auto user5 = ss.uid("会话5");
    if (user5) std::cout << *user5 << std::endl;
}

void status_test(const std::shared_ptr<sw::redis::Redis>& client) {
    bite_im::Status status(client);
    status.append("用户ID1");
    status.append("用户ID2");
    status.append("用户ID3");

    status.remove("用户ID2");

    if (status.exists("用户ID1")) std::cout << "用户1在线！" << std::endl;
    if (status.exists("用户ID2")) std::cout << "用户2在线！" << std::endl;
    if (status.exists("用户ID3")) std::cout << "用户3在线！" << std::endl;
}

void code_test(const std::shared_ptr<sw::redis::Redis>& client) {
    bite_im::Codes codes(client);
    codes.append("验证码ID1", "验证码1");
    codes.append("验证码ID2", "验证码2");
    codes.append("验证码ID3", "验证码3");

    codes.remove("验证码ID2");

    auto y1 = codes.code("验证码ID1");
    auto y2 = codes.code("验证码ID2");
    auto y3 = codes.code("验证码ID3");
    if (y1) std::cout << *y1 << std::endl;
    if (y2) std::cout << *y2 << std::endl;
    if (y3) std::cout << *y3 << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(5));
    auto y4 = codes.code("验证码ID1");
    auto y5 = codes.code("验证码ID2");
    auto y6 = codes.code("验证码ID3");
    if (!y4) std::cout << "验证码ID1不存在" << std::endl;
    if (!y5) std::cout << "验证码ID2不存在" << std::endl;
    if (!y6) std::cout << "验证码ID3不存在" << std::endl;
}

int main(int argc, char* argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    bite_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);

    auto client = bite_im::RedisClientFactory::create(FLAGS_ip, FLAGS_port, FLAGS_db, FLAGS_keep_alive);

    //session_test(client);
    //status_test(client);
    code_test(client);

    return 0;
}