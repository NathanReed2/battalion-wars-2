// Constraint.cpp: the solvable's empty slots and the constraint's body accessor.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

extern "C" void notifyMaxForceExceeded__8SolvableFR14AxisConstraintf(CompoundShapeCore*);
extern "C" void solve__8SolvableFf(CompoundShapeCore*);
extern "C" void zeroBias__8SolvableFv(CompoundShapeCore*);
extern "C" void getLocalPointsDistance__10ConstraintCFRC6NxVec3RC6NxVec3R6NxVec3(const Joint* self, const NxVec3* anchor0, const NxVec3* anchor1, NxVec3* __restrict out);
extern "C" Body* getBody__10ConstraintFUi(Joint* self, u32 i);
extern "C" Body* constraintGetBodyFromNvJoint(u8* base, u32 i);

extern "C" void notifyMaxForceExceeded__8SolvableFR14AxisConstraintf(CompoundShapeCore*) {}
extern "C" void solve__8SolvableFf(CompoundShapeCore*) {}
extern "C" void zeroBias__8SolvableFv(CompoundShapeCore*) {}

// the joint's two anchors (each in its body's frame, the world's without a body) apart: the first's world
// point less the second's. The first as M * a + t in place, the second through NxMat34's operator*
extern "C" void getLocalPointsDistance__10ConstraintCFRC6NxVec3RC6NxVec3R6NxVec3(const Joint* self, const NxVec3* anchor0, const NxVec3* anchor1, NxVec3* __restrict out)
{
    if (self->mBody[0]) {
        const NxMat34& pose0 = self->mBody[0]->mPose;
        *out = nxVecPlus(nxMatTimes(pose0.rotation, *anchor0), pose0.translation);
    } else {
        *out = *anchor0;
    }
    if (self->mBody[1]) {
        NxVec3 p = nxMat34Times(self->mBody[1]->mPose, *anchor1);
        subtract(*out, *out, p);
    } else {
        subtract(*out, *out, *anchor1);
    }
}

// one of the two bodies; its Np thunk
extern "C" Body* getBody__10ConstraintFUi(Joint* self, u32 i)
{
    return self->mBody[i];
}

extern "C" Body* constraintGetBodyFromNvJoint(u8* base, u32 i)
{
    return getBody__10ConstraintFUi((Joint*)(base - 4), i);
}
