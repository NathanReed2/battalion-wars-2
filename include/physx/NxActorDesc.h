// The actor descriptor the scene's createActor takes and the core actor loads, and the body descriptor it
// points to.
#ifndef PHYSX_NXACTORDESC_H
#define PHYSX_NXACTORDESC_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxMat34.h"
#include "physx/NxArray.h"
#include "physx/NxMatInline.h"
#include "physx/px_libc.h"

class NpShapeDesc;   // the shape descriptor

struct NxBodyDesc {
  NxMat34 massLocalPose;   // the mass frame
  NxVec3 massSpaceInertia;    // inverted for the body; all three 0: the mass comes from the shapes
  f32 mass;       // inverted for the body; the shapes' total mass is scaled to it
  NxVec3 linearVelocity;
  NxVec3 angularVelocity;
  f32 wakeUpCounter;
  f32 linearDamping;
  f32 angularDamping;
  f32 maxAngularVelocity;       // squared; not above 0: the SDK's parameter 7
  f32 CCDMotionThreshold;
  u32 flags;
  f32 sleepLinearVelocity;       // squared; not above 0: the SDK's parameter 2
  f32 sleepAngularVelocity;       // squared; not above 0: the SDK's parameter 3
  u32 solverIterationCount;
};

// The description's pose: its inline constructor zeroes the translation (z, y, x) and sets the rotation to the
// identity, before the description's other members
class NxActorDescPose : public NxMat34 {
public:
    NxActorDescPose()
    {
        translation.x = translation.y = translation.z = 0.0f;
        rotation.id();
    }
};

// The constructor: the members, then the whole record cleared; the loader sets the defaults
// itself after each declaration
struct NxActorDesc {
    NxActorDesc()
    {
        memset(this, 0, sizeof(*this));
    }
    void setToDefault()
    {
        body = 0;
        density = 0.0f;
        globalPose.rotation.id();
        globalPose.translation.x = globalPose.translation.y = globalPose.translation.z = 0.0f;
        flags = 0;
        userData = 0;
        name = 0;
        group = 0;
        shapes.clear();
        type = 1;
    }

  NxActorDescPose globalPose;    // the pose
  NxBodyDesc* body;   // the body descriptor; 0: no body
  f32 density;
  u32 flags;               // the flags (setPublicFlags_API); bit 4 is updateMassFromShapes' last argument
  u16 group;               // the group
  void* userData;             // the actor interface's user data
  char* name;             // the name
  int type;               // 1 or 2: the shapes are made; else none
  NxArray<NpShapeDesc*, PxArrayKujuAllocator> shapes;   // the shape descriptors
};

#endif
