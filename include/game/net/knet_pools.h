// The four memory pools of the KNET code (created by cKNETSession's constructor, destroyed with it).
#ifndef GAME_NET_KNET_POOLS_H
#define GAME_NET_KNET_POOLS_H

#include "game/net/cNetPool.h"

cNetPool* getObjectPool();              // "KNETObjectPool"
cNetPool* getPacketPool();              // "KNETPacketPool"
cNetPool* getGuaranteedPool();          // "KNETGuaranteedPool"
cNetPool* getGuaranteedOrderedPool();   // "KNETGuaranteedOrderedPool"

inline void netPoolRelease(void* block) {
    getObjectPool()->free(block);
}

// Destroys an object that was allocated from the object pool.
template <class T>
inline void knetDelete(T* object) {
    if (object) {
        object->~T();
        netPoolRelease(object);
    }
}

// Operator new/delete of the classes that live in the object pool.
#define KNET_POOL_ALLOCATION                                                          \
    void* operator new(unsigned long size) { return getObjectPool()->alloc(size); }   \
    void operator delete(void* block) { netPoolRelease(block); }

// Allocates from the pools' memory source: new (allocator) cNetPool(...).
inline void* operator new(unsigned long size, cNetAllocator* allocator) {
    return allocator->alloc(size);
}

// Allocates from a pool: new (pool) T.
inline void* operator new(unsigned long size, cNetPool* pool) {
    return pool->alloc(size);
}

#endif
