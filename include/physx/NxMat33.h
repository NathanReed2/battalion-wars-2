// NxMat33: nine floats used as a 3x3 matrix, stored by rows (the SDK's NxMat33). A box's axes are its
// columns.
#ifndef PHYSX_NXMAT33_H
#define PHYSX_NXMAT33_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"

class NxQuat;

enum NxMatrixType {
    NX_ZERO_MATRIX,
    NX_IDENTITY_MATRIX
};

class NxMat33 {
public:
    NxMat33() {} // the SDK's default constructor (inline, no initialisation)
    NxMat33(NxMatrixType type); // NxMatInline.h
    ~NxMat33() {} // the SDK's
    NxMat33(const NxQuat& q); // NxQuatOps.h
    NxVec3 getColumn(int col) const; // the SDK's inline by value, out of line
    NxVec3 operator*(const NxVec3& v) const;
    void getColumn(int col, NxVec3& v) const; // the SDK's inline, out of line
    void id();                                       // the SDK's inlines (NxMatInline.h)
    void zero();
    void setColumn(int col, const NxVec3& v);
    const NxMat33& operator+=(const NxMat33& s);
    void setTransposed(const NxMat33& other);
    void multiply(const NxVec3& src, NxVec3& dst) const;
    void multiplyByTranspose(const NxVec3& src, NxVec3& dst) const;
    void multiply(const NxMat33& left, const NxMat33& right);
    void multiplyTransposeLeft(const NxMat33& left, const NxMat33& right);
    void multiplyTransposeRight(const NxMat33& left, const NxMat33& right);

  f32 m[3][3]; // [row][column]
};

// NxMat33(q)'s out-of-line copy
extern "C" NxMat33* __ct__7NxMat33FRC6NxQuat(NxMat33* self, const NxQuat& q);

#endif
