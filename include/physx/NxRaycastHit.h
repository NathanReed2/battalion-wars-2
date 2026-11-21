// The ray cast result the shapes' raycast fills: the flag word says which members are set (bits 0x1, 0x2,
// 0x4, 0x8, 0x10, 0x40, 0x80, the ray cast's hint flags). The SDK's NxRaycastHit.
#ifndef PHYSX_NXRAYCASTHIT_H
#define PHYSX_NXRAYCASTHIT_H

#include "physx/NxVec3.h"

struct NxRaycastHit {
  int shape;          // the shape's interface object (0x1)
  NxVec3 worldImpact;
  NxVec3 worldNormal; // 0x4 smooth, 0x40 face
  u32 faceID;
  u32 internalFaceID;
  f32 distance;
  f32 u;
  f32 v;
  u16 materialIndex;
  u32 flags;
};

#endif
