// IcePruningPool: the pruning pool.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

// ---- PruningPool ----

PruningPool::PruningPool()
{
    mNbTotalObjects = 0;
    mCapacity = 0;
    mWorldBoxes = 0;
    mObjects = 0;
    mNbObjects = 0;
    mNbSingleObjects = 0;
    mNbCompoundObjects = 0;
}

PruningPool::~PruningPool()
{
    ICE_FREE(mWorldBoxes);
    ICE_FREE(mObjects);
}

bool PruningPool::Init(udword nb)
{
    if (!nb) {
        return false;
    }
    ICE_FREE(mWorldBoxes);
    ICE_FREE(mObjects);
    mNbTotalObjects = nb;
    mCapacity = nb;
    mWorldBoxes = (AABB*)GetAllocator()->malloc(nb * sizeof(AABB), (IceCore::MemoryType)0x3B);
    if (!mWorldBoxes) {
        return false;
    }
    mObjects = (Prunable**)GetAllocator()->malloc(nb * sizeof(Prunable*), (IceCore::MemoryType)0x3C);
    return mObjects != 0;
}

bool PruningPool::Resize()
{
    if (mNbTotalObjects == mCapacity) {
        mCapacity = mCapacity ? (mCapacity *= 2) : 4;
        AABB* boxes = (AABB*)GetAllocator()->malloc(mCapacity * sizeof(AABB), (IceCore::MemoryType)0x3B);
        if (!boxes) {
            return false;
        }
        Prunable** objects = (Prunable**)GetAllocator()->malloc(mCapacity * sizeof(Prunable*), (IceCore::MemoryType)0x3C);
        if (!objects) {
            return false;
        }
        if (mWorldBoxes) {
            memcpy(boxes, mWorldBoxes, mNbTotalObjects * sizeof(AABB));
        }
        if (mObjects) {
            memcpy(objects, mObjects, mNbTotalObjects * sizeof(Prunable*));
        }
        ICE_FREE(mWorldBoxes);
        ICE_FREE(mObjects);
        mWorldBoxes = boxes;
        mObjects = objects;
    }
    return true;
}

bool PruningPool::AddObject(Prunable& object)
{
    if (!Resize()) {
        return false;
    }
    if (object.mPruningSection == 0) {
        udword first1 = mNbObjects + mNbSingleObjects;
        if (mNbCompoundObjects) {
            mWorldBoxes[mNbTotalObjects] = mWorldBoxes[first1];
            mObjects[mNbTotalObjects] = mObjects[first1];
            mObjects[mNbTotalObjects]->mHandle = mNbTotalObjects;
        }
        udword index = mNbObjects;
        if (mNbSingleObjects) {
            mWorldBoxes[first1] = mWorldBoxes[index];
            mObjects[first1] = mObjects[index];
            mObjects[first1]->mHandle = first1;
        }
        mWorldBoxes[index].SetEmpty();
        mObjects[index] = &object;
        mObjects[index]->mHandle = index;
        mNbObjects++;
    } else if ((int)object.mPruningSection == 1) { // compared as an int
        udword index = mNbObjects + mNbSingleObjects;
        if (mNbCompoundObjects) {
            mWorldBoxes[mNbTotalObjects] = mWorldBoxes[index];
            mObjects[mNbTotalObjects] = mObjects[index];
            mObjects[mNbTotalObjects]->mHandle = mNbTotalObjects;
        }
        mWorldBoxes[index].SetEmpty();
        mObjects[index] = &object;
        mObjects[index]->mHandle = index;
        mNbSingleObjects++;
    } else {
        mWorldBoxes[mNbTotalObjects].SetEmpty();
        mObjects[mNbTotalObjects] = &object;
        mObjects[mNbTotalObjects]->mHandle = mNbTotalObjects;
        mNbCompoundObjects++;
    }
    mNbTotalObjects++;
    return true;
}

void PruningPool::RemoveObject(Prunable& object)
{
    mNbTotalObjects--;
    if (object.mPruningSection == 0) {
        udword last0 = mNbObjects - 1;
        if (last0 != object.mHandle) {
            mWorldBoxes[object.mHandle] = mWorldBoxes[last0];
            mObjects[object.mHandle] = mObjects[last0];
            mObjects[last0]->mHandle = object.mHandle;
        }
        udword last1 = mNbObjects + mNbSingleObjects - 1;
        if (last1 != last0) {
            mWorldBoxes[last0] = mWorldBoxes[last1];
            mObjects[last0] = mObjects[last1];
            mObjects[last1]->mHandle = last0;
        }
        udword last2 = mNbObjects + mNbSingleObjects + mNbCompoundObjects - 1;
        if (last2 != last1) {
            mWorldBoxes[last1] = mWorldBoxes[last2];
            mObjects[last1] = mObjects[last2];
            mObjects[last2]->mHandle = last1;
        }
        mNbObjects--;
    } else if ((int)object.mPruningSection == 1) { // compared as an int
        udword last1 = mNbObjects + mNbSingleObjects - 1;
        if (last1 != object.mHandle) {
            mWorldBoxes[object.mHandle] = mWorldBoxes[last1];
            mObjects[object.mHandle] = mObjects[last1];
            mObjects[last1]->mHandle = object.mHandle;
        }
        udword last2 = mNbObjects + mNbSingleObjects + mNbCompoundObjects - 1;
        if (last2 != last1) {
            mWorldBoxes[last1] = mWorldBoxes[last2];
            mObjects[last1] = mObjects[last2];
            mObjects[last2]->mHandle = last1;
        }
        mNbSingleObjects--;
    } else {
        udword last2 = mNbObjects + mNbSingleObjects + mNbCompoundObjects - 1;
        if (last2 != object.mHandle) {
            mWorldBoxes[object.mHandle] = mWorldBoxes[last2];
            mObjects[object.mHandle] = mObjects[last2];
            mObjects[last2]->mHandle = object.mHandle;
        }
        mNbCompoundObjects--;
    }
    object.mHandle = 0xFFFF;
}
