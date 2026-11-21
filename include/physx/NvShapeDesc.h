// The record the core scene makes a core shape.
// Actor.cpp fills it from a shape descriptor or for a compound; both clear it first.
#ifndef PHYSX_NVSHAPEDESC_H
#define PHYSX_NVSHAPEDESC_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxQuat.h"
#include "physx/NxGroupsMask.h"

class NpActor;
class BodyState;
class Shape;
class HeightField;

struct NvShapeDesc {
  int shapeType;              // the shape type (9: a compound)
  BodyState* body;   // the actor's body
  Shape* compound;   // the actor's shape (0 for the compound)
  int ccdSkeleton;              // the descriptor's CCD skeleton, when there is one
  NpActor* actorInterface;         // the actor's interface
  void* nxShape;            // the shape's interface object
  void* npShape;            // the Np shape
  u16 actorGroup;              // the actor's group
  u32 actorFlags;              // the actor's flags
  NxVec3 localPosition;           // the shape's position
  NxQuat localOrientation;           // the shape's orientation
  u16 shapeGroup;              // the descriptor's group
  u16 materialIndex;              // the descriptor's material index
  u32 shapeFlags;              // the descriptor's flags (8 for the compound)
  f32 skinWidth;              // the descriptor's skin width, or the SDK's value for -1
  NxGroupsMask groupsMask;   // the descriptor's groups mask
  union {                  // the type's own fields
        f32 paramX;
        HeightField* heightField;       // the height field's core (type 7)
    };
  f32 paramY;
  union {
        f32 paramZ;
        u32 capsuleFlags;                 // the capsule's word
    };
  f32 paramW;
  u16 materialIndexHighBits;
  u16 holeMaterial;
  u32 meshFlags;
  u8 pad_74[0x40];
};

#endif
