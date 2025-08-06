#pragma once

#include "common.hpp"

template <typename T>
class serialPool
{
public:
    serialPool(size_t initialSize = 100)
    {
        expandPool(initialSize);
    }

    T* New()
    {
        if (freeList.empty())
        {
            expandPool(poolSize * 2);
        }
        T* obj = freeList.back();
        freeList.pop_back();
        return obj;
    }

    void Delete(T* obj)
    {
        freeList.push_back(obj);
    }

    ~serialPool()
    {
        for (T* obj : freeList)
        {
            delete obj;
        }
    }

private:
    void expandPool(size_t newSize)
    {
        for (size_t i = 0; i < newSize; ++i)
        {
            freeList.push_back(new T());
        }
        poolSize = newSize;
    }

    vector<T*> freeList;
    size_t poolSize;
};


template <typename T>
class parallelPool
{
public:
    parallelPool(size_t initialSize = 100)
    {
        expandPool(initialSize);
    }

    T* New()
    {
        Node* oldHead = freeList.load(memory_order_acquire);

        while (oldHead)
        {
            if (freeList.compare_exchange_weak(oldHead, oldHead->next, memory_order_acquire, memory_order_relaxed))
            {
                T* obj = oldHead->data;
                delete oldHead;
                return obj;
            }
        }

        expandPool(poolSize * 2);
        return New();
    }

    void Delete(T* obj)
    {
        Node* newNode = new Node{ obj, nullptr };
        newNode->next = freeList.load(memory_order_relaxed);

        while (!freeList.compare_exchange_weak(newNode->next, newNode, memory_order_release, memory_order_relaxed))
        {
            // 循环尝试直到成功
        }
    }

    ~parallelPool()
    {
        Node* current = freeList.load();
        while (current)
        {
            Node* next = current->next;
            delete current->data;
            delete current;
            current = next;
        }
    }

private:
    // 链表节点，用于无锁栈
    struct Node
    {
        T* data;
        Node* next;
    };

    void expandPool(size_t newSize)
    {
        for (size_t i = 0; i < newSize; ++i)
        {
            Node* newNode = new Node{ new T(), freeList.load(memory_order_relaxed) };

            while (!freeList.compare_exchange_weak(newNode->next, newNode, memory_order_release, memory_order_relaxed))
            {
                // 循环尝试直到成功
            }
        }
        poolSize += newSize;
    }

    atomic<Node*> freeList{ nullptr };
    size_t poolSize = 0;
};