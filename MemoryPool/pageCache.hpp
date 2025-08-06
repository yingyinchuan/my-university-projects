#pragma once

#include "common.hpp"
#include "spanList.hpp"
#include "objectPool.hpp"
#include "pageMap.hpp"


// 加1修正寻页开始下标
static const size_t PagesMax = 128 + 1;

class pageCache : noncopyable
{
public:
    using span = spanList::span;

    recursive_mutex pageMtx_;

    static pageCache *Instance()
    {
        if (instance_ == nullptr)
            instance_ = new pageCache();
        return instance_;
    }

    span *MapObjectToSpan(void *obj);

    void recycleCache(span *span);

    span *NewSpan(size_t kpage);

private:
    
    TCMalloc_PageMap2<10, 9> spanMap_;
    static serialPool<span> spanPool;

    static void *systemAlloc(size_t kpage);
    static void systemFree(void *ptr);

    spanList pageNumIndex_[PagesMax];

    static pageCache *instance_;
};