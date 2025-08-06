#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

// 定义server类型
typedef websocketpp::server<websocketpp::config::asio> server_t;

void onOpen(websocketpp::connection_hdl hdl)
{
    std::cout << "长连接建立成功" << std::endl;
}

void onClose(websocketpp::connection_hdl hdl)
{
    std::cout << "长连接关闭成功" << std::endl;
}

void onMessage(server_t* server, websocketpp::connection_hdl hdl, server_t::message_ptr msg)
{
    // 获取有效载荷数据
    std::string body = msg->get_payload();
    std::cout << "收到消息" << body << std::endl;
    // 对客户端进行响应
    // 获取通信连接
    auto conn = server->get_con_from_hdl(hdl);
    // 发送数据
    conn->send(body + "-hello", websocketpp::frame::opcode::value::text);
}

int main()
{
    // 实例化服务器对象
    server_t server;
    // 初始化日志输出
    server.set_access_channels(websocketpp::log::alevel::none);
    // 初始化asio框架
    server.init_asio();
    // 设置消息处理
    server.set_open_handler(onOpen);
    server.set_close_handler(onClose);
    auto onMsg = std::bind(&onMessage, &server, std::placeholders::_1, std::placeholders::_2);
    server.set_message_handler(onMsg);
    // 启用地址重用
    server.set_reuse_addr(true);
    // 设置监听端口
    server.listen(9090);
    // 开始监听
    server.start_accept();
    // 启动服务
    server.run();

    return 0;
}