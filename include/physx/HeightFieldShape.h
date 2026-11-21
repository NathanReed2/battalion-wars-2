// The height field shape, derived from the shape base.
#ifndef PHYSX_HEIGHTFIELDSHAPE_H
#define PHYSX_HEIGHTFIELDSHAPE_H

#include "physx/px_types.h"
#include "physx/Shape.h"

// The ray cast's walk state: the last point the walk tested and its distance above the surface,
// and the hit once a cell edge crosses the surface.
struct RayCastCallback {
    RayCastCallback();

  f32 mDist;      // height above the surface at mPoint
  NxVec3 mPoint;
  NxVec3 mHit;
  u32 mTriangle;  // 2 * vertex + triangle of the cell, 0xFFFFFFFF = none
  u16 mMaterial;
  bool mFound;
};

class NearPhasePairCache;

// The contact walk's state: the segment's
// direction, the other shape and the pair cache the contacts go to.
struct ContactTraceLineCallback {
    ContactTraceLineCallback(const NxVec3& direction, Shape* shape, NearPhasePairCache* cache)
    {
        mDirection = direction;
        mShape = shape;
        mCache = cache;
    }

  NxVec3 mDirection;
  Shape* mShape;
  NearPhasePairCache* mCache;
};

class HeightFieldShape : public Shape {
public:
    void traceSegment(const NxVec3& start, const NxVec3& end, RayCastCallback* trace);
    bool crossDiagonal2(int row, int col, RayCastCallback* trace, f32 a, f32 b, f32 y) const;
    bool crossDiagonal1(int row, int col, RayCastCallback* trace, f32 a, f32 b, f32 y) const;
    bool crossColumnLine(int row, int col, RayCastCallback* trace, f32 a, f32 y) const;
    bool crossRowLine(int row, int col, RayCastCallback* trace, f32 a, f32 y) const;
    u16 materialIndexHighBits() const { return mMaterialIndexHighBits; } // inline accessor
    inline f32 surfaceHeight(f32 h0, f32 h1, f32 a) const;
    inline bool contactEdge(const HeightField* field, ContactTraceLineCallback* trace, NxU32 edge, int row, int col, f32 a, f32 y,
                            f32 b, f32 height) const;
    inline bool crossEdge(const HeightField* field, RayCastCallback* trace, f32 dist, f32 x, f32 y, f32 z) const;
    NxVec3 samplePointToWorld(NxVec3 v);   // out of line
    NxVec3 samplePointToShape(const NxVec3& v);         // out of line
    NxVec3 sampleNormalToWorld(NxVec3 n);  // out of line
    NxVec3 getSmoothNormal(f32 x, f32 z);
    NxVec3 getVertexNormal(NxU32 vertexIndex) const;
    bool clipDirectionAtEdge(NxVec3& direction, NxU32 edgeIndex) const;
    bool clipDirectionAtVertex(NxVec3& direction, NxU32 vertexIndex);
    bool isBoundaryEdge(NxU32 edgeIndex);
    bool isBoundaryOrConvexEdge(NxU32 edgeIndex) const;
    bool isBoundaryOrConvexVertex(NxU32 vertexIndex);
    bool isOverField(f32 x, f32 z) const;                // inline only
    bool isOnField(f32 x, f32 z) const;                  // inline only (the test as a value)
    NxVec3 slopeToShape(const NxVec3& normal) const;     // inline only
    NxVec3 getTriangleNormalAt(f32 x, f32 z) const;      // inline only
    NxU32 getSolidTriangleAt(f32 x, f32 z);
    NxU32 getEdgeSolidTriangle(NxU32 edgeIndex);
    NxU32 getVertexSolidTriangle(NxU32 vertexIndex);
    f32 scaledHeight(NxU32 vertexIndex) const;                               // inline only
    void getEdge(NxU32 edgeIndex, NxVec3& origin, NxVec3& extent);
    NxVec3 getEdgeVector(NxU32 edgeIndex);
    NxU32 findClosestPointsOnCell(NxU32 row, NxU32 column, const NxVec3& point, NxVec3* points, NxU32* features,
                                  bool testEdges) const;
    f32 projectPointOnEdge(NxU32 edgeIndex, const NxVec3& point, NxVec3& closest);
    bool projectPointOnTriangle(NxU32 triangleIndex, const NxVec3& point, NxVec3& projection);
    void traceSegment(const NxVec3& start, const NxVec3& end, ContactTraceLineCallback* trace);
    bool crossDiagonal2(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 b, f32 y);
    bool crossDiagonal1(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 b, f32 y);
    bool crossColumnLine(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 y);
    bool crossRowLine(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 y);

    virtual void computeWorldSphere(NxSphere*);
    virtual bool raycast(NxRay*, f32, u32, void*, int);
    virtual bool checkOverlapSphere(const NxSphere*) const;
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(const NxBounds3*);
    virtual bool checkOverlapCapsule(const NxCapsule*) const;
    // getMeshFlags: the in-class inline
    virtual int getMeshFlags() const { return mMeshFlags; }
    virtual void setMeshFlags(NxU32);
    virtual int getTriangle(NxVec3*, NxVec3*, u32*, u32, int);
    virtual int overlapAABBTriangles(NxBounds3, u32, u32&, const u32*&) const;
    virtual HeightField* getNvHeightField();
    virtual HeightField* getConstNvHeightField();
    virtual void setHeightField(NvHeightField*);
    virtual int getHeightField();
    virtual f32 getHeightScale() const;
    virtual void setHeightScale(f32);
    virtual f32 getRowScale() const;
    virtual void setRowScale(f32);
    virtual f32 getColumnScale() const;
    virtual void setColumnScale(f32);
    virtual u16 getMaterialIndexHighBits() const;
    virtual void setMaterialIndexHighBits(u16);
    virtual u16 getHoleMaterial() const;
    virtual void setHoleMaterial(u16);
    virtual int isShapePointOnHeightField(f32, f32);
    virtual f32 getHeightAtShapePoint(f32, f32);
    virtual int getMaterialAtShapePoint(f32, f32);
    virtual NxVec3 getNormalAtShapePoint(f32, f32);
    virtual NxVec3 getSmoothNormalAtShapePoint(f32, f32);
    virtual ~HeightFieldShape();
    virtual void visualize();
    virtual void computeLocalBounds(NxBounds3*);
    virtual void computeWorldBounds(NxBounds3*);
    virtual void computeLocalSphere(NxSphere*);
    virtual Shape* getShape(); // returns this
    virtual void getConstShape(); // empty
    virtual void asShape(); // empty
    virtual int getShapeMeshFlags(); // getMeshFlags

  HeightField* mpHeightField; // set by setHeightField from the descriptor
  f32 mHeightScale;          // height scale
  f32 mRowScale;          // row scale
  f32 mColumnScale;          // column scale
  u16 mMaterialIndexHighBits;
  u16 mHoleMaterial;
  int mMeshFlags;          // mesh flags
  f32 mInvRowScale;          // 1 / row scale
  f32 mInvColumnScale;          // 1 / column scale
  f32 mInvHeightScale;          // 1 / height scale
};

#endif
