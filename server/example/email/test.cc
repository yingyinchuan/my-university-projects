#include "email.hpp"
#include <iostream>

int main()
{
    /* 1. 创建客户端
       参数1：网易 SSL 的 SMTP 地址
       参数2：你的完整邮箱地址
       参数3：网易后台生成的“授权码”，不是登录密码 */
    EmailClient client("smtps://smtp.163.com:465",
        "coder_chuan@163.com",
        "VMjcNhiJC7EGHnhW");

    /* 2. 发送一封验证码邮件 */
    std::string to = "1920463864@qq.com";      // 收件人
    std::string subject = "注册验证码";                // 邮件标题
    std::string body = "您的验证码是：654321\n"
        "请在 5 分钟内完成验证，超时请重新获取。";

    if (client.send(to, subject, body))
        std::cout << "邮件发送成功！\n";
    else
        std::cout << "邮件发送失败！\n";

    return 0;
}