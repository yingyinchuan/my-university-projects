#include <ev.h>
#include <amqpcpp.h>
#include <amqpcpp/libev.h>
#include <openssl/ssl.h>
#include <openssl/opensslv.h>

#include <string>

void msgCb(AMQP::TcpChannel& channel, const AMQP::Message& msg, uint64_t deliveryTag, bool redelivered)
{
    std::string str;
    str.assign(msg.body(), msg.size());
    std::cout << msg.body() << "\n";
    std::cout << str << "\n";
    channel.ack(deliveryTag);
}

int main()
{
    // 实例化底层网络通信框架句柄
    auto* loop = EV_DEFAULT;
    // 实例化libEVHandler句柄
    AMQP::LibEvHandler handler(loop);
    // 实例化连接对象
    AMQP::Address address("amqp://root:123456@127.0.0.1:5672/");
    AMQP::TcpConnection connection(&handler, address);
    // 实例化信道对象
    AMQP::TcpChannel channel(&connection);
    // 信道声明交换机
    auto& exchange_deferred = channel.declareExchange("test-exchange", AMQP::ExchangeType::direct);
    exchange_deferred.onError([](const char* message) {
        std::cout << "声明交换机失败" << message << std::endl;
        exit(0);
        });
    exchange_deferred.onSuccess([]() {
        std::cout << "创建交换机成功" << std::endl;
        });
    // 声明队列
    auto& queue_deferred = channel.declareQueue("test-queue");
    queue_deferred.onError([](const char* message) {
        std::cout << "声明队列失败" << message << std::endl;
        exit(0);
        });
    queue_deferred.onSuccess([]() {
        std::cout << "创建声明队列成功" << std::endl;
        });
    // 针对交换机和队列进行绑定
    auto& binding_deferred = channel.bindQueue("test-exchange", "test-queue", "test-queue-key");
    binding_deferred.onError([](const char* message) {
        std::cout << "绑定失败" << message << std::endl;
        exit(0);
        });
    binding_deferred.onSuccess([]() {
        std::cout << "绑定成功" << std::endl;
        });
    // 向队列订阅消息
    auto& consumer_deferred = channel.consume("test-queue", "consume-tag");

    consumer_deferred.onReceived([&channel](const AMQP::Message& msg,
        uint64_t deliveryTag,
        bool redelivered) {
            msgCb(channel, msg, deliveryTag, redelivered);
        })
        .onError([](const char* message) {
        std::cout << "订阅失败: " << message << std::endl;
        exit(0);
            });
    // 启动底层网络通信框架，开启IO
    ev_run(loop, 0);

    return 0;
}