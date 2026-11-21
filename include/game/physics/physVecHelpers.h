// Vector helpers and the track command block shared by the physics handle files
#ifndef GAME_PHYSICS_PHYSVECHELPERS_H
#define GAME_PHYSICS_PHYSVECHELPERS_H

#include "game/physics/cPhysHandle.h"

// destructor of the record: resets it
inline sShapeUserData::~sShapeUserData() {
    mKind = 0;
    mpOwner = 0;
    mFriction = 0.0f;
    mMaterial = 0;
    mGroup = 0;
    mFlags = 0;
    mIndex = 0;
    mSlipRatio = 1.0f;
}

// A vector scaled, returned by value
inline sVector3 scaled(const sVector3& v, f32 factor) {
    sVector3 result;
    result.x = v.x * factor;
    result.y = v.y * factor;
    result.z = v.z * factor;
    return result;
}

// a - b, returned by value
inline sVector3 sub3(const sVector3& a, const sVector3& b) {
    sVector3 result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    result.z = a.z - b.z;
    return result;
}

// d = s with s passed by value
inline void assign3(sVector3& d, sVector3 s) {
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
}

// a component read through a reference
static inline f32 componentOf(const f32& c) { return c; }

// a + b with b passed by value
inline void addTo(sVector3& a, sVector3 b) {
    a.x = a.x + b.x;
    a.y = a.y + b.y;
    a.z = a.z + b.z;
}

// v * s in place
inline void scaleBy(sVector3& v, f32 s) {
    v.x = v.x * s;
    v.y = v.y * s;
    v.z = v.z * s;
}

// half of v by `*=`
inline f32 halved(f32 v) {
    v *= 0.5f;
    return v;
}

// the translation row of a container entry's matrix
static inline void copyRow(f32* row, const sVector4* v) {
    psCopyVec4(row, v);
}
static inline void setTranslation(f32* matrix, const sVector4& translation) {
    copyRow(&matrix[12], &translation);
}

// the paired-single helpers
static inline void scaleInPlace(sVector4& v, f32 k) {
    psScaleVec4PairsInPlace(v, k);
}

// The track command block of the vehicle controller
struct sTrackCommand {
  f32 mTrackSpeedA;
  u8 pad_04[4];
  f32 mWheelAngle;                      // its tangent is taken
  f32 mTargetSpeedA;
  f32 mTargetSpeedB;
  u8 pad_14[0xC];
  u8 mHasSteering;
};

#endif
