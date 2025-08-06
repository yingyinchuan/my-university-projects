#include "threadCache.hpp"

centralCache *threadCache::underlying_ = centralCache::Instance();

const size_t threadCache::alignments[] = {8, 16, 128, 1024, 8 * 1024};

thread_local threadCache *threadCache::pTLS = nullptr;
parallelPool<threadCache> threadCache::tlsPool;

void *threadCache::CatchCache(size_t index, size_t alignedSize)
{

    size_t batchNum = min((size_t)freeTypeIndex_[index].MaxSize(), underlying_->NumMoveUnits(alignedSize));
    if (freeTypeIndex_[index].MaxSize() == batchNum)
        freeTypeIndex_[index].MaxSize() += 1;

    void *start = nullptr, *end = nullptr;
    size_t actualNum = underlying_->CatchRangeObj(start, end, batchNum, alignedSize);
    assert(actualNum > 0);

    if (actualNum == 1)
    {
        assert(start == end);
        return start;
    }
    else
    {
        freeTypeIndex_[index].PushRange(NextObj(start), end, actualNum - 1);
        return start;
    }
}

void *threadCache::threadAlloc(size_t size)
{
    auto allocate = [size]() -> void *
    {
        size_t alignSize = RoundUp(size);
        size_t kpage = alignSize >> PageShift;

        underlying_->underlying()->pageMtx_.lock();
        spanList::span *newSpan = underlying_->underlying()->NewSpan(kpage);
        newSpan->sizeType_ = alignSize;
        underlying_->underlying()->pageMtx_.unlock();

        return (void *)(newSpan->pageid_ << PageShift);
    };

    if (size > underlying_->MaxBytes_)
        return allocate();

    if (pTLS == nullptr)
        pTLS = tlsPool.New();

    return pTLS->Allocate(size);
}

void threadCache::threadFree(void *ptr)
{
    spanList::span *usedSpan = underlying_->underlying()->MapObjectToSpan(ptr);
    size_t usage = usedSpan->sizeType_;

    if (usage <= underlying_->MaxBytes_)
    {
        assert(pTLS);
        pTLS->Deallocate(ptr, usage);
        return;
    }
    else
    {
        underlying_->underlying()->pageMtx_.lock();
        underlying_->underlying()->recycleCache(usedSpan);
        underlying_->underlying()->pageMtx_.unlock();
    }
}

void *threadCache::Allocate(size_t size)
{
    assert(size <= underlying_->MaxBytes_);
    size_t usage = RoundUp(size);
    size_t index = underlying_->Index(size);

    if (!freeTypeIndex_[index].Empty())
        return freeTypeIndex_[index].Pop();
    else
        return CatchCache(index, usage);
}

void threadCache::Deallocate(void *ptr, size_t size)
{
    assert(ptr && size <= underlying_->MaxBytes_);

    size_t index = underlying_->Index(size);
    freeTypeIndex_[index].Push(ptr);

    if (freeTypeIndex_[index].ListSize() > freeTypeIndex_[index].MaxSize())
        overlong(freeTypeIndex_[index], size);
}

void threadCache::overlong(freeList &list, size_t size)
{
    void *start = list.PopRange();

    underlying_->recycleCache(start, size);
}

size_t threadCache::RoundUp(size_t bytes)
{
    return _RoundUp(bytes, aligning(bytes));
}

size_t threadCache::_RoundUp(size_t bytes, size_t align)
{
    return (((bytes) + align - 1) & ~(align - 1));
}

size_t threadCache::aligning(size_t bytes)
{
    for (size_t i = 0; i < NumBucket; i++)
    {
        if (bytes <= underlying_->boundaries[i])
            return alignments[i];
    }
    return 1 << PageShift;
}