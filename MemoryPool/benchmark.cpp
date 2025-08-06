#include "threadCache.hpp"

#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <memory>
#include <chrono>

using namespace std;
using namespace std::chrono;

// 单轮次申请释放次数 线程数 轮次
void BenchmarkMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
    vector<thread> vthread(nworks);
    atomic<size_t> malloc_costtime = 0;
    atomic<size_t> free_costtime = 0;

    for (size_t k = 0; k < nworks; ++k)
    {
        vthread[k] = thread([&, k]() {
            vector<void*> v;
            v.reserve(ntimes);

            for (size_t j = 0; j < rounds; ++j)
            {
                auto begin1 = high_resolution_clock::now();
                for (size_t i = 0; i < ntimes; i++)
                {
                    v.push_back(malloc(16));
                    //v.push_back(malloc((16 + i) % 8192 + 1));
                }
                auto end1 = high_resolution_clock::now();
                malloc_costtime += duration_cast<milliseconds>(end1 - begin1).count();

                auto begin2 = high_resolution_clock::now();
                for (size_t i = 0; i < ntimes; i++)
                {
                    free(v[i]);
                }
                auto end2 = high_resolution_clock::now();
                free_costtime += duration_cast<milliseconds>(end2 - begin2).count();

                v.clear();
            }
            });
    }

    for (auto& t : vthread)
    {
        t.join();
    }

    printf("%zu个线程并发执行%zu轮次，每轮次malloc %zu次: 花费：%zu ms\n",
        nworks, rounds, ntimes, malloc_costtime.load());

    printf("%zu个线程并发执行%zu轮次，每轮次free %zu次: 花费：%zu ms\n",
        nworks, rounds, ntimes, free_costtime.load());

    printf("%zu个线程并发malloc&free %zu次，总计花费：%zu ms\n",
        nworks, nworks * rounds * ntimes, malloc_costtime.load() + free_costtime.load());
}

void BenchmarkConcurrentMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
    vector<thread> vthread(nworks);
    atomic<size_t> malloc_costtime = 0;
    atomic<size_t> free_costtime = 0;

    for (size_t k = 0; k < nworks; ++k)
    {
        vthread[k] = thread([&]() {
            vector<void*> v;
            v.reserve(ntimes);

            for (size_t j = 0; j < rounds; ++j)
            {
                auto begin1 = high_resolution_clock::now();
                for (size_t i = 0; i < ntimes; i++)
                {
                    //v.push_back(threadCache::threadAlloc(16));
                    v.push_back(threadCache::threadAlloc((16 + i) % 8192 + 1));
                }
                auto end1 = high_resolution_clock::now();
                malloc_costtime += duration_cast<milliseconds>(end1 - begin1).count();

                auto begin2 = high_resolution_clock::now();
                for (size_t i = 0; i < ntimes; i++)
                {
                    threadCache::threadFree(v[i]);
                }
                auto end2 = high_resolution_clock::now();
                free_costtime += duration_cast<milliseconds>(end2 - begin2).count();

                v.clear();
            }
            });
    }

    for (auto& t : vthread)
    {
        t.join();
    }

    printf("%zu个线程并发执行%zu轮次，每轮次concurrent alloc %zu次: 花费：%zu ms\n",
        nworks, rounds, ntimes, malloc_costtime.load());

    printf("%zu个线程并发执行%zu轮次，每轮次concurrent dealloc %zu次: 花费：%zu ms\n",
        nworks, rounds, ntimes, free_costtime.load());

    printf("%zu个线程并发concurrent alloc&dealloc %zu次，总计花费：%zu ms\n",
        nworks, nworks * rounds * ntimes, malloc_costtime.load() + free_costtime.load());
}

int main()
{
    size_t n = 10000;
    cout << "==========================================================" << endl;
    BenchmarkConcurrentMalloc(n, 4, 10);
    cout << endl;

    //BenchmarkMalloc(n, 500, 10);
    cout << "==========================================================" << endl;

    return 0;
}
