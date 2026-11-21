// The utility library interface (NxUtilLib): one static object; each member forwards its arguments to the
// free function that implements it. The non-virtual destructor is registered by the static initialiser, so the
// interface declares none.
#ifndef PHYSX_NXUTILLIBINTERFACE_H
#define PHYSX_NXUTILLIBINTERFACE_H

#include "physx/px_types.h"

class NxVec3;
class NxMat33;
class NxMat34;
class NxBounds3;
class NpJointDesc;    // joint descriptor
// geometric value types
class NpBox;   // oriented box
class NpPlane;   // plane
class NpCapsule;   // capsule
class NpRay;   // ray
class NpSegment;   // segment
class NpSphere;   // sphere

class NxUtilLibInterface {
public:
    virtual bool NxBoxContainsPoint(NpBox*, NxVec3*) = 0;
    virtual void NxCreateBox(NpBox*, NxBounds3*, NxMat34*) = 0;
    virtual bool NxComputeBoxPlanes(NpBox*, NpPlane*) = 0;
    virtual bool NxComputeBoxPoints(NpBox*, NxVec3*) = 0;
    virtual bool NxComputeBoxVertexNormals(NpBox*, NxVec3*) = 0;
    virtual u32* NxGetBoxEdges() = 0;
    virtual s32* NxGetBoxEdgesAxes() = 0;
    virtual u32* NxGetBoxTriangles() = 0;
    virtual NxVec3* NxGetBoxLocalEdgeNormals() = 0;
    virtual void NxComputeBoxWorldEdgeNormal(NpBox*, u32, NxVec3*) = 0;
    virtual void NxComputeCapsuleAroundBox(NpBox*, NpCapsule*) = 0;
    virtual bool NxIsBoxAInsideBoxB(NpBox*, NpBox*) = 0;
    virtual u32* NxGetBoxQuads() = 0;
    virtual u32* NxBoxVertexToQuad(u32) = 0;
    virtual void NxComputeBoxAroundCapsule(NpCapsule*, NpBox*) = 0;
    virtual void NxSetFPUPrecision24() = 0;
    virtual void NxSetFPUPrecision53() = 0;
    virtual void NxSetFPUPrecision64() = 0;
    virtual void NxSetFPURoundingChop() = 0;
    virtual void NxSetFPURoundingUp() = 0;
    virtual void NxSetFPURoundingDown() = 0;
    virtual void NxSetFPURoundingNear() = 0;
    virtual void NxSetFPUExceptions(int) = 0;
    virtual int NxIntChop(f32*) = 0;
    virtual int NxIntFloor(f32*) = 0;
    virtual int NxIntCeil(f32*) = 0;
    virtual f32 NxComputeDistanceSquared(NpRay*, NxVec3*, f32*) = 0;
    virtual f32 NxComputeSquareDistance(NpSegment*, NxVec3*, f32*) = 0;
    virtual u32 NxComputeSphere(NpSphere*, u32, NxVec3*) = 0;   // returns 0, 1 or 2
    virtual bool NxFastComputeSphere(NpSphere*, u32, NxVec3*) = 0;
    virtual void NxMergeSpheres(NpSphere*, NpSphere*, NpSphere*) = 0;
    virtual void NxNormalToTangents(NxVec3*, NxVec3*, NxVec3*) = 0;
    virtual bool NxDiagonalizeInertiaTensor(NxMat33*, NxVec3*, NxMat33*) = 0;
    virtual void NxFindRotationMatrix(NxVec3*, NxVec3*, NxMat33*) = 0;
    virtual void NxComputeBounds(NxVec3*, NxVec3*, u32, NxVec3*) = 0;
    virtual u32 NxCrc32(void*, u32) = 0;
    virtual f32 NxComputeSphereMass(f32, f32) = 0;
    virtual f32 NxComputeSphereDensity(f32, f32) = 0;
    virtual f32 NxComputeBoxMass(NxVec3*, f32) = 0;
    virtual f32 NxComputeBoxDensity(NxVec3*, f32) = 0;
    virtual f32 NxComputeEllipsoidMass(NxVec3*, f32) = 0;
    virtual f32 NxComputeEllipsoidDensity(NxVec3*, f32) = 0;
    virtual f32 NxComputeCylinderMass(f32, f32, f32) = 0;
    virtual f32 NxComputeCylinderDensity(f32, f32, f32) = 0;
    virtual f32 NxComputeConeMass(f32, f32, f32) = 0;
    virtual f32 NxComputeConeDensity(f32, f32, f32) = 0;
    virtual void NxComputeBoxInertiaTensor(NxVec3*, f32, f32, f32, f32) = 0;
    virtual void NxComputeSphereInertiaTensor(NxVec3*, int, f32, f32) = 0;
    virtual void NxJointDesc_SetGlobalAnchor(NpJointDesc*, const NxVec3*) = 0;
    virtual void NxJointDesc_SetGlobalAxis(NpJointDesc*, const NxVec3*) = 0;
    virtual bool NxBoxBoxIntersect(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int) = 0;
    virtual bool NxTriBoxIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*) = 0;
    virtual u32 NxSeparatingAxis(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int) = 0;
    virtual void NxSegmentPlaneIntersect(NxVec3*, NxVec3*, NpPlane*, f32*, NxVec3*) = 0;
    virtual bool NxRayPlaneIntersect(NpRay*, NpPlane*, f32*, NxVec3*) = 0;
    virtual bool NxRaySphereIntersect(NxVec3*, NxVec3*, NxVec3*, f32*, NxVec3*, f32, f32) = 0;
    virtual bool NxSegmentBoxIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*) = 0;
    virtual bool NxRayAABBIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*) = 0;
    virtual u32 NxRayAABBIntersect2(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*, f32*) = 0;
    virtual bool NxSegmentOBBIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxMat33*) = 0;
    virtual bool NxSegmentAABBIntersect(int, NxVec3*, NxVec3*, NxVec3*) = 0;
    virtual bool NxRayOBBIntersect(NpRay*, NxVec3*, NxVec3*, NxMat33*) = 0;
    virtual u32 NxRayCapsuleIntersect(NxVec3*, NxVec3*, NpCapsule*, f32*) = 0;   // returns 0, 1 or 2
    virtual bool NxSweptSpheresIntersect(NpSphere*, NxVec3*, NpSphere*, NxVec3*) = 0;
    virtual bool NxRayTriIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*, f32*, f32*, f32*, bool) = 0;
    virtual bool NxBuildSmoothNormals(u32, u32, NxVec3*, u32*, u16*, NxVec3*, int) = 0;
};

#endif
