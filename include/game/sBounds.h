// A box given by two corners.
#ifndef GAME_SBOUNDS_H
#define GAME_SBOUNDS_H

#include "game/sVector4.h"

struct sVector3;

struct sMatrix;

struct sSegment;

struct sCapsule;
struct sSphere;
struct sVector4;

struct sBounds {
    sVector4 mMin;
    sVector4 mMax;
};

extern "C" {
bool capsuleIntersectSphere(sCapsule* capsule, const sSphere* sphere, sVector4* point);  // as collision_calls.h
f32 boundsComputeSegmentDistance(const sBounds* box, const sSegment* segment, sVector4* hit, sVector4* nearest);
f32 segmentsClosestDistanceSq(const sVector4* origin0, const sVector4* dir0, const sVector4* origin1, const sVector4* dir1, f32* s, f32* t);
void boundsMarkFace(u32 face, u8* faces, u8* edges, u8* corners);
int boundsFindFaceTowardDirection(const sBounds* box, const sVector4* direction);
void byteSwapU16Array(void* data, u32 count);
void byteSwapU64Array(void* data, u32 count);
bool boundsFindSegmentHit(const sBounds* box, const sSegment* segment, sVector4* hit);  // segment against a box
bool boundsIntersectSegmentThroughInverse(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit);  // segment against a placed box
bool boundsIsPointInside(const sBounds* box, const sVector3* point);
f32 boundsComputeXZHalfDiagonalScaled(const sBounds* box);
u32 boundsGetOutcode(const sBounds* box, const sVector3* point);  // bit pair per axis (below the minimum, above the maximum)
void boundsGetHighestCornerThroughMatrix(const sVector4* box, const sVector4* matrix, sVector4* out);  // (box min and max, matrix rows)
void boundsGetLowestCornerThroughMatrix(const sVector4* box, const sVector4* matrix, sVector4* out);  // (box min and max, matrix rows)
void boundsGrowOverPoints(sBounds* box, const sVector3* points, int count);
void boundsGrowOverVector4Points(sBounds* box, const sVector4* points, int count);
void boundsMarkFacesExcept(u32 face, u8* faces, u8* pairFlags, u8* corners);
void boundsSetFromPoints(sBounds* box, const sVector3* points, int count);
void boundsSetFromVector4Points(sBounds* box, const sVector4* points, int count);
bool boundsAreBoxesIntersecting(const sBounds* boxA, const sMatrix* matrixA, const sBounds* boxB, const sMatrix* matrixB);
bool boundsAreBoxesIntersectingThroughMatrix(const sBounds* box, const sBounds* other, const sMatrix* matrix);  // (box, other, matrix) the box (world) meets the other box placed by the matrix
bool boundsIntersectBoxesByEdges(const sBounds* boxB, const sMatrix* matrixB, const sBounds* boxA, const sMatrix* matrixA, sVector4* point);
bool boundsIntersectSegment(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit);  // the segment is in the world, the hit in the box's frame
bool boundsIntersectSphere(const sBounds* box, const sSphere* sphere, sVector4* nearest);  // the sphere is in the box's frame
bool boundsIsSegmentWithinToleranceThroughMatrix(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit, f32 tolerance);  // the same with a hit tolerance: a hit when distance <= tolerance
bool capsuleIntersectBounds(const sCapsule* __restrict capsule, const sBounds* box, const sMatrix* matrix, sVector4* point, sVector4* normal);
bool capsuleIntersectCapsule(sCapsule* a, const sCapsule* b, sVector4* point, sVector4* normal);
bool capsuleIntersectSegment(const sCapsule* __restrict capsule, const sSegment* segment, sVector4* hit);
void byteSwapU32Array(void* data, u32 count);
bool capsuleIntersectSegmentThroughMatrix(const sCapsule* capsule, const sSegment* segment, const sMatrix* __restrict matrix, sVector4* point);
}

#endif
