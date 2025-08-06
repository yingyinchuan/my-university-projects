#include "Common.hpp"

#include "TimerWheel.hpp"
#include "Buffer.hpp"
#include "AnyType.hpp"
#include "Socket.hpp"
#include "EventLoop.hpp"
#include "Connection.hpp"
#include "Accepter.hpp"
#include "LoopThread.hpp"
#include "ThreadPool.hpp"

int main()
{
    return 0;
}

// int main()
// {
//     Buffer binary;
//     for (int i = 1; i <= 300; i++)
//     {
//         double tmp = 0.796 * i;
//         binary.WriteAsBinary(&tmp, sizeof(tmp));
//     }

//     while (binary.ReadAbleSize() > 0)
//     {
//         double tmp;
//         binary.ReadAsBinary(&tmp, sizeof(tmp));
//         cout << tmp << endl;
//     }

//     binary.WriteAsString("ended");
//     string tmp = binary.ReadAsString(binary.ReadAbleSize());

//     cout << tmp << endl;

//     return 0;
// }

// class Test
// {
// public:
//     Test()
//     {
//         cout << "create" << endl;
//     }

//     Test(const Test& val)
//     {
//         cout << "copyed" << endl;
//     }

//     ~Test()
//     {
//         cout << "delete" << endl;
//     }
// };

// int main()
// {
//     Any a;
//     {
//         Test t;
//         a = t;
//     }

//     a = int(10);
//     int* pa = a.get<int>();
//     cout << *pa << endl;

//     a = string("bitejiuyeke");
//     string* ps = a.get<string>();
//     cout << *ps << endl;

//     while (1)
//         this_thread::sleep_for(chrono::milliseconds(1000));

//     return 0;
// }