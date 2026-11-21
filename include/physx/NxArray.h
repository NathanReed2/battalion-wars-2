// NxArray: the SDK's growable array (begin, end, capacity end). A full array grows to twice (size + 1) elements:
// a new block, the elements copied, the old block freed.
#ifndef PHYSX_NXARRAY_H
#define PHYSX_NXARRAY_H

#include "physx/NxUserAllocator.h"
#include "physx/px_kuju.h"
#include "physx/px_types.h"

// Where an array's block comes from: the SDK allocator (type 0xFB), or the allocator functions given
struct PxArrayAllocator {
    static void* malloc(u32 size) { return gPxAllocator->malloc(size, 0xFB); }   // type 0xFB
    static void free(void* block) { gPxAllocator->free(block); }
    enum { kTestsThis = 1 };   // the destructor tests its array's address once more
};
struct PxArrayKujuAllocator {
    static void* malloc(u32 size) { return physicsAllocatorAlloc(size); }
    static void free(void* block) { physicsAllocatorFree(block); }
    enum { kTestsThis = 0 };   // no test of the address of its own
};

template <class T, class Alloc = PxArrayAllocator>
class NxArray {
public:
  T* mBegin;
  T* mEnd;
  T* mCapacityEnd;
  u8 pad_0C[4]; // never accessed; arrays lie 0x10 apart

    NxArray()
        : mBegin(0)
        , mEnd(0)
        , mCapacityEnd(0)
    {
    }

    // an array object of its own
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); }

    u32 size() const { return mEnd - mBegin; }
    u32 capacity() const { return mBegin == 0 ? 0 : (u32)(mCapacityEnd - mBegin); } // the SDK's
    T& operator[](u32 i) { return mBegin[i]; }
    T& back() { return mEnd[-1]; }

    // the SDK's popBack / replaceWithLast
    void popBack()
    {
        --mEnd;
        mEnd->~T();
    }
    void replaceWithLast(u32 position)
    {
        if (position != size() - 1) {
            T& element = back();
            (*this)[position] = element;
        }
        popBack();
    }

    // the SDK's reserve / pushBack / copy (Foundation NxArray.h); two null tests before the free
    void reserve(u32 n)
    {
        if (capacity() < n) {
            T* s = allocate(n);
            copy(mBegin, mEnd, s);
            destroyRange(mBegin, mEnd);
            if (mBegin) {
                deallocate(mBegin);
            }
            mCapacityEnd = s + n;
            mEnd = s + size();
            mBegin = s;
        }
    }
    void pushBack(const T& x)
    {
        if (mCapacityEnd <= mEnd) {
            reserve((1 + size()) * 2);
        }
        *mEnd = x;
        mEnd++;
    }
    // reserve's destroy takes the range by value (the clear's is by reference, below)
    static void destroyRange(T* f, T* l)
    {
        for (; f != l; ++f) {
            f->~T();
        }
    }
    static T* copy(const T* f, const T* l, T* p)
    {
        for (; f != l; ++p, ++f) {
            *p = *f;
        }
        return p;
    }

    // the SDK's reserve takes its block from this inline
    static T* allocate(u32 n) { return (T*)Alloc::malloc(n * sizeof(T)); }

    static void deallocate(void* block)
    {
        if (block) {
            Alloc::free(block);
        }
    }

    // the SDK's clear: destroy takes the range by const reference, so the begin is loaded again for the end's store
    static void destroy(T* const& first, T* const& last)
    {
        T* end = last;
        for (T* element = first; element != end; element++) {
            element->~T();
        }
    }
    void clear()
    {
        destroy(mBegin, mEnd);
        mEnd = mBegin;
    }

    ~NxArray()
    {
        if (!Alloc::kTestsThis || this) {
            for (T* element = mBegin; element != mEnd; element++) {
                element->~T();
            }
            if (mBegin) {
                deallocate(mBegin);
            }
            mBegin = 0;
            mEnd = 0;
            mCapacityEnd = 0;
        }
    }
};

// Empties an array (the elements destroyed, the block kept) through reserve's destroy by value
template <class T, class A>
static inline void clear(NxArray<T, A>& array)
{
    NxArray<T, A>::destroyRange(array.mBegin, array.mEnd);
    array.mEnd = array.mBegin;
}

#endif
