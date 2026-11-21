// The SDK's shape descriptions. NxShapeDesc's setToDefault and isValid are defined by the application (which also
// derives the box, sphere, capsule and height field descriptions); the scene loader uses the same table and
// setToDefault for its plane's base part. The plane description: its deleting destructor, setToDefault, isValid.
// The layout is the SDK 2.x one: the vtable pointer after the data.
#ifndef PHYSX_NXSHAPEDESC_H
#define PHYSX_NXSHAPEDESC_H

#include "physx/px_types.h"
#include "physx/NxMat34.h"
#include "physx/NxVec3.h"
#include "physx/NxPlane.h"

extern "C" void* physicsAlloc(u32);     // the game's physics allocator

class NxShapeDesc {
public:
  int type;                // 0 plane, 1 sphere, 2 box, 3 capsule, 7 height field
  NxMat34 localPose;
  u32 shapeFlags;
  u16 group;
  u16 materialIndex;
  void* ccdSkeleton;
  f32 density;
  f32 mass;
  f32 skinWidth;
  void* userData;
  const char* name;
  u32 groupsMask[4];

    NxShapeDesc(int shapeType)          // inlined where the descriptions are built
        : type(shapeType)
    {
        localPose.translation.x = localPose.translation.y = localPose.translation.z = 0.0f;
        setIdentity();
        setToDefault();
    }
    // the application's physics allocator, always 0x74 bytes (the largest description: box, capsule)
    static void* operator new(u32) { return physicsAlloc(0x74); }
    virtual ~NxShapeDesc() {}
    virtual void setToDefault();
    virtual bool isValid() const;

    inline void setIdentity();
    inline void initDefaults();
    inline bool baseValid() const;
};

inline void NxShapeDesc::setIdentity()
{
    localPose.rotation.m[0][0] = 1.0f;
    localPose.rotation.m[0][1] = 0.0f;
    localPose.rotation.m[0][2] = 0.0f;
    localPose.rotation.m[1][0] = 0.0f;
    localPose.rotation.m[1][1] = 1.0f;
    localPose.rotation.m[1][2] = 0.0f;
    localPose.rotation.m[2][0] = 0.0f;
    localPose.rotation.m[2][1] = 0.0f;
    localPose.rotation.m[2][2] = 1.0f;
}

// the SDK's setToDefault body
inline void NxShapeDesc::initDefaults()
{
    setIdentity();
    localPose.translation.x = localPose.translation.y = localPose.translation.z = 0.0f;
    shapeFlags = 8;
    group = 0;
    materialIndex = 0;
    ccdSkeleton = 0;
    skinWidth = -1.0f;
    density = 1.0f;
    mass = -1.0f;
    userData = 0;
    name = 0;
    groupsMask[0] = 0;
    groupsMask[1] = 0;
    groupsMask[2] = 0;
    groupsMask[3] = 0;
}

// the SDK's isValid body (its localPose finite test is empty on this platform)
inline bool NxShapeDesc::baseValid() const
{
    if (group >= 0x20) {
        return false;
    }
    if (shapeFlags & 0xFFFF0000) {
        return false;
    }
    if (type >= 10) {
        return false;
    }
    if (materialIndex == 0xFFFF) {
        return false;
    }
    if (skinWidth != -1.0f && skinWidth < 0.0f) {
        return false;
    }
    return true;
}

// The plane (type 0): normal and d after the base
class NxPlaneShapeDesc : public NxShapeDesc {
public:
    NxPlaneShapeDesc()
        : NxShapeDesc(0)
    {
        setToDefault();
    }
    // the SDK's NX_INLINE members: no key function, so the table and these copies are weak where used
    virtual void setToDefault();
    virtual bool isValid() const;

  NxPlane plane;
};

inline void NxPlaneShapeDesc::setToDefault()
{
    initDefaults();
    plane.normal.x = 0.0f;
    plane.normal.y = 1.0f;
    plane.normal.z = 0.0f;
    plane.distance = 0.0f;
}

// its normal / d finite tests are empty on this platform, then NxShapeDesc::isValid's body inline
inline bool NxPlaneShapeDesc::isValid() const
{
    return baseValid();
}

#endif
