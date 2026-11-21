// NxMat34: a rotation and a translation (the SDK's NxMat34).
#ifndef PHYSX_NXMAT34_H
#define PHYSX_NXMAT34_H

#include "physx/NxMat33.h"
#include "physx/NxVec3.h"

class NxMat34 {
public:
    NxMat34() {}
    ~NxMat34() {} // the SDK's
    NxMat34(const NxMat33& rot, const NxVec3& trans)
        : rotation(rot), translation(trans)
    {
    }
    NxMat34(bool init); // the identity when init

    bool getInverseRT(NxMat34& dest) const;  // the inverse of a rotation and translation
    NxVec3 operator*(const NxVec3& v) const; // rotation and translation
    NxVec3 transform(const NxVec3& v) const; // the same, the SDK's inline (NxMatInline.h)
    void multiplyInverseRTRight(const NxMat34& left, const NxMat34& right); // left * right^-1 (NxMatInline.h)
    void multiply(const NxMat34& left, const NxMat34& right);              // left * right (NxMatInline.h)
    void multiply(const NxVec3& src, NxVec3& dst) const;                     // dst = M * src + t (NxMatInline.h)
    void multiplyByInverseRT(const NxVec3& src, NxVec3& dst) const;          // dst = M^T (src - t) (NxMatInline.h)

  NxMat33 rotation;
  NxVec3 translation;
};

// Actor.cpp: the product of two poses, a * b
extern "C" NxMat34 PxMultiplyMat34(const NxMat34& a, const NxMat34& b);

#endif
