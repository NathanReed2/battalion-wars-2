// IcePrunable: Prunable and the user's three callbacks.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

// The octree's callbacks (IceOctree), set by every Prunable's constructor
extern PrunableMatrixCallback gOctreeMatrixCallback;
extern PrunableSphereCallback gOctreeSphereCallback;

// The user's callbacks, set by the scene
PrunableMatrixCallback gPrunableUserMatrixCallback;
PrunableSphereCallback gPrunableUserSphereCallback;
PrunableAABBCallback gPrunableUserAABBCallback;

// ---- Prunable ----

void* gMatrixCallback(void* user)
{
    if (gPrunableUserMatrixCallback) {
        return gPrunableUserMatrixCallback(((Prunable*)user)->mUserData);
    }
    return 0;
}

void gSphereCallback(void* user, Sphere& sphere)
{
    if (gPrunableUserSphereCallback) {
        gPrunableUserSphereCallback(((Prunable*)user)->mUserData, sphere);
    }
}

Prunable::Prunable()
    : mUserData(0), mFlags(0), mPruner(0), mGroups(0xFFFFFFFF), mHandle(0xFFFF), mPrunerIndex(0), mPruningSection(0)
{
    gOctreeMatrixCallback = gMatrixCallback;
    gOctreeSphereCallback = gSphereCallback;
    mOctreeObject.mOwner = this;
}

Prunable::~Prunable()
{
    RemoveFromPruner();
}

bool Prunable::OnModifiedFlag()
{
    return true;
}

const AABB* Prunable::GetWorldAABB()
{
    return mPruner->GetWorldAABB(*this);
}

void Prunable::ComputeWorldAABB(AABB& box)
{
    if (gPrunableUserAABBCallback) {
        gPrunableUserAABBCallback(mUserData, box);
    }
    mFlags |= PRUNING_FLAG_WORLD_BOX;
}

bool Prunable::SetPrunerIndex(int index)
{
    if (index < 0 || index >= 4) {
        return false;
    }
    mPrunerIndex = index;
    return true;
}

extern "C" bool SetPruningSection__Q26Opcode8PrunableFQ26Opcode14PruningSection(Prunable* object, int value)
{
    if (value < 0 || value >= 3) {
        return false;
    }
    object->mPruningSection = value;
    return true;
}

bool Prunable::RemoveFromPruner()
{
    if (mHandle == 0xFFFF) {
        return false;
    }
    if (mPruner) {
        return mPruner->RemoveObject(*this);
    }
    return false;
}

bool Prunable::Set(PruningFlag flag, bool on)
{
    if (on) {
        return Enable(flag);
    }
    return Disable(flag);
}

// The flag is set.
inline BOOL prunableIsSet(const Prunable& object, PruningFlag flag)
{
    return object.mFlags & flag;
}

bool Prunable::Enable(PruningFlag flag)
{
    if (prunableIsSet(*this, flag)) {
        return true;
    }
    if (flag & PRUNING_FLAG_WORLD_BOX) {
        return false;
    }
    mFlags |= flag;
    return OnModifiedFlag();
}

bool Prunable::Disable(PruningFlag flag)
{
    if (!prunableIsSet(*this, flag)) {
        return true;
    }
    if (flag & PRUNING_FLAG_WORLD_BOX) {
        return false;
    }
    mFlags &= ~flag;
    return OnModifiedFlag();
}

bool Prunable::Flip(PruningFlag flag)
{
    if (flag & PRUNING_FLAG_WORLD_BOX) {
        return false;
    }
    mFlags ^= flag;
    return OnModifiedFlag();
}
