#include "freeList.hpp"

void freeList::Push(void *obj)
{
    assert(obj);
    NextObj(obj) = list_;
    list_ = obj;
    listSize_++;
}

void freeList::PushRange(void *start, void *end, size_t pushNum)
{
    NextObj(end) = list_;
    list_ = start;
    listSize_ += pushNum;
}

void *freeList::Pop()
{
    if (list_ == nullptr)
        return nullptr;

    void *obj = list_;
    list_ = NextObj(list_);
    listSize_--;

    return obj;
}

void *freeList::PopRange()
{
    assert(maxSize_ < listSize_);
    void *head = list_;
    void *tail = list_;

    size_t popNum = maxSize_;
    while (popNum > 0)
    {
        tail = list_;
        list_ = NextObj(list_);
        popNum--;
    }
    NextObj(tail) = nullptr;
    listSize_ -= maxSize_;

    return head;
}