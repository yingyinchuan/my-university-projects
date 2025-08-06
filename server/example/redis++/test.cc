#include <sw/redis++/redis.h>
#include <gflags/gflags.h>
#include <iostream>
#include <thread>

DEFINE_string(ip, "127.0.0.1", "这是服务器的IP地址，格式：127.0.0.1");
DEFINE_int32(port, 6379, "这是服务器的端口, 格式: 8080");
DEFINE_int32(db, 0, "库的编号：默认0号");
DEFINE_bool(keep_alive, true, "是否进行长连接保活");

void print(sw::redis::Redis& client) {
    auto user1 = client.get("session1");
    if (user1) std::cout << *user1 << std::endl;
    auto user2 = client.get("session2");
    if (user2) std::cout << *user2 << std::endl;
    auto user3 = client.get("session3");
    if (user3) std::cout << *user3 << std::endl;
    auto user4 = client.get("session4");
    if (user4) std::cout << *user4 << std::endl;
    auto user5 = client.get("session5");
    if (user5) std::cout << *user5 << std::endl;
}

void crud_test(sw::redis::Redis& client)
{
    client.set("session1", "user1");
    client.set("session2", "user2");
    client.set("session3", "user3");
    client.set("session4", "user4");
    client.set("session5", "user5");

    client.del("session3");

    client.set("session5", "user555");

    print(client);
}

void expired_test(sw::redis::Redis& client)
{
    client.set("session1", "user111", std::chrono::milliseconds(1000));

    print(client);
    std::cout << "sleep for 2 seconds" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    print(client);
}

void list_test(sw::redis::Redis& client)
{
    client.rpush("chat1", "member1");
    client.rpush("chat1", "member2");
    client.rpush("chat1", "member3");
    client.rpush("chat1", "member4");
    client.rpush("chat1", "member5");

    std::vector<std::string> members;
    client.lrange("chat1", 0, -1, std::back_inserter(members));

    for (auto& mem : members) {
        std::cout << mem << std::endl;
    }
}

int main()
{
    // 实例化redis对象并构造连接选项连接服务器
    sw::redis::ConnectionOptions opts;
    opts.host = FLAGS_ip;
    opts.port = FLAGS_port;
    opts.db = FLAGS_db;
    opts.keep_alive = FLAGS_keep_alive;

    sw::redis::Redis client(opts);
    // 增删查字符串键值对
    crud_test(client);
    // 控制数据有效时间操作
    expired_test(client);
    // 列表操作，先进先出
    std::cout << "----------------------" << "\n";
    list_test(client);
    return 0;
}