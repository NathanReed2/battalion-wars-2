// The shape descriptor (the SDK's NxShapeDesc): the shape creation reads it into the core shape record
// (NvShapeDesc.h).
#ifndef PHYSX_NPSHAPEDESC_H
#define PHYSX_NPSHAPEDESC_H

#include "physx/px_types.h"
#include "physx/NxMat34.h"
#include "physx/NxGroupsMask.h"
#include "physx/NxCCDSkeleton.h"

class NpHeightField; // the height field interface (NpHeightField.h)

class NpShapeDesc {
public:
  int type;              // the shape type (0 plane, 1 sphere, 2 box, 3 capsule, 7 height field)
  NxMat34 localPose;          // the local pose
  u32 shapeFlags;              // flags
  u16 group;              // group
  u16 materialIndex;              // material index
  NxCCDSkeleton* ccdSkeleton;  // the CCD skeleton (NxCCDSkeleton.h)
  f32 density;
  f32 mass;
  f32 skinWidth;              // -1: the SDK's parameter 1
  u32 userDataAndName[2];
  NxGroupsMask groupsMask;   // the group mask
    virtual ~NpShapeDesc();           // the vtable pointer follows the data
  union {
        f32 paramX;                     // plane normal x, sphere radius, box x, capsule radius
        NpHeightField* heightField;     // the height field (type 7)
    };
  f32 paramY;
  union {
        f32 paramZ;
        u32 capsuleFlags;                 // the capsule's word
    };
  f32 paramW;              // the plane's d
  u16 materialIndexHighBits;
  u16 holeMaterial;
  u32 meshFlags;
};

#endif
