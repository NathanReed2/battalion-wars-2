// The joint's "can neither body move" test, shared by Joint.cpp (Joint::processToAxisConstraints) and Articulation.cpp
// (ArticulationMaximal::projectPose).
#ifndef PHYSX_JOINTBODIES_H
#define PHYSX_JOINTBODIES_H

#include "physx/Body.h"
#include "physx/Joint.h"

// A body that is null (the world) or kinematic (NX_BF_KINEMATIC, flag 0x80) does not move.
static inline bool isFixed(Body* body)
{
    bool fixed = true;
    if (body && !(body->getPublicFlags() & 0x80)) {
        fixed = false;
    }
    return fixed;
}

static inline bool bodiesFixed(Joint* joint)
{
    bool fixed = false;
    if (isFixed(joint->mBody[0]) && isFixed(joint->mBody[1])) {
        fixed = true;
    }
    return fixed;
}

#endif
