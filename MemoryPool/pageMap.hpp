#include <cstdlib>
#include <cstring>

template <int BITS>
class TCMalloc_PageMap1
{
private:
    static const int length = 1 << BITS; // 数组长度
    void** array_;                       // 指针数组

public:
    typedef uintptr_t number;

    // 构造函数：直接使用 malloc 分配内存，并初始化为 0
    TCMalloc_PageMap1()
    {
        array_ = reinterpret_cast<void**>(malloc(sizeof(void*) * length));
        if (array_ == nullptr)
        {
            throw std::bad_alloc(); // 处理内存分配失败的情况
        }
        memset(array_, 0, sizeof(void*) * length); // 将分配的内存初始化为 0
    }

    // 析构函数：释放分配的内存
    ~TCMalloc_PageMap1()
    {
        free(array_); // 释放 array_ 指向的内存
    }

    // 获取给定 key 的值，如果未设置或超出范围，返回 null
    void* get(number k) const
    {
        if ((k >> BITS) > 0)
        {
            return nullptr; // k 超出范围
        }
        return array_[k];
    }

    // 设置给定 key 的值，确保 key 在合法范围内
    void set(number k, void* v)
    {
        if (k >= length)
        {
            throw std::out_of_range("index out of bounds"); // 检查 k 是否超出范围
        }
        array_[k] = v;
    }
};

template <int BITS1, int BITS2>
class TCMalloc_PageMap2
{
private:
    static const int LENGTH1 = 1 << BITS1; // 第一层的长度
    static const int LENGTH2 = 1 << BITS2; // 第二层的长度
    void** array_;                         // 第一层指针数组

public:
    typedef uintptr_t Number;

    TCMalloc_PageMap2()
    {
        // 分配第一层指针数组
        array_ = reinterpret_cast<void**>(malloc(sizeof(void*) * LENGTH1));
        memset(array_, 0, sizeof(void*) * LENGTH1); // 初始化为 nullptr
    }

    ~TCMalloc_PageMap2()
    {
        // 释放内存
        for (int i = 0; i < LENGTH1; ++i)
        {
            if (array_[i] != nullptr)
            {
                free(array_[i]); // 释放第二层数组
            }
        }
        free(array_); // 释放第一层数组
    }

    // 返回键 k 的当前值，如果未设置或超出范围则返回 NULL
    void* get(Number k) const
    {
        size_t index1 = k >> BITS2;             // 第一层索引
        size_t index2 = k & ((1 << BITS2) - 1); // 第二层索引

        // 检查第一层的指针数组是否已分配
        if (index1 >= LENGTH1 || array_[index1] == nullptr)
        {
            return nullptr;
        }

        // 获取第二层数组并返回值
        void** second_level = reinterpret_cast<void**>(array_[index1]);
        return second_level[index2];
    }

    // 设置键 k 的值 v
    void set(Number k, void* v)
    {
        size_t index1 = k >> BITS2;             // 第一层索引
        size_t index2 = k & ((1 << BITS2) - 1); // 第二层索引

        // 如果第一层的指针数组还没有分配，则分配它
        if (array_[index1] == nullptr)
        {
            array_[index1] = malloc(sizeof(void*) * LENGTH2);
            memset(array_[index1], 0, sizeof(void*) * LENGTH2); // 初始化为空
        }

        // 设置第二层的值
        void** second_level = reinterpret_cast<void**>(array_[index1]);
        second_level[index2] = v;
    }
};
