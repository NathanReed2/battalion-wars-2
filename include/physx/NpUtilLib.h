// NpUtilLib: the utility-library implementation. It has no members: the object is its table pointer.
#ifndef PHYSX_NPUTILLIB_H
#define PHYSX_NPUTILLIB_H

#include "physx/NxUtilLibInterface.h"

class NpUtilLib : public NxUtilLibInterface {
public:
    NpUtilLib() {}
    ~NpUtilLib() {}
    virtual bool NxBoxContainsPoint(NpBox*, NxVec3*);
    virtual void NxCreateBox(NpBox*, NxBounds3*, NxMat34*);
    virtual bool NxComputeBoxPlanes(NpBox*, NpPlane*);
    virtual bool NxComputeBoxPoints(NpBox*, NxVec3*);
    virtual bool NxComputeBoxVertexNormals(NpBox*, NxVec3*);
    virtual u32* NxGetBoxEdges();
    virtual s32* NxGetBoxEdgesAxes();
    virtual u32* NxGetBoxTriangles();
    virtual NxVec3* NxGetBoxLocalEdgeNormals();
    virtual void NxComputeBoxWorldEdgeNormal(NpBox*, u32, NxVec3*);
    virtual void NxComputeCapsuleAroundBox(NpBox*, NpCapsule*);
    virtual bool NxIsBoxAInsideBoxB(NpBox*, NpBox*);
    virtual u32* NxGetBoxQuads();
    virtual u32* NxBoxVertexToQuad(u32);
    virtual void NxComputeBoxAroundCapsule(NpCapsule*, NpBox*);
    virtual void NxSetFPUPrecision24();
    virtual void NxSetFPUPrecision53();
    virtual void NxSetFPUPrecision64();
    virtual void NxSetFPURoundingChop();
    virtual void NxSetFPURoundingUp();
    virtual void NxSetFPURoundingDown();
    virtual void NxSetFPURoundingNear();
    virtual void NxSetFPUExceptions(int);
    virtual int NxIntChop(f32*);
    virtual int NxIntFloor(f32*);
    virtual int NxIntCeil(f32*);
    virtual f32 NxComputeDistanceSquared(NpRay*, NxVec3*, f32*);
    virtual f32 NxComputeSquareDistance(NpSegment*, NxVec3*, f32*);
    virtual u32 NxComputeSphere(NpSphere*, u32, NxVec3*);
    virtual bool NxFastComputeSphere(NpSphere*, u32, NxVec3*);
    virtual void NxMergeSpheres(NpSphere*, NpSphere*, NpSphere*);
    virtual void NxNormalToTangents(NxVec3*, NxVec3*, NxVec3*);
    virtual bool NxDiagonalizeInertiaTensor(NxMat33*, NxVec3*, NxMat33*);
    virtual void NxFindRotationMatrix(NxVec3*, NxVec3*, NxMat33*);
    virtual void NxComputeBounds(NxVec3*, NxVec3*, u32, NxVec3*);
    virtual u32 NxCrc32(void*, u32);
    virtual f32 NxComputeSphereMass(f32, f32);
    virtual f32 NxComputeSphereDensity(f32, f32);
    virtual f32 NxComputeBoxMass(NxVec3*, f32);
    virtual f32 NxComputeBoxDensity(NxVec3*, f32);
    virtual f32 NxComputeEllipsoidMass(NxVec3*, f32);
    virtual f32 NxComputeEllipsoidDensity(NxVec3*, f32);
    virtual f32 NxComputeCylinderMass(f32, f32, f32);
    virtual f32 NxComputeCylinderDensity(f32, f32, f32);
    virtual f32 NxComputeConeMass(f32, f32, f32);
    virtual f32 NxComputeConeDensity(f32, f32, f32);
    virtual void NxComputeBoxInertiaTensor(NxVec3*, f32, f32, f32, f32);
    virtual void NxComputeSphereInertiaTensor(NxVec3*, int, f32, f32);
    virtual void NxJointDesc_SetGlobalAnchor(NpJointDesc*, const NxVec3*);
    virtual void NxJointDesc_SetGlobalAxis(NpJointDesc*, const NxVec3*);
    virtual bool NxBoxBoxIntersect(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);
    virtual bool NxTriBoxIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*);
    virtual u32 NxSeparatingAxis(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);
    virtual void NxSegmentPlaneIntersect(NxVec3*, NxVec3*, NpPlane*, f32*, NxVec3*);
    virtual bool NxRayPlaneIntersect(NpRay*, NpPlane*, f32*, NxVec3*);
    virtual bool NxRaySphereIntersect(NxVec3*, NxVec3*, NxVec3*, f32*, NxVec3*, f32, f32);
    virtual bool NxSegmentBoxIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*);
    virtual bool NxRayAABBIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*);
    virtual u32 NxRayAABBIntersect2(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*, f32*);
    virtual bool NxSegmentOBBIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxMat33*);
    virtual bool NxSegmentAABBIntersect(int, NxVec3*, NxVec3*, NxVec3*);
    virtual bool NxRayOBBIntersect(NpRay*, NxVec3*, NxVec3*, NxMat33*);
    virtual u32 NxRayCapsuleIntersect(NxVec3*, NxVec3*, NpCapsule*, f32*);
    virtual bool NxRayTriIntersect(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*, f32*, f32*, f32*, bool);
    virtual bool NxSweptSpheresIntersect(NpSphere*, NxVec3*, NpSphere*, NxVec3*);
    virtual bool NxBuildSmoothNormals(u32, u32, NxVec3*, u32*, u16*, NxVec3*, int);
};

extern NpUtilLib gNpUtilLib;   // the utility library object

#endif
