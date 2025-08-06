#include "../Socket.hpp"

int main()
{
    Socket cli_sock;
    cli_sock.CreateClient(8500, "127.0.0.1");

    int i = 0;
    while (true)
    {
        string str("hello bitejiuyeke");
        cli_sock.Send(str.c_str(), str.size());

        char buf[1024] = { 0 };
        int ret = cli_sock.Recv(buf, 1023);
        if (ret > 0)
        {
            buf[ret] = '\0'; // 确保 buf 以 null 结尾
            cout << buf << " num: " << i++ << endl;
        }
        else
        {
            cout << "Recv error or connection closed." << endl;
            break;
        }
        sleep(i);
    }
    cli_sock.Close();
    return 0;
}