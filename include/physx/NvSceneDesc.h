// NvSceneDesc: the core scene description: the Np scene builds one on the stack from the scene description and
// passes it to the core SDK, which hands it to the core scene constructor.
#ifndef PHYSX_NVSCENEDESC_H
#define PHYSX_NVSCENEDESC_H

#include "physx/px_types.h"
#include "physx/px_libc.h"
#include "physx/NxBounds3.h"
#include "physx/NxVec3.h"

class NvSceneDesc {
public:
    // the defaults are stored, then the whole object is zeroed
    NvSceneDesc()
    {
        mMaxBounds.min.x = 3.402823466e+38f;
        mMaxBounds.min.y = 3.402823466e+38f;
        mMaxBounds.min.z = 3.402823466e+38f;
        mMaxBounds.max.x = NX_MIN_REAL;
        mMaxBounds.max.y = NX_MIN_REAL;
        mMaxBounds.max.z = NX_MIN_REAL;
        mLimits[0] = 0;
        mLimits[1] = 0;
        mLimits[2] = 0;
        mLimits[3] = 0;
        mLimits[4] = 0;
        mDefaultDynamicFriction = 0.0f;
        mDefaultStaticFriction = 0.0f;
        mDefaultRestitution = 0.0f;
        mDefaultDynamicFrictionV = 0.0f;
        mDefaultStaticFrictionV = 0.0f;
        mDefaultDirOfAnisotropyX = 1.0f;
        mDefaultDirOfAnisotropyY = 0.0f;
        mDefaultDirOfAnisotropyZ = 0.0f;
        mDefaultMaterialFlags = 0;
        mDefaultFrictionCombineMode = 0;
        mDefaultRestitutionCombineMode = 0;
        mpDefaultSpring = 0;
        memset(this, 0, sizeof(*this));
    }

  NxVec3 mGravity;     // the gravity
  void* mpUserTriggerReport;      // NxSceneDesc::userTriggerReport
  void* mpUserContactReport;      // NxSceneDesc::userContactReport
  u32 mpRawBoundsReport;
  NxBounds3 mMaxBounds;  // the bounds (copied when the scene description has them)
  u32 mLimits[5];     // the limits record (copied when the scene description has one)
  void* mpNpScene;      // the Np scene
  f32 mTimeStep;
  u32 mFlags;        // the flags
  f32 mDefaultDynamicFriction;
  f32 mDefaultStaticFriction;
  f32 mDefaultRestitution;
  f32 mDefaultDynamicFrictionV;
  f32 mDefaultStaticFrictionV;
  f32 mDefaultDirOfAnisotropyX;        // 1.0 before the clear
  f32 mDefaultDirOfAnisotropyY;
  f32 mDefaultDirOfAnisotropyZ;
  u32 mDefaultMaterialFlags;
  u32 mDefaultFrictionCombineMode;
  u32 mDefaultRestitutionCombineMode;
  u32 mpDefaultSpring;
  u32 mpUserNotify;
  void* mpScheduler;      // the scheduler: the scene description's, else the scene's own
  u32 mThreadMask;
};

#endif
