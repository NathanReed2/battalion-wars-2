// ICE core pieces the OPCODE code uses: the allocator interface and the size_t container.
#ifndef PHYSX_ICECORE_H
#define PHYSX_ICECORE_H

#include "physx/px_types.h"
#include "physx/px_libc.h"

typedef unsigned int udword; // size_t stays unsigned long
typedef int BOOL;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

namespace IceCore {

enum MemoryType {
    MEMORY_UNK_12 = 0x12, // the octree
    MEMORY_UNK_13 = 0x13, // the octree's cells
    MEMORY_UNK_40 = 0x40, // Container / ContainerSizeT entries
    MEMORY_UNK_42 = 0x42, // HandleManager objects
    MEMORY_UNK_43 = 0x43, // HandleManager out-to-in table
    MEMORY_UNK_44 = 0x44, // HandleManager in-to-out table
    MEMORY_UNK_45 = 0x45, // HandleManager stamps
    MEMORY_UNK_48 = 0x48, // RadixSort ranks
    MEMORY_UNK_49 = 0x49, // RadixSort second ranks
};

} // namespace IceCore

class NxUserAllocator;

// vtable: malloc, realloc, free; its one object is PhysicsSDK.cpp's gPhysicsSDKAllocator.
class IceAllocator {
public:
    virtual void* malloc(unsigned long size, IceCore::MemoryType type);
    virtual void* realloc(void* memory, unsigned long size);
    virtual void free(void* memory);

  NxUserAllocator* mpUserAllocator; // the SDK's allocator
};

extern "C" IceAllocator* GetAllocator();

// Frees an owned buffer through the allocator and clears the pointer.
#define ICE_FREE(x)                  \
    {                                \
        if (x) {                     \
            GetAllocator()->free(x); \
            x = 0;                   \
        }                            \
    }

namespace IceCore {

// operator new / delete of the ICE classes.
class Allocateable {
public:
    static void* operator new(unsigned long size, MemoryType type) { return GetAllocator()->malloc(size, type); }
    static void operator delete(void* memory) { GetAllocator()->free(memory); }
    static void* operator new[](unsigned long size, MemoryType type) { return GetAllocator()->malloc(size, type); }
    static void operator delete[](void* memory);
};

// growth factor 2.0.
class ContainerSizeT {
public:
    ContainerSizeT();
    ~ContainerSizeT();
    void InitSharedBuffers(udword maxEntries, unsigned long* entries);
    ContainerSizeT& Empty();
    bool Delete(unsigned long entry);
    bool Resize(udword needed);

    void DeleteIndex(udword index) { mEntries[index] = mEntries[--mCurNbEntries]; }

    ContainerSizeT& Add(unsigned long entry)
    {
        if (mCurNbEntries == mMaxNbEntries) {
            Resize(1);
        }
        mEntries[mCurNbEntries++] = entry;
        return *this;
    }

    void Reset()
    {
        if (mCurNbEntries) {
            mCurNbEntries = 0;
        }
    }

    udword GetNbEntries() const { return mCurNbEntries; }
    unsigned long GetEntry(udword i) const { return mEntries[i]; }

  udword mMaxNbEntries;
  udword mCurNbEntries;
  unsigned long* mEntries;
  f32 mGrowthFactor;
};

// ICE's Container of udwords; ContactStream keeps its stream in one.
class Container {
public:
    Container();
    ~Container();
    void InitSharedBuffers(udword maxEntries, udword* entries);
    Container& Empty();
    bool Resize(udword needed);

    Container& Reset()
    {
        if (mCurNbEntries) { // ICE: avoids the write if possible
            mCurNbEntries = 0;
        }
        return *this;
    }
    udword GetNbEntries() const { return mCurNbEntries; }
    udword* GetEntries() const { return mEntries; }
    udword GetEntry(udword i) const { return mEntries[i]; }

    Container& Add(udword entry)
    {
        if (mCurNbEntries == mMaxNbEntries) {
            Resize(1);
        }
        mEntries[mCurNbEntries++] = entry;
        return *this;
    }

    Container& Add(const udword* entries, udword nb)
    {
        if (mCurNbEntries + nb > mMaxNbEntries) {
            Resize(nb);
        }
        memcpy(&mEntries[mCurNbEntries], entries, nb * sizeof(udword));
        mCurNbEntries += nb;
        return *this;
    }

    Container& Add(float entry)
    {
        if (mCurNbEntries == mMaxNbEntries) {
            Resize(1);
        }
        mEntries[mCurNbEntries++] = *(udword*)&entry;
        return *this;
    }

  udword mMaxNbEntries;
  udword mCurNbEntries;
  udword* mEntries;
  f32 mGrowthFactor;
};

// Handles to objects that keep a dense object list: ctor, dtor.
class HandleManager : public Allocateable {
public:
    HandleManager();
    ~HandleManager();
    bool SetupLists(void** objects = 0, unsigned short* outToIn = 0, unsigned short* inToOut = 0,
                    unsigned short* stamps = 0);
    udword Add(void* object);   // the handle (stamp << 16 | index)
    void Remove(udword handle);

  void** mObjects;
  udword mCurrentNbObjects;
  udword mMaxNbObjects;
  unsigned short* mOutToIn;
  unsigned short* mInToOut;
  unsigned short* mStamps;
  udword mNbFreeIndices;
};

enum RadixHint {
    RADIX_SIGNED,
    RADIX_UNSIGNED,
};

// ICE's radix sort with temporal coherence: ctor, dtor. The top bit of mCurrentSize marks the
// ranks invalid (the constructor sets it; a sort pass clears it).
class RadixSort : public Allocateable {
public:
    RadixSort();
    ~RadixSort();
    RadixSort& Sort(const udword* input, udword nb, RadixHint hint);
    RadixSort& Sort(const float* input, udword nb);
    bool Resize(udword nb);

    void CheckResize(udword nb)
    {
        udword curSize = mCurrentSize & 0x7FFFFFFF;
        if (nb != curSize) {
            if (nb > curSize) {
                Resize(nb);
            }
            mCurrentSize = nb;
            mCurrentSize |= 0x80000000;
        }
    }

  udword mCurrentSize;
  udword* mRanks;
  udword* mRanks2;
  udword mTotalCalls;
  udword mNbHits;
  bool mDeleteRanks;
};

} // namespace IceCore

#endif
