#pragma once

#include "common.hpp"

class spanList
{
public:
    spanList();
    mutex mtx_;

    class span
    {
    public:
        span();
        page_t pageid_;
        size_t pagenum_;

        span *next_;
        span *prev_;
        void *list_;

        size_t used_;
        bool isUse_;
        size_t sizeType_;
    };

    span *Begin() { return head_->next_; }
    span *End() { return head_; }

    bool Empty() { return head_->next_ == head_; }

    void PushFront(span *span);
    span *PopFront();

    span *Catch(span *pos);

    span* head_;

private:


    void Insert(span *pos, span *newSpan);
};