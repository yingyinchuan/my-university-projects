#pragma once

#include "common.hpp"
#include "pageCache.hpp"
#include "freeList.hpp"
#include "spanList.hpp"

class centralCache : noncopyable
{
public:
    using span = spanList::span;
    static const size_t MaxBytes_ = 256 * 1024;
    static const size_t boundaries[NumBucket];

    static centralCache *Instance()
    {
        if (instance_ == nullptr)
            instance_ = new centralCache();
        return instance_;
    }

    span *GetOneSpan(spanList &list, size_t byte_size);

    size_t CatchRangeObj(void *&start, void *&end, size_t batchNum, size_t size);

    void recycleCache(void *start, size_t size);

    static size_t Index(size_t bytes);

    static size_t NumMoveUnits(size_t size);

    static pageCache *underlying() { return underlying_; }

private:
    static centralCache *instance_;

    static pageCache *underlying_;
    spanList spanTypeIndex_[lists];

    static size_t _Index(size_t bytes, size_t alignShift);
    static size_t offset(size_t num);

    static size_t NumMovePages(size_t size);

    static const size_t frontGroup[NumBucket];
    static const size_t alignShift[NumBucket];
};