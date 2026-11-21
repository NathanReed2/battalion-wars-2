// ContactStream: the contact stream of a
// shape pair, written by NearPhasePairCache in the SDK's NxContactStream format: pair count; per pair the two
// shapes and (flags << 16 | patch count); per patch the normal and a point count; per point the point, the separation
// (sign bit: 32-bit feature indices), then by the pair flags the materials, the force slot and the feature indices.
#ifndef PHYSX_CONTACTSTREAM_H
#define PHYSX_CONTACTSTREAM_H

#include "physx/IceCore.h"
#include "physx/NxVec3.h"
#include "physx/px_types.h"

class Shape;   // the core shape

class ContactStream {
public:
    ContactStream();
    ~ContactStream();
    void reset();      // the stream holds the pair count only
    inline void addPoint(const NxVec3& point, f32 separation, u16 material0, u16 material1, u32 feature0,
                         u32 feature1);  // inline (Joint.cpp)

  udword mNumPoints;          // points written since reset
  udword mPairCountIndex;     // stream index of the pair count
  udword mPatchCountIndex;    // stream index of the current pair's flags / patch count
  udword mPointCountIndex;    // stream index of the current patch's point count
  Shape* mShape0;     // the current pair
  Shape* mShape1;
  NxVec3 mLastNormal;         // the current patch's normal; all bits set: none
  udword mPairFlags;          // the SDK's NxShapePairStreamFlags: 1 materials, 4 feature indices (shape flag 0x20), 0x80 point forces
  IceCore::Container mStream;
};

#endif
