#include "../common/httplib.h"


int main()
{
    // 实例化服务器对象
    httplib::Server server;

    // 注册回调函数
    server.Get("/hi", [](const httplib::Request& req, httplib::Response& rsp) {
        std::cout << req.method << std::endl;
        std::cout << req.path << std::endl;
        for (auto it : req.headers)
        {
            std::cout << it.first << ':' << it.second << std::endl;
        }

        std::string body = "<html><body><h1>Hello Bit</h1></body></html>";
        rsp.set_content(body, "text/html");
        });

    server.listen("0.0.0.0", 9090);
    return 0;
}