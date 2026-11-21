// ContactStream.cpp: the contact stream's constructor, destructor and reset.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

ContactStream::ContactStream()
{
    reset();
}

// the stream's container destroyed (global delete under the flag)
ContactStream::~ContactStream()
{
}

// the stream holds the pair count only
void ContactStream::reset()
{
    mStream.Reset();
    mNumPoints = 0;
    udword index = mStream.GetNbEntries();
    mStream.Add((udword)0);
    mPairCountIndex = index;
    mPatchCountIndex = 0;
    mPointCountIndex = 0;
    mShape0 = 0;
    mShape1 = 0;
    mPairFlags = 0;
    setZero(mLastNormal);
}

// IceCore::Allocateable::operator delete[]: ICE's allocator
void IceCore::Allocateable::operator delete[](void* memory)
{
    GetAllocator()->free(memory);
}
