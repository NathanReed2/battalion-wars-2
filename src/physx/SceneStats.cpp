// SceneStats.cpp: the scene's step statistics.

#include "physx/NxQuatOps.h"
#include "physx/AxisConstraint.h"
#include "physx/Joint.h"
#include "physx/Material.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxContactStreamIterator.h"
#include "physx/NxShapeInterface.h"
#include "physx/Body.h"
#include "physx/CapsuleShape.h"
#include "physx/NPhaseContext.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/SIP.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "game/net/placement_new.h"
#include "physx/JointRows.h"
#include "physx/JointBodies.h" // isFixed, bodiesFixed
#include "physx/NxVecInline.h"
#include "physx/NxMatInline.h"

extern "C" void readOut__10SceneStatsCFR12NxSceneStats(const SceneStatsData* self, NxSceneStats* stats);

// all fourteen words cleared
SceneStats::SceneStats()
{
    mCounters[2] = 0;
    mCounters[3] = 0;
    mCounters[0] = 0;
    mCounters[1] = 0;
    mCounters[4] = 0;
    mCounters[5] = 0;
    mCounters[6] = 0;
    mCounters[7] = 0;
    mCounters[8] = 0;
    mCounters[9] = 0;
    mCounters[10] = 0;
    mCounters[11] = 0;
    mCounters[12] = 0;
    mCounters[13] = 0;
}

// the four step counts cleared
extern "C" void startStep__10SceneStatsFv(SceneStatsData* self)
{
    self->mCounters[2] = 0;
    self->mCounters[4] = 0;
    self->mCounters[6] = 0;
    self->mCounters[8] = 0;
}

// each step count's maximum raised (unsigned)
extern "C" void endStep__10SceneStatsFv(SceneStatsData* self)
{
    if ((u32)self->mCounters[2] > (u32)self->mCounters[3]) {
        self->mCounters[3] = self->mCounters[2];
    }
    if ((u32)self->mCounters[4] > (u32)self->mCounters[5]) {
        self->mCounters[5] = self->mCounters[4];
    }
    if ((u32)self->mCounters[6] > (u32)self->mCounters[7]) {
        self->mCounters[7] = self->mCounters[6];
    }
    if ((u32)self->mCounters[8] > (u32)self->mCounters[9]) {
        self->mCounters[9] = self->mCounters[8];
    }
}

// the words into the SDK's statistics record (the first pair after the second)
extern "C" void readOut__10SceneStatsCFR12NxSceneStats(const SceneStatsData* self, NxSceneStats* stats)
{
    int* out = (int*)stats;
    out[0] = self->mCounters[2];
    out[1] = self->mCounters[3];
    out[2] = self->mCounters[0];
    out[3] = self->mCounters[1];
    out[4] = self->mCounters[4];
    out[5] = self->mCounters[5];
    out[6] = self->mCounters[6];
    out[7] = self->mCounters[7];
    out[8] = self->mCounters[8];
    out[9] = self->mCounters[9];
    out[14] = self->mCounters[10];
    out[15] = self->mCounters[11];
    out[16] = self->mCounters[12];
    out[17] = self->mCounters[13];
}
