// The functions of fxMath.cpp that other files call.
#ifndef GAME_FXMATH_H
#define GAME_FXMATH_H

#include "game/gtypes.h"

struct sSegment;

struct sMatrix;
struct sQuatInterp;
struct sQuaternion;

struct sVector4;

extern "C" {
void matrixBuildRightUpForward(sVector4* matrix, const sVector4* direction);
f32 mathAsinClamped(f32 x);
void matrixBuildUpForwardRight(sMatrix* matrix, const sVector4* direction);  // fills the three axis rows of a matrix looking along the direction
void matrixLayOnSurface(sVector4* matrix, const sVector4* normal);
void matrixMultiply(sMatrix* out, const sMatrix* a, const sMatrix* b);  // out = a * b
void quaternionInterpInit(const sQuaternion* from, const sQuaternion* to, sQuatInterp* interp);
void matrixBuildFrameKeepingUp(sMatrix* m, const sVector4* forward);
f32 segmentComputeClampedPointDistance(const sVector4* point, const sSegment* segment, f32* t);  // when the foot is outside, the distance to the nearer end point (t <= 0: the start)
f32 segmentComputeClampedPointDistanceSegmentFirst(const sSegment* segment, const sVector4* point, f32* t);
f32 segmentComputePointDistance(const sVector4* point, const sSegment* segment, f32* t);  // -1 when the foot is outside the segment, *t its position along it
f32 segmentComputePointDistanceSegmentFirst(const sSegment* segment, const sVector4* point, f32* t);
f32 segmentComputeSegmentDistance(const sSegment* a, const sSegment* b, f32* s, f32* t);
sQuaternion quaternionMultiply(const sQuaternion& a, const sQuaternion& b);
f32 mathCosine(f32 angle);
f32 mathSine(f32 angle);  // the engine's sine
f32 mathAcosClamped(f32 x);
void mathSinCos(f32* sinOut, f32* cosOut, f32 angle);
wchar_t* wideStringFromInteger(u64 value, wchar_t* out, u64 radix);
}

extern u32 gVariationRandomSeed;  // the random seed of the sound variations

extern "C" {
void quaternionInterpEvaluate(sQuaternion* out, sQuatInterp* __restrict interp, f32 t);
wchar_t* wideStrFromUnsigned(u32 value, wchar_t* out, u32 radix);  // fxMath
}

#endif
