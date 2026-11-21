// NpHeightField.cpp: the height-field implementation: constructor, destructor and the methods.

#include "physx/HeightField.h"
#include "physx/NpPhysicsSDK.h"
#include "physx/NpScene.h"
#include "physx/NxUserAllocator.h"
#include "physx/NpHeightField.h"
#include "physx/px_types.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp
extern NpPhysicsSDK* gNpPhysicsSDK;                                                       // NpPhysicsSDK.cpp: the SDK object

// The SDK's write lock (as NpPhysicsSDK.cpp's): the lock word of every scene is taken in turn; the destructor
// releases those taken. A slot whose lock is refused reports it and returns (the line is the SDK source's, in the report).
struct sSdkWriteLock {
    u32 mCount;
    sSdkWriteLock()
        : mCount(0)
    {
    }
    ~sSdkWriteLock()
    {
        for (u32 i = 0; i < mCount; i++) {
            unlock__7NxMutexFv(static_cast<NpScene*>(gNpPhysicsSDK->mScenes[i])->ReadWriteMutex::mApiLock);
        }
    }
};

#define SDK_WRITE_LOCK(lock, line, failed)                                                                        \
    sSdkWriteLock lock;                                                                                           \
    for (u32 i = 0; i < gNpPhysicsSDK->getNbScenesFast(); i++) {                                                  \
        if (!trylock__7NxMutexFv(static_cast<NpScene*>(gNpPhysicsSDK->mScenes[i])->ReadWriteMutex::mApiLock)) {                \
            PxReportError(2, "NpHeightField.cpp", line, 0,                                                        \
                          "PhysicsSDK: WriteLock is still aquired. Procedure call skipped to avoid a deadlock!"); \
            return failed;                                                                                        \
        }                                                                                                         \
        lock.mCount++;                                                                                            \
    }

inline void NpHeightField::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NpHeightField::NpHeightField(HeightField* core)
    : mInstanceCount(0)
    , mCoreHeightField(core)
{
}

NpHeightField::~NpHeightField()
{
    mCoreHeightField->release();
}

// saveToDesc
bool NpHeightField::saveToDesc(NxHeightFieldDesc* desc)
{
    SDK_WRITE_LOCK(lock, 0x20, false);
    return mCoreHeightField->saveToDesc(desc);
}

// loadFromDesc
bool NpHeightField::loadFromDesc(NxHeightFieldDesc* desc)
{
    SDK_WRITE_LOCK(lock, 0x28, false);
    return mCoreHeightField->load(desc);
}

// the samples into a buffer (at most size bytes), returns the count
u32 NpHeightField::saveCells(void* buffer, u32 size)
{
    SDK_WRITE_LOCK(lock, 0x31, 0);
    return mCoreHeightField->saveCells(buffer, size);
}

u32 NpHeightField::getNbRows()
{
    return mCoreHeightField->getNbRows();
}

u32 NpHeightField::getNbColumns()
{
    return mCoreHeightField->getNbColumns();
}

u32 NpHeightField::getFormat()
{
    return mCoreHeightField->getFormat();
}

u32 NpHeightField::getSampleStride()
{
    return mCoreHeightField->getSampleStride();
}

f32 NpHeightField::getVerticalExtent()
{
    return mCoreHeightField->queryVerticalExtent();
}

f32 NpHeightField::getConvexEdgeThreshold()
{
    return mCoreHeightField->getConvexEdgeThreshold();
}

u32 NpHeightField::getFlags()
{
    return mCoreHeightField->getFlags();
}

f32 NpHeightField::getHeight(f32 x, f32 z)
{
    return mCoreHeightField->getInterpolatedHeight(x, z);
}

void* NpHeightField::getCells()
{
    return mCoreHeightField->getSamples();
}
