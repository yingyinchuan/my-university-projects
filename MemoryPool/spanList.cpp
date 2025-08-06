#include "spanList.hpp"

using span = spanList::span;

span::span()
    : pageid_(0), pagenum_(0), used_(0), isUse_(false), sizeType_(0)
{
    next_ = nullptr;
    prev_ = nullptr;
    list_ = nullptr;
}

spanList::spanList()
    : head_(new span)
{
    head_->next_ = head_;
    head_->prev_ = head_;
}

void spanList::PushFront(span *span)
{
    Insert(Begin(), span);
}

span *spanList::PopFront()
{
    return Catch(head_->next_);
}

span *spanList::Catch(span *pos)
{
    assert(pos && pos != head_);

    span *prev = pos->prev_;
    span *next = pos->next_;

    prev->next_ = next;
    next->prev_ = prev;

    pos->prev_ = pos;
    pos->next_ = pos;

    return pos;
}

void spanList::Insert(span *pos, span *newSpan)
{
    assert(pos && newSpan);

    span *prev = pos->prev_;
    prev->next_ = newSpan;
    newSpan->prev_ = prev;
    newSpan->next_ = pos;
    pos->prev_ = newSpan;
}