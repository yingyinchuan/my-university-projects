#include "centralCache.hpp"

pageCache *centralCache::underlying_ = pageCache::Instance();

centralCache *centralCache::instance_ = nullptr;
const size_t centralCache::boundaries[] = {128, 1024, 8 * 1024, 64 * 1024, 256 * 1024};
const size_t centralCache::frontGroup[] = {0, 16, 56, 56, 56};
const size_t centralCache::alignShift[] = {3, 4, 7, 10, 13};

using span = spanList::span;

span *centralCache::GetOneSpan(spanList &bucket, size_t size)
{
    assert(bucket.head_);
    span *it = bucket.Begin();
    while (it != bucket.End())
    {
        if (it->list_ != nullptr)
            return it;
        else
            it = it->next_;
    }

    underlying_->pageMtx_.lock();
    size_t npage = NumMovePages(size);
    span *newSpan = underlying_->NewSpan(npage);
    newSpan->sizeType_ = size;
    underlying_->pageMtx_.unlock();

    // 切分整块newSpan
    char *start = (char *)(newSpan->pageid_ << PageShift);
    // 整块内存的页数转换为字节数
    size_t bytes = newSpan->pagenum_ << PageShift;
    char *end = start + bytes;

    newSpan->list_ = start;
    char *tail = (char *)newSpan->list_;

    while (tail + size < end)
    {
        NextObj(tail) = tail + size;
        tail += size;
    }
    NextObj(tail) = nullptr;

    bucket.PushFront(newSpan);

    return newSpan;
}

size_t centralCache::CatchRangeObj(void *&start, void *&end, size_t catchNum, size_t size)
{
    size_t index = Index(size);
    spanTypeIndex_[index].mtx_.lock();

    span *newSpan = GetOneSpan(spanTypeIndex_[index], size);
    assert(newSpan && newSpan->list_);

    start = newSpan->list_;
    end = newSpan->list_;
    size_t actualNum = 1;

    while (catchNum > actualNum)
    {
        auto next = NextObj(end);
        if (!next)
            break;

        end = next;
        actualNum++;
    }

    newSpan->list_ = NextObj(end);
    NextObj(end) = nullptr;
    newSpan->used_ += actualNum;

    spanTypeIndex_[index].mtx_.unlock();

    return actualNum;
}

void centralCache::recycleCache(void *start, size_t size)
{

    size_t index = Index(size);
    spanTypeIndex_[index].mtx_.lock();

    while (start)
    {
        // thread准备头删
        void *next = NextObj(start);
        // 获取该内存对应span
        span* usedSpan = underlying_->MapObjectToSpan(start);

        // span头插，thread头删
        NextObj(start) = usedSpan->list_;
        usedSpan->list_ = start;
        usedSpan->used_--;

        if (usedSpan->used_ == 0)
        {
            spanTypeIndex_[index].Catch(usedSpan);
            usedSpan->list_ = nullptr;
            usedSpan->next_ = nullptr;
            usedSpan->prev_ = nullptr;

            spanTypeIndex_[index].mtx_.unlock();

            underlying_->pageMtx_.lock();
            underlying_->recycleCache(usedSpan);
            underlying_->pageMtx_.unlock();

            spanTypeIndex_[index].mtx_.lock();
        }

        start = next;
    }

    spanTypeIndex_[index].mtx_.unlock();
}

size_t centralCache::Index(size_t bytes)
{
    assert(bytes <= MaxBytes_);

    for (size_t i = 0; i < NumBucket; i++)
    {
        size_t front = 0;
        if (i > 0)
            front = boundaries[i - 1];

        if (bytes <= boundaries[i])
            return _Index(bytes - front, alignShift[i]) + offset(i);
    }
    assert(false);

    return -1;
}

size_t centralCache::_Index(size_t bytes, size_t alignShift)
{
    return ((bytes + (1 << alignShift) - 1) >> alignShift) - 1;
}

size_t centralCache::offset(size_t num)
{
    size_t sum = 0;
    for (size_t i = 0; i <= num; i++)
        sum += frontGroup[i];
    return sum;
}

size_t centralCache::NumMoveUnits(size_t alignedSize)
{
    assert(alignedSize > 0);

    size_t num = MaxBytes_ / alignedSize;
    if (num < 2)
        num = 2;
    if (num > 512)
        num = 512;

    return num;
}

size_t centralCache::NumMovePages(size_t alignedSize)
{
    size_t num = NumMoveUnits(alignedSize);

    size_t npage = num * alignedSize;
    npage >>= PageShift;

    return npage == 0 ? 1 : npage;
}