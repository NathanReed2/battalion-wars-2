// BoxShape: the core box shape (Articulation.cpp), derived from the shape base and from the hull accessors
// (8 vertices, 6 faces, 12 edges).
#ifndef PHYSX_BOXSHAPE_H
#define PHYSX_BOXSHAPE_H

#include "physx/px_types.h"
#include "physx/Shape.h"
#include "physx/NxMat33.h"
#include "physx/IceMaths.h"

// A face of the box's hull (ICE's HullPolygon); the constructor writes the index pointers and the plane.
class HullPolygon : public IceCore::Allocateable {
public:
    HullPolygon()
        : mNbVerts(0), mFlags(0), mVRef(0), mERef(0)
    {
    }

  u16 mNbVerts;
  u16 mFlags;
  const u8* mVRef;  // the face's vertex indices
  const u16* mERef; // the face's edge indices
  IceMaths::Plane mPlane; // the face plane
  f32 mMin;    // the smallest of the vertices' projections on the normal
  f32 mMax;    // the largest (from -FLT_MAX)
};

// The hull accessors of a box (8 vertices, 6 faces, 12 edges): ten virtuals.
class PolygonalHull {
public:
    virtual NxVec3* GetCenter() = 0;  // the address of a function-static zero vector
    virtual int GetNbVerts() = 0;  // the vertex count, 8
    virtual NxVec3* GetVerts() = 0;  // the vertices
    virtual int GetNbPolygons() = 0;  // the face count, 6
    virtual HullPolygon* GetPolygon(int) = 0;  // face i
    virtual int GetNbEdges() = 0;  // the edge count, 12
    virtual int SelectClosestPolygon(NxVec3*, NxMat33*) = 0;  // second pointer optional
    virtual NxVec3* SelectClosestEdge(NxVec3*, NxMat33*, u32*) = 0;  // third pointer optional
    virtual void ProjectHull(int, f32*, void*, NxVec3*, void*) = 0;  // the last is read as rows of four floats
    virtual void GetLocalBoundingSphere(NxSphere*) = 0;  // writes a zero centre and the length of the extents
};

class BoxShape : public Shape, public PolygonalHull {
public:
    BoxShape(const NvShapeDesc& desc, Scene* scene, unsigned int id);

    virtual void computeWorldSphere(NxSphere*);
    virtual bool raycast(NxRay*, f32, u32, void*, int);
    virtual bool checkOverlapSphere(NxSphere*);
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(NxBounds3*);
    virtual bool checkOverlapCapsule(NxCapsule*);
    virtual void setDimensions(NxVec3*);
    virtual NxVec3 getDimensions();
    virtual ~BoxShape();
    virtual void visualize();
    virtual void computeLocalBounds(NxBounds3*);
    virtual void computeWorldBounds(NxBounds3*);
    virtual void computeLocalSphere(NxSphere*);
    virtual NxVec3* GetCenter();  // the address of a function-static zero vector
    virtual int GetNbVerts();  // 8
    virtual NxVec3* GetVerts();  // the vertices
    virtual int GetNbPolygons();  // 6
    virtual HullPolygon* GetPolygon(int);  // face i
    virtual int GetNbEdges();  // 12
    virtual int GetEdgeDirections();  // 0
    virtual void* GetEdges8();  // address of gBoxShapeEdges8
    virtual void* GetEdgeToTriangles();  // address of gBoxShapeEdgeToTriangles
    virtual void* GetFacesByEdges16();  // address of gBoxShapeFacesByEdges16
    virtual int SelectClosestPolygon(NxVec3*, NxMat33*);  // second pointer optional
    virtual NxVec3* SelectClosestEdge(NxVec3*, NxMat33*, u32*);  // third pointer optional
    virtual void ProjectHull(int, f32*, void*, NxVec3*, void*);  // the last is read as rows of four floats
    virtual void GetLocalBoundingSphere(NxSphere*);  // writes a zero centre and the length of the extents
    virtual void getShape();  // empty
    virtual void getConstShape();  // empty
    virtual void asShape();  // empty

  NxVec3 mDimensions;           // box dimensions
  NxVec3 mVertices[8];        // vertices
  HullPolygon mPolygons[6]; // faces
};

#endif
