#pragma once

#include "common.hpp"

class freeList
{
public:
    freeList() : list_(nullptr), maxSize_(1), listSize_(0) {}

    void Push(void *obj);

    void PushRange(void *start, void *end, size_t pushNum);

    void *Pop();

    void *PopRange();

    bool Empty() { return list_ == nullptr; }

    atomic<size_t>&MaxSize() { return maxSize_; }

    atomic<size_t>&ListSize() { return listSize_; }

private:
    void *list_;
    atomic<size_t> maxSize_;
    atomic<size_t> listSize_;
};

static const int lists = 208;

static void *&NextObj(void *obj) { return *(void **)obj; }
