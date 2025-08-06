#include "pageCache.hpp"

using span = spanList::span;

pageCache *pageCache::instance_ = nullptr;
serialPool<span> pageCache::spanPool;

span *pageCache::NewSpan(size_t kpage)
{
    assert(kpage > 0);

    if (kpage > PagesMax - 1)
    {
        void *ptr = systemAlloc(kpage);
        span *newSpan = spanPool.New();

        newSpan->pageid_ = (page_t)ptr >> PageShift;
        newSpan->pagenum_ = kpage;
        //spanMap_[newSpan->pageid_] = newSpan;
        spanMap_.set(newSpan->pageid_, newSpan);

        newSpan->isUse_ = true;
        return newSpan;
    }

    if (!pageNumIndex_[kpage].Empty())
    {
        span *kSpan = pageNumIndex_[kpage].PopFront();

        for (page_t i = 0; i < kSpan->pagenum_; i++)
            spanMap_.set(kSpan->pageid_ + i, kSpan);
            //spanMap_[kSpan->pageid_ + i] = kSpan;

        kSpan->isUse_ = true;
        return kSpan;
    }

    // 向之后的桶里查找span
    for (size_t n = kpage + 1; n < PagesMax; n++)
    {
        if (!pageNumIndex_[n].Empty())
        {
            // 取出有n页内存的span
            span *nSpan = pageNumIndex_[n].PopFront();
            span *kSpan = spanPool.New();

            kSpan->pageid_ = nSpan->pageid_;
            kSpan->pagenum_ = kpage;

            // 切走有k页内存的span
            nSpan->pageid_ += kpage;
            nSpan->pagenum_ -= kpage;

            // 存放有n-k页内存的span
            pageNumIndex_[nSpan->pagenum_].PushFront(nSpan);

            // 存放被割span的首和尾
            //spanMap_[nSpan->pageid_] = nSpan;
            spanMap_.set(nSpan->pageid_, nSpan);
            //spanMap_[nSpan->pageid_ + nSpan->pagenum_ - 1] = nSpan;
            spanMap_.set(nSpan->pageid_ + nSpan->pagenum_ - 1, nSpan);

            for (page_t i = 0; i < kSpan->pagenum_; i++)
                spanMap_.set(kSpan->pageid_ + i, kSpan);
                //spanMap_[kSpan->pageid_ + i] = kSpan;

            kSpan->isUse_ = true;
            return kSpan;
        }
    }

    // pageCache缺页，向堆内存申请
    span *bigSpan = spanPool.New();
    void *ptr = systemAlloc(PagesMax - 1);
    bigSpan->pageid_ = (page_t)ptr >> PageShift;
    bigSpan->pagenum_ = PagesMax - 1;

    pageNumIndex_[bigSpan->pagenum_].PushFront(bigSpan);

    return NewSpan(kpage);
}

void pageCache::recycleCache(span *usedSpan)
{
    if (usedSpan->pagenum_ > PagesMax - 1)
    {
        void *ptr = (void *)(usedSpan->pageid_ << PageShift);

        systemFree(ptr);

        spanPool.Delete(usedSpan);

        return;
    }

    while (true)
    {
        page_t prevId = usedSpan->pageid_ - 1;
        span* prevSpan = (span*)spanMap_.get(prevId);
        if (prevSpan == nullptr)
            break;

        if (prevSpan->isUse_ == true)
            break;

        if (prevSpan->pagenum_ + usedSpan->pagenum_ > PagesMax - 1)
            break;

        usedSpan->pageid_ = prevSpan->pageid_;
        usedSpan->pagenum_ += prevSpan->pagenum_;

        pageNumIndex_[prevSpan->pagenum_].Catch(prevSpan);
        spanPool.Delete(prevSpan);
    }

    while (true)
    {
        page_t nextId = usedSpan->pageid_ + usedSpan->pagenum_;
        span* nextSpan = (span*)spanMap_.get(nextId);
        if (nextSpan == nullptr)
            break;

        if (nextSpan->isUse_ == true)
            break;

        if (nextSpan->pagenum_ + usedSpan->pagenum_ > PagesMax - 1)
            break;

        usedSpan->pagenum_ += nextSpan->pagenum_;

        pageNumIndex_[nextSpan->pagenum_].Catch(nextSpan);
        spanPool.Delete(nextSpan);
    }

    pageNumIndex_[usedSpan->pagenum_].PushFront(usedSpan);
    usedSpan->isUse_ = false;
    //spanMap_[usedSpan->pageid_] = usedSpan;
    spanMap_.set(usedSpan->pageid_, usedSpan);
    //spanMap_[usedSpan->pageid_ + usedSpan->pagenum_ - 1] = usedSpan;
    spanMap_.set(usedSpan->pageid_ + usedSpan->pagenum_ - 1, usedSpan);
}

span *pageCache::MapObjectToSpan(void *obj)
{
    //unique_lock<recursive_mutex> lock(pageMtx_);
    page_t id = ((page_t)obj >> PageShift);
    span* usedSpan = (span*)spanMap_.get(id);
    if (usedSpan != nullptr)
        return usedSpan;
    else
    {
        assert(false);
        return nullptr;
    }
}

void *pageCache::systemAlloc(size_t kpage)
{
    size_t size = kpage << PageShift;
    size_t alignment = 1 << PageShift;
    void *ptr = nullptr;

#if defined(_WIN32)
    ptr = _aligned_malloc(size, alignment);
#elif defined(__linux__) || defined(__APPLE__)
    ptr = aligned_alloc(alignment, size);
#endif
    if (ptr == nullptr)
        throw bad_alloc();

    return ptr;
}

void pageCache::systemFree(void *ptr)
{
    assert(ptr);

#if defined(_WIN32)
    _aligned_free(ptr);
#elif defined(__linux__) || defined(__APPLE__)
    free(ptr);
#endif
    ptr = nullptr;
}