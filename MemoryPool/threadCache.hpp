#pragma once

#include "common.hpp"
#include "centralCache.hpp"
#include "freeList.hpp"
#include "objectPool.hpp"

class threadCache : noncopyable
{
public:
    static void *threadAlloc(size_t size);
    static void threadFree(void *ptr);

private:
    void *Allocate(size_t size);
    void Deallocate(void *ptr, size_t size);

    void *CatchCache(size_t index, size_t size);
    void overlong(freeList &list, size_t size);

    static size_t RoundUp(size_t bytes);
    static size_t _RoundUp(size_t bytes, size_t align);

    static size_t aligning(size_t bytes);
    static centralCache *underlying_;

    static const size_t alignments[NumBucket];
    static thread_local threadCache *pTLS;
    static parallelPool<threadCache> tlsPool;

    freeList freeTypeIndex_[lists];
};