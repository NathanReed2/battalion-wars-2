// NxContactStreamIterator: the SDK's reader of a contact stream (NearPhasePairCache::addContact's format), inlined.
// The stream of this build has a material word per point (extData, pair flag 1) and no invalid-pair skipping;
// there is no start word.
#ifndef PHYSX_NXCONTACTSTREAMITERATOR_H
#define PHYSX_NXCONTACTSTREAMITERATOR_H

#include "physx/IceCore.h"
#include "physx/NxVec3.h"
#include "physx/px_types.h"

class NxShapeInterface;  // the shape interface (NxShape)

class NxContactStreamIterator {
public:
    NxContactStreamIterator(const udword* s)
    {
        stream = s;
        numPairsRemaining = numPairs = stream ? *stream++ : 0;
    }

    bool goNextPair()
    {
        while (numPairsRemaining--) {
            udword bin0 = *stream++;
            udword bin1 = *stream++;
            shapes[0] = (NxShapeInterface*)bin0;
            shapes[1] = (NxShapeInterface*)bin1;
            udword t = *stream++;
            numPatchesRemaining = numPatches = t & 0xFFFF;
            shapeFlags = t >> 16;
            return true;
        }
        return false;
    }

    bool goNextPatch()
    {
        if (numPatchesRemaining--) {
            patchNormal = (const NxVec3*)stream;
            stream += 3;
            numPointsRemaining = numPoints = *stream++;
            return true;
        }
        return false;
    }

    bool goNextPoint()
    {
        if (numPointsRemaining--) {
            point = (const NxVec3*)stream;
            stream += 3;
            udword binary = *stream++;
            udword is32bits = binary & 0x80000000;
            binary |= 0x80000000;  // the separation is never positive; the stream keeps the sign bit for is32bits
            separation = (f32&)binary;
            if (shapeFlags & 1) {
                extData = *stream++;
            } else {
                extData = 0xFFFFFFFF;
            }
            if (shapeFlags & 0x80) {
                pointNormalForce = (const f32*)stream++;
            } else {
                pointNormalForce = 0;
            }
            if (shapeFlags & 4) {
                if (is32bits) {
                    featureIndex0 = *stream++;
                    featureIndex1 = *stream++;
                } else {
                    featureIndex0 = *stream++;
                    featureIndex1 = featureIndex0 >> 16;
                    featureIndex0 &= 0xFFFF;
                }
            } else {
                featureIndex0 = 0xFFFFFFFF;
                featureIndex1 = 0xFFFFFFFF;
            }
            return true;
        }
        return false;
    }

    NxShapeInterface* getShape(udword shapeIndex) { return shapes[shapeIndex]; }
    u16 getShapeFlags() { return shapeFlags; }
    const NxVec3& getPatchNormal() { return *patchNormal; }
    udword getNumPoints() { return numPoints; }
    const NxVec3& getPoint() { return *point; }
    f32 getSeparation() { return separation; }
    udword getExtData() { return extData; }

  udword numPairs;
  NxShapeInterface* shapes[2];
  u16 shapeFlags;
  u16 numPatches;
  const NxVec3* patchNormal;
  udword numPoints;
  const NxVec3* point;
  f32 separation;
  udword featureIndex0;
  udword featureIndex1;
  udword extData;  // the point's material word (0xFFFFFFFF: none)
  udword numPairsRemaining;
  udword numPatchesRemaining;
  udword numPointsRemaining;
  const f32* pointNormalForce;
  const udword* stream;
};

#endif
