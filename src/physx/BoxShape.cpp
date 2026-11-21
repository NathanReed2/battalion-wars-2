// BoxShape.cpp: the box shape and the tire function description.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// sum with its components computed z, y, x and declared x, y, z
static inline void sumZyxDeclXyz(NxVec3& result, const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    z = a.z + b.z;
    y = a.y + b.y;
    x = a.x + b.x;
    assign(result, x, y, z);
}

// The box shape.

extern "C" bool ComputePoints__Q28IceMaths4AABBCFPQ28IceMaths5Point(const IceMaths::AABB* box, IceMaths::Point* pts); // OPC_TreeCollider: AABB::ComputePoints

// a face plane's normal . v
static inline f32 faceDot(const HullPolygon& face, const NxVec3& v)
{
    return face.mPlane.n.x * v.x + face.mPlane.n.y * v.y + face.mPlane.n.z * v.z;
}

// ICE's plane set in two steps: the normal, then the distance from a point on it
static inline void setFaceNormal(HullPolygon& face, const IceMaths::Point& n)
{
    face.mPlane.n.x = n.x;
    face.mPlane.n.y = n.y;
    face.mPlane.n.z = n.z;
}

static inline void setFaceDistance(HullPolygon& face, const IceMaths::Point& p)
{
    face.mPlane.d = -(face.mPlane.n | p);
}

extern "C" void* __dt__Q28IceMaths5PointFv(void* self, int flag);

typedef void* ctor_dtor_ptr;
extern "C" void __destroy_arr(void*, ctor_dtor_ptr, unsigned long, unsigned long);   // runtime/NMWException.h
extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // Joint: the shape base's destructor
extern "C" void __construct_array(void*, ctor_dtor_ptr, ctor_dtor_ptr, unsigned long, unsigned long); // runtime/NMWException.h

extern "C" Shape* __ct__5ShapeFRC11NvShapeDescP5SceneUi(void* self, const NvShapeDesc* desc,
                                                                         Scene* scene, u32 id); // Joint

extern "C" u32 PxRayAabbEntryPlane(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* entry, f32* dist); // FPU

static inline udword boxEntryPlane(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& entry, f32& distance)
{
    return PxRayAabbEntryPlane((f32*)&min.x, (f32*)&max.x, (f32*)&origin.x, (f32*)&dir.x, &entry.x, &distance);
}

extern "C" bool PxBoxBoxOverlap(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule);

// the address of a function-local static zero vector. The static's class is ICE's Point, whose
// destructor is out of line; IceMaths.h's Point has none, so the guard, the vector and its
// destructor record and the registration are written out
extern "C" void __register_global_object(void* object, void* destructor, void* registration);
// the static vector: plain storage, as the constructor is expanded below
struct sStaticPoint {
    f32 x, y, z;
};
extern "C" sStaticPoint sBoxShapeZeroCenter;

extern "C" void shapeSetGroupNonvirtual(Shape* self);

// the SDK's defaults (NxWheelShapeDesc.h's NxTireFunctionDesc); its table
// follows the five floats (the floats are a base's); the constructor sets the defaults
struct NxTireFunctionDescData {
  f32 extremumSlip;
  f32 extremumValue;
  f32 asymptoteSlip;
  f32 asymptoteValue;
  f32 stiffnessFactor;
};

class NxTireFunctionDesc : public NxTireFunctionDescData {
public:
    NxTireFunctionDesc() { setToDefault(); }
    virtual void setToDefault();
    virtual bool isValid() const;
};

#ifndef SIGN_BITMASK
#define SIGN_BITMASK 0x80000000 // ICE's IceTypes.h
#endif

// The box-box contact routine's 3x3, row major
class ROT {
public:
    ROT() {}
    // member by member
    ROT& operator=(const ROT& o)
    {
        m[0][0] = o.m[0][0];
        m[0][1] = o.m[0][1];
        m[0][2] = o.m[0][2];
        m[1][0] = o.m[1][0];
        m[1][1] = o.m[1][1];
        m[1][2] = o.m[1][2];
        m[2][0] = o.m[2][0];
        m[2][1] = o.m[2][1];
        m[2][2] = o.m[2][2];
        return *this;
    }
    ROT(f32 m00, f32 m01, f32 m02, f32 m10, f32 m11, f32 m12, f32 m20, f32 m21, f32 m22)
    {
        m[0][0] = m00;
        m[0][1] = m01;
        m[0][2] = m02;
        m[1][0] = m10;
        m[1][1] = m11;
        m[1][2] = m12;
        m[2][0] = m20;
        m[2][1] = m21;
        m[2][2] = m22;
    }

    // the rows
    ROT(const IceMaths::Point& r0, const IceMaths::Point& r1, const IceMaths::Point& r2)
    {
        m[0][0] = r0.x;
        m[0][1] = r0.y;
        m[0][2] = r0.z;
        m[1][0] = r1.x;
        m[1][1] = r1.y;
        m[1][2] = r1.z;
        m[2][0] = r2.x;
        m[2][1] = r2.y;
        m[2][2] = r2.z;
    }

  f32 m[3][3];
};

// R times v (each row of R against v)
static inline IceMaths::PointValue operator*(const ROT& R, const IceMaths::PointValue& v)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[0][1] + v.z * R.m[0][2],
                                v.x * R.m[1][0] + v.y * R.m[1][1] + v.z * R.m[1][2],
                                v.x * R.m[2][0] + v.y * R.m[2][1] + v.z * R.m[2][2]);
}

// v times R (each column of R against v)
static inline IceMaths::PointValue operator*(const IceMaths::Point& v, const ROT& R)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[1][0] + v.z * R.m[2][0],
                                v.x * R.m[0][1] + v.y * R.m[1][1] + v.z * R.m[2][1],
                                v.x * R.m[0][2] + v.y * R.m[1][2] + v.z * R.m[2][2]);
}

// IceMaths::OBB's destructor

// ---- the compound shape's methods ----

extern "C" void poseChangeNotify__5ShapeFb(Shape* self, int flag);                        // Joint
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* pose, int flag);   // Joint
extern "C" void setActorPublicFlags__5ShapeFUi(Shape* self, int flags);    // Joint
extern "C" void setActorGroup__5ShapeFUs(Shape* self, u16 group);          // Joint
extern "C" int getCCDSkeleton__5ShapeCFv(const Shape* self);               // Joint

// ---- the box shape's polygon interface thunks, the capsule shape's members, the compound shape's count ----

extern "C" NxVec3* GetCenter__8BoxShapeCFv(BoxShape* self); // above

// the box shape's polygon interface forwarding to the box
static inline BoxShape* boxOfPolygons(u8* base)
{
    return (BoxShape*)(base - 0x128);
}
extern "C" void shapeRelease();
extern "C" void shapeGetShape2ActorP();
extern "C" void shapeGetShape2ActorQ();
extern "C" void shapeSetShape2ActorP();
extern "C" void shapeSetShape2ActorQ();
extern "C" void shapeSetShape2ActorPQ();
extern "C" void getNvBody__5ShapeCFv();
extern "C" void setCCDSkeleton__5ShapeFP13NvCCDSkeleton();
extern "C" void setMaterial__5ShapeFUs();
extern "C" void setSkinWidth__5ShapeFf();

extern "C" void createHullData__8BoxShapeFv(BoxShape* self);
extern "C" HullPolygon* __dt__11HullPolygonFv(HullPolygon* self, int flag); // HullPolygon's implicit destructor
extern "C" BoxShape* __dt__8BoxShapeFv(BoxShape* self, int flag);
extern "C" void setDimensions__8BoxShapeFRC6NxVec3(BoxShape* self, const NxVec3* dimensions);
extern "C" void computeWorldBounds__8BoxShapeCFR9NxBounds3(const BoxShape* self, NxBounds3& bounds);
extern "C" void computeWorldSphere__8BoxShapeCFR8NxSphere(BoxShape* self, NxSphere* sphere);
extern "C" void computeLocalSphere__8BoxShapeCFR8NxSphere(BoxShape* self, NxSphere* sphere);
extern "C" void computeLocalBounds__8BoxShapeCFR9NxBounds3(BoxShape* self, NxBounds3* bounds);
extern "C" void visualize__8BoxShapeCFRQ212NxFoundation15DebugRenderable(BoxShape*);
extern "C" void vertex2World__8BoxShapeCFiiiR6NxVec3(const BoxShape* self, int sx, int sy, int sz, NxVec3* out);
extern "C" bool raycast__8BoxShapeCFRC5NxRayfUiR12NxRaycastHitb(BoxShape* self, const NxRay* worldRay, u32 hintFlags, NxRaycastHit* hit, int, f32 maxDist);
extern "C" bool checkOverlapSphere__8BoxShapeCFRC8NxSphere(BoxShape* self, const NxSphere* sphere);
extern "C" bool checkOverlapOBB__8BoxShapeCFRC5NxBox(BoxShape* self, NxBox& box);
extern "C" bool checkOverlapAABB__8BoxShapeCFRC9NxBounds3(BoxShape* self, const NxBounds3* bounds);
extern "C" bool checkOverlapCapsule__8BoxShapeCFRC9NxCapsule(BoxShape* self, const NxCapsule* capsule);
extern "C" NxVec3* GetCenter__8BoxShapeCFv(BoxShape* self);
extern "C" int boxShapeGetNbVerts(BoxShape*);
extern "C" NxVec3* GetVerts__8BoxShapeCFv(BoxShape* self);
extern "C" void* GetEdgeNormals__8BoxShapeCFv(BoxShape*);
extern "C" NxVec3 __ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point(const NxMat33* m, const NxVec3& v);
extern "C" int GetNbPolygons__8BoxShapeCFv(BoxShape*);
extern "C" HullPolygon* GetPolygon__8BoxShapeCFUi(BoxShape* self, u32 i);
extern "C" int boxShapeGetEdgeDirections(BoxShape*);
extern "C" int boxShapeGetNbEdges(BoxShape*);
extern "C" void* GetEdges8__8BoxShapeCFv(BoxShape*);
extern "C" void* GetEdgeToTriangles__8BoxShapeCFv(BoxShape*);
extern "C" void* GetFacesByEdges16__8BoxShapeCFv(BoxShape*);
extern "C" void GetLocalBoundingSphere__8BoxShapeCFR8NxSphere(BoxShape* self, NxSphere* sphere);
extern "C" void shapeUnmapPageInstance(void*);
extern "C" void shapeMoveToCompound(void*);
extern "C" void shapeSetHoleMaterial(void*);
extern "C" void shapeSetMaterialIndexHighBits(void*);
extern "C" void shapeSetColumnScale(void*);
extern "C" void shapeSetRowScale(void*);
extern "C" void shapeSetHeightScale(void*);
extern "C" void shapeSetHeightField(void*);
extern "C" void shapeSetScale(void*);
extern "C" void shapeSetMeshFlags(void*);
extern "C" void shapeSetTriangleMesh(void*);
extern "C" void shapeSetConvexMesh(void*);
extern "C" void shapeSetWheelAxleSpeed(void*);
extern "C" void shapeSetWheelLngImpulse(void*);
extern "C" void shapeSetWheelLateralTireForceFunction(void*);
extern "C" void shapeSetWheelLongitudalTireForceFunction(void*);
extern "C" void shapeSetWheelSuspension(void*);
extern "C" void shapeSetWheelSteerAngle(void*);
extern "C" void shapeSetWheelBrakeTorque(void*);
extern "C" void shapeSetWheelMotorTorque(void*);
extern "C" void shapeSetWheelFlags(void*);
extern "C" void shapeSetWheelInverseMass(void*);
extern "C" void shapeSetWheelSuspensionTravel(void*);
extern "C" void shapeSetWheelRadius(void*);
extern "C" void shapeSetPlaneEquation(void*);
extern "C" void shapeGetPlaneEquation(void*);
extern "C" void shapeGetWorldCapsule(void*);
extern "C" void shapeSetCapsuleFlags(void*);
extern "C" void shapeSetHeight(void*);
extern "C" void shapeSetRadius(void*);
extern "C" void __opR5Shape__8BoxShapeFv(void*);
extern "C" void getShape__8BoxShapeFv(void*);
extern "C" void getShape__8BoxShapeCFv(void*);
extern "C" int shapeIsPageInstanceMapped(void*);
extern "C" int shapeMapPageInstance(void*);
extern "C" int shapeGetNbShapes(void*);
extern "C" int shapeGetNvShapesConst(void*);
extern "C" int shapeGetNvShapes(void*);
extern "C" int shapeGetMaterialAtShapePoint(void*);
extern "C" int shapeIsShapePointOnHeightField(void*);
extern "C" int shapeGetHoleMaterial(void*);
extern "C" int shapeGetMaterialIndexHighBits(void*);
extern "C" int shapeGetHeightField(void*);
extern "C" int shapeGetNvHeightField(void*);
extern "C" int shapeGetNvHeightFieldConst(void*);
extern "C" int shapeOverlapAABBTrianglesAsync(void*);
extern "C" int shapeOverlapAABBTriangles(void*);
extern "C" int shapeGetTriangle(void*);
extern "C" int shapeGetMeshFlags(void*);
extern "C" int shapeGetTriangleMesh(void*);
extern "C" int shapeGetNvTriangleMesh(void*);
extern "C" int shapeGetNvTriangleMeshConst(void*);
extern "C" int shapeGetConvexMesh(void*);
extern "C" int shapeGetNvConvexMesh(void*);
extern "C" int shapeGetNvConvexMeshConst(void*);
extern "C" int shapeGetContact(void*);
extern "C" int shapeGetWheelFlags(void*);
extern "C" int shapeGetCapsuleFlags(void*);
extern "C" f32 shapeGetHeightAtShapePoint(void*);
extern "C" f32 shapeGetColumnScale(void*);
extern "C" f32 shapeGetRowScale(void*);
extern "C" f32 shapeGetHeightScale(void*);
extern "C" f32 shapeGetScale(void*);
extern "C" f32 shapeGetWheelAxleSpeed(void*);
extern "C" f32 shapeGetWheelLngImpulse(void*);
extern "C" f32 shapeGetWheelSteerAngle(void*);
extern "C" f32 shapeGetWheelBrakeTorque(void*);
extern "C" f32 shapeGetWheelMotorTorque(void*);
extern "C" f32 shapeGetWheelInverseMass(void*);
extern "C" f32 shapeGetWheelSuspensionTravel(void*);
extern "C" f32 shapeGetWheelRadius(void*);
extern "C" f32 shapeGetHeight(void*);
extern "C" f32 shapeGetRadius(void*);
extern "C" void shapeGetSmoothNormalAtShapePoint(NxVec3* v);
extern "C" void shapeGetNormalAtShapePoint(NxVec3* v);
extern "C" void shapeGetWheelSuspension(NxVec3* v);
extern "C" const NxMat34* getPreviousAbsPose__5ShapeCFv(const Shape* self);
extern "C" const NxMat34* getAbsPose__5ShapeCFv(const Shape* self);
extern "C" bool isTrigger__5ShapeCFv(const Shape* self);
extern "C" u32 getFlags__5ShapeCFv(const Shape* self);
extern "C" int getActorPublicFlags__5ShapeCFv(const Shape* self);
extern "C" void getGroupsMask__5ShapeCFv(NxGroupsMask* mask, Shape* self);
extern "C" u16 shapeGetGroup(const Shape* self);
extern "C" u16 getCollisionGroup__5ShapeCFv(const Shape* self);
extern "C" f32 getSkinWidth__5ShapeCFv(const Shape* self);
extern "C" u16 getMaterial__5ShapeCFv(const Shape* self);
extern "C" bool getFlag__5ShapeCF11NxShapeFlag(const Shape* self, u32 flag);
extern "C" int getType__5ShapeCFv(const Shape* self);
extern "C" int shapeGetID(const Shape* self);
extern "C" int getNxShape__5ShapeFv(Shape* self);
extern "C" int shapeGetNpShape(Shape* self);
extern "C" void setFlags__5ShapeFUi(Shape* self, u32 flags);
extern "C" void setGroupsMask__5ShapeFRC12NxGroupsMask(Shape* self, const NxGroupsMask& mask);
extern "C" void shapeSetGroup(Shape* self);
extern "C" int* getNxShapes__5ShapeFv(Shape* self);
extern "C" int shapeGetNxActor(Shape* self);
extern "C" NxVec3 getBoxDimensions__8BoxShapeCFv(BoxShape* self);
extern "C" NxTireFunctionDesc shapeGetWheelLateralTireForceFunction(const Shape* self);
extern "C" NxTireFunctionDesc shapeGetWheelLongitudalTireForceFunction(const Shape* self);
extern "C" void getWorldBounds__5ShapeCFR9NxBounds3(Shape* self, NxBounds3* bounds);
extern "C" int SelectClosestPolygon__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4(BoxShape* self, const NxVec3* dir, const IceMaths::Matrix4x4* world);
extern "C" void ProjectHull__8BoxShapeCFR13NPhaseContextRfRfRCQ28IceMaths5PointRCQ28IceMaths9Matrix4x4(BoxShape* self, int, f32* min, f32* max, const IceMaths::Point* dir, const IceMaths::Matrix4x4* world);
extern "C" int SelectClosestEdge__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4PUi(BoxShape* self, const NxVec3* dir, const IceMaths::Matrix4x4* world, u32* edgeFlag);
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule);
ROT operator/(const ROT& a, const ROT& b);
extern "C" void boxHullGetLocalBoundingSphere(u8* base, NxSphere* sphere);
extern "C" void boxHullProjectHull(u8* base, int a, f32* min, f32* max, const IceMaths::Point* dir, const IceMaths::Matrix4x4* world);
extern "C" int boxHullSelectClosestEdge(u8* base, const NxVec3* dir, const IceMaths::Matrix4x4* world, u32* edgeFlag);
extern "C" int boxHullSelectClosestPolygon(u8* base, const NxVec3* dir, const IceMaths::Matrix4x4* world);
extern "C" int boxHullGetNbEdges(u8* base);
extern "C" HullPolygon* boxHullGetPolygon(u8* base, u32 i);
extern "C" int boxHullGetNbPolygons(u8* base);
extern "C" NxVec3* boxHullGetVerts(u8* base);
extern "C" int boxHullGetNbVerts(u8* base);
extern "C" NxVec3* boxHullGetCenter(u8* base);

// The unit's tables
extern const u8 polygonData[6][4] = { // the box's faces: their vertex indices
    {0, 1, 2, 3}, {1, 5, 6, 2}, {5, 4, 7, 6}, {4, 0, 3, 7}, {3, 2, 6, 7}, {4, 5, 1, 0},
};
extern const u16 edgeData[6][4] = { // the box's faces: their edge indices
    {0, 1, 2, 3}, {1, 8, 5, 9}, {6, 7, 4, 5}, {11, 3, 10, 7}, {2, 9, 4, 10}, {6, 8, 0, 11},
};
extern "C" const void* __vt__8BoxShape[]; // the box shape's table

// the box's twelve edge normals
f32 gBoxShapeEdgeNormals[] = {
    0.0f, -0.70710677f, -0.70710677f,
    0.70710677f, 0.0f, -0.70710677f,
    0.0f, 0.70710677f, -0.70710677f,
    -0.70710677f, 0.0f, -0.70710677f,
    0.0f, 0.70710677f, 0.70710677f,
    0.70710677f, 0.0f, 0.70710677f,
    0.0f, -0.70710677f, 0.70710677f,
    -0.70710677f, 0.0f, 0.70710677f,
    0.70710677f, -0.70710677f, 0.0f,
    0.70710677f, 0.70710677f, 0.0f,
    -0.70710677f, 0.70710677f, 0.0f,
    -0.70710677f, -0.70710677f, 0.0f,
};
extern "C" s8 sBoxShapeZeroCenterGuard;       // the static's guard
extern "C" u8 sBoxShapeZeroCenterDtorRecord[12];   // its destructor chain record

s8 sBoxShapeZeroCenterGuard;
u8 sBoxShapeZeroCenterDtorRecord[12];
sStaticPoint sBoxShapeZeroCenter;

// the vertex pairs of the twelve edges
u8 gBoxShapeEdges8[] = {
    0, 1, 1, 2, 2, 3, 3, 0, 7, 6, 6, 5, 5, 4, 4, 7, 1, 5, 6, 2, 3, 7, 4, 0,
};

// per edge 2, 1 and the offset of its pair in (u16, u16, u32)
u16 gBoxShapeEdgeToTriangles[] = {
    2, 1, 0, 0, 2, 1, 0, 2, 2, 1, 0, 4, 2, 1, 0, 6,
    2, 1, 0, 8, 2, 1, 0, 10, 2, 1, 0, 12, 2, 1, 0, 14,
    2, 1, 0, 16, 2, 1, 0, 18, 2, 1, 0, 20, 2, 1, 0, 22,
};

// the face pairs of the twelve edges
u16 gBoxShapeFacesByEdges16[] = {
    0, 5, 0, 1, 0, 4, 0, 3, 2, 4, 1, 2, 2, 5, 2, 3, 1, 5, 1, 4, 3, 4, 3, 5,
};

// the box shape's constructor: the shape base's, the six faces, the type 2, the dimensions
// from the description, then the planes
BoxShape::BoxShape(const NvShapeDesc& desc, Scene* scene, unsigned int id)
    : Shape(desc, scene, id)
{
    mType = 2;
    mDimensions = *(const NxVec3*)&desc.paramX;
    createHullData__8BoxShapeFv(this);
}

// the box shape's deleting destructor (the faces, the shape base's, then the SDK allocator's free under the flag)
extern "C" BoxShape* __dt__8BoxShapeFv(BoxShape* self, int flag)
{
    if (self) {
        __destroy_arr(self->mPolygons, (ctor_dtor_ptr)__dt__11HullPolygonFv, sizeof(HullPolygon), 6);
        __dt__5ShapeFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// setDimensions: the dimensions, the vertices again, the shape told
extern "C" void setDimensions__8BoxShapeFRC6NxVec3(BoxShape* self, const NxVec3* dimensions)
{
    copy(self->mDimensions, *dimensions);
    createHullData__8BoxShapeFv(self);
    self->sizeChangeNotify();
}

// the world bounds: the pose's translation, the dimensions through the absolute rotation
extern "C" void computeWorldBounds__8BoxShapeCFR9NxBounds3(const BoxShape* self, NxBounds3& bounds)
{
    bounds.boundsOfOBB(self->mAbsPose.rotation, self->mAbsPose.translation, self->mDimensions);
}

// the world bounding sphere: the pose's translation, the dimensions' length
extern "C" void computeWorldSphere__8BoxShapeCFR8NxSphere(BoxShape* self, NxSphere* sphere)
{
    copy(sphere->center, self->mAbsPose.translation);
    sphere->radius = PxFastSqrt(nxMagSq(self->mDimensions));
}

// the same in the shape's space
extern "C" void computeLocalSphere__8BoxShapeCFR8NxSphere(BoxShape* self, NxSphere* sphere)
{
    setZero(sphere->center);
    sphere->radius = PxFastSqrt(nxMagSq(self->mDimensions));
}

// the bounds in the shape's space
extern "C" void computeLocalBounds__8BoxShapeCFR9NxBounds3(BoxShape* self, NxBounds3* bounds)
{
    bounds->min = segNegateZyxDeclXyz(self->mDimensions);
    bounds->max = self->mDimensions;
}

// a corner of the box in world space (the signs times the dimensions, through the pose)
extern "C" void vertex2World__8BoxShapeCFiiiR6NxVec3(const BoxShape* self, int sx, int sy, int sz, NxVec3* out)
{
    NxVec3 local(sx * self->mDimensions.x, sy * self->mDimensions.y, sz * self->mDimensions.z);
    const NxMat33& m = self->mAbsPose.rotation;
    NxVec3 world;
    NxVec3 rotated;
    m.multiply(local, rotated);
    sumZyxDeclXyz(world, self->mAbsPose.translation, rotated);
    copy(*out, world);
}

extern "C" void visualize__8BoxShapeCFRQ212NxFoundation15DebugRenderable(BoxShape*) {}

// raycast: the ray against the box: the ray into the box's frame (the pose's transpose), the entry plane of
// the ray into [-dimensions, dimensions], the hit (the shape, the impact and the distance always; the entry face's
// normal and the material on request); the int is not read
extern "C" bool raycast__8BoxShapeCFRC5NxRayfUiR12NxRaycastHitb(BoxShape* self, const NxRay* worldRay, u32 hintFlags, NxRaycastHit* hit, int, f32 maxDist)
{
    NxVec3 origin = nxVecMinus(worldRay->origin, self->mAbsPose.translation);
    origin = nxMatTransposeTimes(self->mAbsPose.rotation, origin);
    NxVec3 direction;
    self->mAbsPose.rotation.multiplyByTranspose(worldRay->direction, direction);
    NxVec3 entry;
    f32 distance;
    udword plane = boxEntryPlane(nxVecNeg(self->mDimensions), self->mDimensions, origin, direction, entry, distance);
    if (!plane) {
        return false;
    }
    hit->worldImpact = nxVecPlus(self->mAbsPose.translation, nxMatTimes(self->mAbsPose.rotation, entry));
    hit->distance = distance;
    if (hit->distance > maxDist) {
        return false;
    }
    hit->shape = self->mNxShape;
    hit->faceID = 0;
    hit->internalFaceID = 0;
    hit->u = 0.0f;
    hit->v = 0.0f;
    hit->flags = 0x13;
    if (hintFlags & 4) {
        hit->flags |= 4;
        NxVec3 normal;
        setZero(normal);
        (&normal.x)[plane - 1] = (&entry.x)[plane - 1] > 0.0f ? 1 : -1;
        hit->worldNormal = nxMatTimes(self->mAbsPose.rotation, normal);
    }
    if (hintFlags & 0x80) {
        hit->flags |= 0x80;
        hit->materialIndex = self->mMaterialIndex;
    }
    return true;
}

// the box against a sphere
extern "C" bool checkOverlapSphere__8BoxShapeCFRC8NxSphere(BoxShape* self, const NxSphere* sphere)
{
    NxBox box;
    box.center = self->mAbsPose.translation;
    box.rotation = self->mAbsPose.rotation;
    box.extents = self->mDimensions;
    return contactSphereBox__FRC8NxSphereRC5NxBox(sphere, &box);
}

// the box against another box
extern "C" bool checkOverlapOBB__8BoxShapeCFRC5NxBox(BoxShape* self, NxBox& box)
{
    return PxBoxBoxOverlap(&self->mDimensions, &self->mAbsPose.translation, &self->mAbsPose.rotation, &box.extents, &box.center,
                           &box.rotation, 1);
}

// the box against an axis-aligned box
extern "C" bool checkOverlapAABB__8BoxShapeCFRC9NxBounds3(BoxShape* self, const NxBounds3* bounds)
{
    NxVec3 extents;
    NxVec3 center;
    // NxBounds3::getCenter / getExtents (HeightFieldShape.cpp's inlines)
    center.x = bounds->min.x + bounds->max.x;
    center.y = bounds->min.y + bounds->max.y;
    center.z = bounds->min.z + bounds->max.z;
    center.x *= 0.5f;
    center.y *= 0.5f;
    center.z *= 0.5f;
    extents.x = bounds->max.x - bounds->min.x;
    extents.y = bounds->max.y - bounds->min.y;
    extents.z = bounds->max.z - bounds->min.z;
    extents.x *= 0.5f;
    extents.y *= 0.5f;
    extents.z *= 0.5f;
    NxMat33 identity;
    identity.m[0][0] = 1.0f;
    identity.m[0][1] = 0.0f;
    identity.m[0][2] = 0.0f;
    identity.m[1][0] = 0.0f;
    identity.m[1][1] = 1.0f;
    identity.m[1][2] = 0.0f;
    identity.m[2][0] = 0.0f;
    identity.m[2][1] = 0.0f;
    identity.m[2][2] = 1.0f;
    return PxBoxBoxOverlap(&self->mDimensions, &self->mAbsPose.translation, &self->mAbsPose.rotation, &extents, &center,
                           &identity, 1);
}

// the box against a capsule
extern "C" bool checkOverlapCapsule__8BoxShapeCFRC9NxCapsule(BoxShape* self, const NxCapsule* capsule)
{
    NxBox box;
    box.center = self->mAbsPose.translation;
    box.rotation = self->mAbsPose.rotation;
    box.extents = self->mDimensions;
    return intersectBoxCapsule(box, *capsule);
}

extern "C" NxVec3* GetCenter__8BoxShapeCFv(BoxShape* self)
{
    if (!sBoxShapeZeroCenterGuard) {
        sBoxShapeZeroCenter.x = 0.0f;
        sBoxShapeZeroCenter.y = 0.0f;
        sBoxShapeZeroCenter.z = 0.0f;
        __register_global_object(&sBoxShapeZeroCenter, (void*)__dt__Q28IceMaths5PointFv, sBoxShapeZeroCenterDtorRecord);
        sBoxShapeZeroCenterGuard = 1;
    }
    return (NxVec3*)&sBoxShapeZeroCenter;
}

// eight vertices, their array
extern "C" int boxShapeGetNbVerts(BoxShape*)
{
    return 8;
}

extern "C" NxVec3* GetVerts__8BoxShapeCFv(BoxShape* self)
{
    return self->mVertices;
}

extern "C" void* GetEdgeNormals__8BoxShapeCFv(BoxShape*)
{
    return gBoxShapeEdgeNormals;
}

// the face whose normal points most along a direction (the direction into the shape's space by the
// world matrix's 3x3 when one is given)
extern "C" int SelectClosestPolygon__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4(BoxShape* self, const NxVec3* dir, const IceMaths::Matrix4x4* world)
{
    if (world) {
        const IceMaths::Matrix3x3& rotation = *world;
        IceMaths::Matrix3x3 m = rotation;
        dir = &__ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point((const NxMat33*)&m, *dir);
    }
    NxVec3 d = *dir;
    u32 count = self->GetNbPolygons();
    int best = 0;
    f32 bestDot = faceDot(self->mPolygons[0], d);
    for (u32 i = 1; i < count; i++) {
        f32 dp = faceDot(self->mPolygons[i], d);
        if (dp > bestDot) {
            bestDot = dp;
            best = i;
        }
    }
    return best;
}

// IceMaths::Matrix3x3's inline (empty) destructor, out of line

// NxMat33::operator*(const NxVec3&), out of line
extern "C" NxVec3 __ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point(const NxMat33* m, const NxVec3& v)
{
    return NxVec3(m->m[0][0] * v.x + m->m[0][1] * v.y + m->m[0][2] * v.z, m->m[1][0] * v.x + m->m[1][1] * v.y + m->m[1][2] * v.z,
                  m->m[2][0] * v.x + m->m[2][1] * v.y + m->m[2][2] * v.z);
}

// the upper 3x3 (ICE's Matrix4x4::operator Matrix3x3)
IceMaths::Matrix4x4::operator IceMaths::Matrix3x3() const
{
    return Matrix3x3(m[0][0], m[0][1], m[0][2], m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2]);
}

// the face closest to a direction, or, when an edge's normal is closer, the closer of that edge's two
// faces (the edge flag then 1)
extern "C" int SelectClosestEdge__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4PUi(BoxShape* self, const NxVec3* dir, const IceMaths::Matrix4x4* world, u32* edgeFlag)
{
    if (world) {
        const IceMaths::Matrix3x3& rotation = *world;
        IceMaths::Matrix3x3 m = rotation;
        dir = &__ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point((const NxMat33*)&m, *dir);
    }
    NxVec3 d = *dir;
    u32 count = self->GetNbPolygons();
    int closest = 0;
    f32 bestDot = faceDot(self->mPolygons[0], d);
    for (u32 i = 1; i < count; i++) {
        f32 dp = faceDot(self->mPolygons[i], d);
        if (dp > bestDot) {
            bestDot = dp;
            closest = i;
        }
    }
    u32 edgeCount = self->GetNbEdges();
    const NxVec3* edgeNormals = (const NxVec3*)GetEdgeNormals__8BoxShapeCFv(self);
    u32 closestEdge = 0xFFFFFFFF;
    for (u32 j = 0; j < edgeCount; j++) {
        f32 dp = nxDot(edgeNormals[j], d);
        if (dp > bestDot) {
            bestDot = dp;
            closestEdge = j;
        }
    }
    if (closestEdge != 0xFFFFFFFF) {
        if (edgeFlag) {
            *edgeFlag = 1;
        }
        self->GetEdges8();
        const u32* edges = (const u32*)self->GetEdgeToTriangles();
        const u16* faces = (const u16*)self->GetFacesByEdges16();
        int k = edges[closestEdge * 2 + 1];
        int face0 = faces[k];
        int face1 = faces[k + 1];
        f32 d0 = faceDot(self->mPolygons[face0], d);
        f32 d1 = faceDot(self->mPolygons[face1], d);
        if (d0 > d1) {
            closest = face0;
        } else {
            closest = face1;
        }
    } else if (edgeFlag) {
        *edgeFlag = 0;
    }
    return closest;
}

// six faces, a face, no edges' table here, twelve edges, the tables
extern "C" int GetNbPolygons__8BoxShapeCFv(BoxShape*)
{
    return 6;
}

extern "C" HullPolygon* GetPolygon__8BoxShapeCFUi(BoxShape* self, u32 i)
{
    return &self->mPolygons[i];
}

extern "C" int boxShapeGetEdgeDirections(BoxShape*)
{
    return 0;
}

extern "C" int boxShapeGetNbEdges(BoxShape*)
{
    return 12;
}

extern "C" void* GetEdges8__8BoxShapeCFv(BoxShape*)
{
    return gBoxShapeEdges8;
}

extern "C" void* GetEdgeToTriangles__8BoxShapeCFv(BoxShape*)
{
    return gBoxShapeEdgeToTriangles;
}

extern "C" void* GetFacesByEdges16__8BoxShapeCFv(BoxShape*)
{
    return gBoxShapeFacesByEdges16;
}

// the box's hull: the eight corners of the extents round the origin, the six faces (four vertices and four
// edges each from the tables, the plane of each side), then each face's span along its normal over the vertices
// (the distances in face order, `-(normal | p)`)
extern "C" void createHullData__8BoxShapeFv(BoxShape* self)
{
    IceMaths::AABB box;
    box.SetCenterExtents(IceMaths::Point(0.0f, 0.0f, 0.0f), (const IceMaths::Point&)self->mDimensions);
    ComputePoints__Q28IceMaths4AABBCFPQ28IceMaths5Point(&box, (IceMaths::Point*)self->mVertices);
    // the six faces
    for (NxU32 i = 0; i < 6; i++) {
        self->mPolygons[i].mNbVerts = 4;
        self->mPolygons[i].mVRef = polygonData[i];
        self->mPolygons[i].mERef = edgeData[i];
    }
    IceMaths::Point center(0.0f, 0.0f, 0.0f);
    IceMaths::Point extents = (const IceMaths::Point&)self->mDimensions;
    setFaceNormal(self->mPolygons[1], IceMaths::Point(1.0f, 0.0f, 0.0f));
    setFaceNormal(self->mPolygons[3], IceMaths::Point(-1.0f, 0.0f, 0.0f));
    setFaceNormal(self->mPolygons[4], IceMaths::Point(0.0f, 1.0f, 0.0f));
    setFaceNormal(self->mPolygons[5], IceMaths::Point(0.0f, -1.0f, 0.0f));
    setFaceNormal(self->mPolygons[2], IceMaths::Point(0.0f, 0.0f, 1.0f));
    setFaceNormal(self->mPolygons[0], IceMaths::Point(0.0f, 0.0f, -1.0f));
    IceMaths::Point p1(center.x + extents.x, center.y, center.z);
    IceMaths::Point p3(center.x - extents.x, center.y, center.z);
    IceMaths::Point p4(center.x, center.y + extents.y, center.z);
    IceMaths::Point p5(center.x, center.y - extents.y, center.z);
    IceMaths::Point p2(center.x, center.y, center.z + extents.z);
    IceMaths::Point p0(center.x, center.y, center.z - extents.z);
    setFaceDistance(self->mPolygons[0], p0);
    setFaceDistance(self->mPolygons[1], p1);
    setFaceDistance(self->mPolygons[2], p2);
    setFaceDistance(self->mPolygons[3], p3);
    setFaceDistance(self->mPolygons[4], p4);
    setFaceDistance(self->mPolygons[5], p5);
    for (u32 i = 0; i < (u32)self->GetNbPolygons(); i++) {
        u32 count = self->GetNbVerts();
        const NxVec3* v = self->GetVerts();
        self->mPolygons[i].mMin = 3.402823466e+38f;
        self->mPolygons[i].mMax = NX_MIN_REAL;
        while (count--) {
            f32 d = v->x * self->mPolygons[i].mPlane.n.x + v->y * self->mPolygons[i].mPlane.n.y +
                    v->z * self->mPolygons[i].mPlane.n.z;
            v++;
            if (d < self->mPolygons[i].mMin) {
                self->mPolygons[i].mMin = d;
            }
            if (d > self->mPolygons[i].mMax) {
                self->mPolygons[i].mMax = d;
            }
        }
    }
}

// ICE's Point operators, out of line
IceMaths::Point IceMaths::Point::operator-(const Point& p) const
{
    return Point(x - p.x, y - p.y, z - p.z);
}

IceMaths::Point IceMaths::Point::operator+(const Point& p) const
{
    return Point(x + p.x, y + p.y, z + p.z);
}

// the box's projection on a world direction: the direction into the box's space, the corner
// furthest along it and the one furthest against it (the dimensions with the direction's signs), plus the translation's
// projection
extern "C" void ProjectHull__8BoxShapeCFR13NPhaseContextRfRfRCQ28IceMaths5PointRCQ28IceMaths9Matrix4x4(BoxShape* self, int, f32* min, f32* max, const IceMaths::Point* dir,
                            const IceMaths::Matrix4x4* world)
{
    IceMaths::Point local;
    local.x = dir->x * world->m[0][0] + dir->y * world->m[0][1] + dir->z * world->m[0][2];
    local.y = dir->x * world->m[1][0] + dir->y * world->m[1][1] + dir->z * world->m[1][2];
    local.z = dir->x * world->m[2][0] + dir->y * world->m[2][1] + dir->z * world->m[2][2];
    IceMaths::Point p;
    IR(p.x) = IR(self->mDimensions.x) | (IR(local.x) & SIGN_BITMASK);
    IR(p.y) = IR(self->mDimensions.y) | (IR(local.y) & SIGN_BITMASK);
    IR(p.z) = IR(self->mDimensions.z) | (IR(local.z) & SIGN_BITMASK);
    IceMaths::Point q;
    IceMaths::Point neg = -local;
    IR(q.x) = IR(self->mDimensions.x) | (IR(neg.x) & SIGN_BITMASK);
    IR(q.y) = IR(self->mDimensions.y) | (IR(neg.y) & SIGN_BITMASK);
    IR(q.z) = IR(self->mDimensions.z) | (IR(neg.z) & SIGN_BITMASK);
    f32 ty = world->m[3][1];
    f32 tx = world->m[3][0];
    IceMaths::Point trans(tx, ty, world->m[3][2]);
    f32 d = trans.x * dir->x + trans.y * dir->y + trans.z * dir->z;
    *max = d + (p.x * local.x + p.y * local.y + p.z * local.z);
    *min = d + (q.x * local.x + q.y * local.y + q.z * local.z);
}

IceMaths::Point IceMaths::Point::operator-() const
{
    return Point(-x, -y, -z);
}

// the bounding sphere in the shape's space
extern "C" void GetLocalBoundingSphere__8BoxShapeCFR8NxSphere(BoxShape* self, NxSphere* sphere)
{
    setZero(sphere->center);
    sphere->radius = PxFastSqrt(nxMagSq(self->mDimensions));
}

extern "C" int shapeIsPageInstanceMapped(void*)
{
    return 0;
}

// the empty / zero inline methods of the shape classes' tables, out of line
extern "C" void shapeUnmapPageInstance(void*) {}

extern "C" int shapeMapPageInstance(void*)
{
    return 0;
}

// the shape base's accessors
extern "C" const NxMat34* getPreviousAbsPose__5ShapeCFv(const Shape* self)
{
    return &self->mPreviousAbsPose;
}

extern "C" const NxMat34* getAbsPose__5ShapeCFv(const Shape* self)
{
    return &self->mAbsPose;
}

extern "C" bool isTrigger__5ShapeCFv(const Shape* self)
{
    return (self->mShapeFlags & 7) != 0;
}

extern "C" u32 getFlags__5ShapeCFv(const Shape* self)
{
    return self->mShapeFlags;
}

extern "C" int getActorPublicFlags__5ShapeCFv(const Shape* self)
{
    return self->mActorPublicFlags;
}

// the mask returned by value: the result's words stored as read (the hidden result pointer first)
extern "C" void getGroupsMask__5ShapeCFv(NxGroupsMask* mask, Shape* self)
{
    mask->bits0 = self->mGroupsMask.bits0;
    mask->bits1 = self->mGroupsMask.bits1;
    mask->bits2 = self->mGroupsMask.bits2;
    mask->bits3 = self->mGroupsMask.bits3;
}

extern "C" u16 shapeGetGroup(const Shape* self)
{
    return self->mGroup;
}

extern "C" u16 getCollisionGroup__5ShapeCFv(const Shape* self)
{
    return self->mGroup;
}

extern "C" f32 getSkinWidth__5ShapeCFv(const Shape* self)
{
    return self->mSkinWidth;
}

extern "C" u16 getMaterial__5ShapeCFv(const Shape* self)
{
    return self->mMaterialIndex;
}

extern "C" bool getFlag__5ShapeCF11NxShapeFlag(const Shape* self, u32 flag)
{
    return (self->mShapeFlags & flag) != 0;
}

extern "C" int getType__5ShapeCFv(const Shape* self)
{
    return self->mType;
}

extern "C" int shapeGetID(const Shape* self)
{
    return self->mId;
}

extern "C" int getNxShape__5ShapeFv(Shape* self)
{
    return self->mNxShape;
}

extern "C" int shapeGetNpShape(Shape* self)
{
    return self->mNpShape;
}

// the shape's world box from its pruning pool, computed when stale
extern "C" void getWorldBounds__5ShapeCFR9NxBounds3(Shape* self, NxBounds3* bounds)
{
    *bounds = *(const NxBounds3*)((Opcode::PruningPool*)((Opcode::Prunable*)self->mPrunable)->mPruner)
                   ->GetWorldAABB(*(Opcode::Prunable*)self->mPrunable);
}

extern "C" void setFlags__5ShapeFUi(Shape* self, u32 flags)
{
    self->mShapeFlags = flags;
}

extern "C" void setGroupsMask__5ShapeFRC12NxGroupsMask(Shape* self, const NxGroupsMask& mask)
{
    self->mGroupsMask = mask;
}

extern "C" void shapeSetGroup(Shape* self)
{
    shapeSetGroupNonvirtual(self);
}

extern "C" void shapeMoveToCompound(void*) {}

extern "C" int shapeGetNbShapes(void*)
{
    return 0;
}

extern "C" int shapeGetNvShapesConst(void*)
{
    return 0;
}

extern "C" int shapeGetNvShapes(void*)
{
    return 0;
}

extern "C" void shapeGetSmoothNormalAtShapePoint(NxVec3* v)
{
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}

extern "C" void shapeGetNormalAtShapePoint(NxVec3* v)
{
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}

extern "C" int shapeGetMaterialAtShapePoint(void*)
{
    return 0;
}

extern "C" f32 shapeGetHeightAtShapePoint(void*)
{
    return 0.0f;
}

extern "C" int shapeIsShapePointOnHeightField(void*)
{
    return 0;
}

extern "C" void shapeSetHoleMaterial(void*) {}

extern "C" int shapeGetHoleMaterial(void*)
{
    return 0;
}

extern "C" void shapeSetMaterialIndexHighBits(void*) {}

extern "C" int shapeGetMaterialIndexHighBits(void*)
{
    return 0;
}

extern "C" void shapeSetColumnScale(void*) {}

extern "C" f32 shapeGetColumnScale(void*)
{
    return 0.0f;
}

extern "C" void shapeSetRowScale(void*) {}

extern "C" f32 shapeGetRowScale(void*)
{
    return 0.0f;
}

extern "C" void shapeSetHeightScale(void*) {}

extern "C" f32 shapeGetHeightScale(void*)
{
    return 0.0f;
}

extern "C" int shapeGetHeightField(void*)
{
    return 0;
}

extern "C" void shapeSetHeightField(void*) {}

extern "C" int shapeGetNvHeightField(void*)
{
    return 0;
}

extern "C" int shapeGetNvHeightFieldConst(void*)
{
    return 0;
}

extern "C" void shapeSetScale(void*) {}

extern "C" f32 shapeGetScale(void*)
{
    return 0.0f;
}

extern "C" int shapeOverlapAABBTrianglesAsync(void*)
{
    return 0;
}

extern "C" int shapeOverlapAABBTriangles(void*)
{
    return 0;
}

extern "C" int shapeGetTriangle(void*)
{
    return 0;
}

extern "C" void shapeSetMeshFlags(void*) {}

extern "C" int shapeGetMeshFlags(void*)
{
    return 0;
}

extern "C" int shapeGetTriangleMesh(void*)
{
    return 0;
}

extern "C" void shapeSetTriangleMesh(void*) {}

extern "C" int shapeGetNvTriangleMesh(void*)
{
    return 0;
}

extern "C" int shapeGetNvTriangleMeshConst(void*)
{
    return 0;
}

extern "C" int shapeGetConvexMesh(void*)
{
    return 0;
}

extern "C" void shapeSetConvexMesh(void*) {}

extern "C" int shapeGetNvConvexMesh(void*)
{
    return 0;
}

extern "C" int shapeGetNvConvexMeshConst(void*)
{
    return 0;
}

extern "C" int shapeGetContact(void*)
{
    return 0;
}

extern "C" f32 shapeGetWheelAxleSpeed(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelAxleSpeed(void*) {}

extern "C" f32 shapeGetWheelLngImpulse(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelLngImpulse(void*) {}

// a tire function with the defaults (the wheel shape's
// longitudinal and lateral ones; nothing else has them)
extern "C" NxTireFunctionDesc shapeGetWheelLateralTireForceFunction(const Shape* self)
{
    return NxTireFunctionDesc();
}

void NxTireFunctionDesc::setToDefault()
{
    extremumSlip = 1.0f;
    extremumValue = 0.02f;
    asymptoteSlip = 2.0f;
    asymptoteValue = 0.01f;
    stiffnessFactor = 1000000.0f;
}

extern "C" void shapeSetWheelLateralTireForceFunction(void*) {}

extern "C" NxTireFunctionDesc shapeGetWheelLongitudalTireForceFunction(const Shape* self)
{
    return NxTireFunctionDesc();
}

extern "C" void shapeSetWheelLongitudalTireForceFunction(void*) {}

extern "C" void shapeGetWheelSuspension(NxVec3* v)
{
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}

extern "C" void shapeSetWheelSuspension(void*) {}

extern "C" f32 shapeGetWheelSteerAngle(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelSteerAngle(void*) {}

extern "C" f32 shapeGetWheelBrakeTorque(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelBrakeTorque(void*) {}

extern "C" f32 shapeGetWheelMotorTorque(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelMotorTorque(void*) {}

extern "C" int shapeGetWheelFlags(void*)
{
    return 0;
}

extern "C" void shapeSetWheelFlags(void*) {}

extern "C" f32 shapeGetWheelInverseMass(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelInverseMass(void*) {}

extern "C" f32 shapeGetWheelSuspensionTravel(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelSuspensionTravel(void*) {}

extern "C" f32 shapeGetWheelRadius(void*)
{
    return 0.0f;
}

extern "C" void shapeSetWheelRadius(void*) {}

extern "C" void shapeSetPlaneEquation(void*) {}

extern "C" void shapeGetPlaneEquation(void*) {}

extern "C" void shapeGetWorldCapsule(void*) {}

extern "C" void shapeSetCapsuleFlags(void*) {}

extern "C" int shapeGetCapsuleFlags(void*)
{
    return 0;
}

extern "C" f32 shapeGetHeight(void*)
{
    return 0.0f;
}

extern "C" f32 shapeGetRadius(void*)
{
    return 0.0f;
}

extern "C" void shapeSetHeight(void*) {}

extern "C" void shapeSetRadius(void*) {}

extern "C" int* getNxShapes__5ShapeFv(Shape* self)
{
    return &self->mNxShape;
}

extern "C" int shapeGetNxActor(Shape* self)
{
    return self->mActorInterface;
}

// getDimensions
extern "C" NxVec3 getBoxDimensions__8BoxShapeCFv(BoxShape* self)
{
    return self->mDimensions;
}

extern "C" void __opR5Shape__8BoxShapeFv(void*) {}

extern "C" void getShape__8BoxShapeFv(void*) {}

extern "C" void getShape__8BoxShapeCFv(void*) {}

// the SDK's checks
bool NxTireFunctionDesc::isValid() const
{
    if (!(0.0f < extremumSlip)) {
        return false;
    }
    if (!(extremumSlip < asymptoteSlip)) {
        return false;
    }
    if (!(0.0f < extremumValue)) {
        return false;
    }
    if (!(0.0f < asymptoteValue)) {
        return false;
    }
    if (!(0.0f <= stiffnessFactor)) {
        return false;
    }
    return true;
}

extern "C" void boxHullGetLocalBoundingSphere(u8* base, NxSphere* sphere)
{
    GetLocalBoundingSphere__8BoxShapeCFR8NxSphere(boxOfPolygons(base), sphere);
}

extern "C" void boxHullProjectHull(u8* base, int a, f32* min, f32* max, const IceMaths::Point* dir,
                            const IceMaths::Matrix4x4* world)
{
    ProjectHull__8BoxShapeCFR13NPhaseContextRfRfRCQ28IceMaths5PointRCQ28IceMaths9Matrix4x4(boxOfPolygons(base), a, min, max, dir, world);
}

extern "C" int boxHullSelectClosestEdge(u8* base, const NxVec3* dir, const IceMaths::Matrix4x4* world, u32* edgeFlag)
{
    return SelectClosestEdge__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4PUi(boxOfPolygons(base), dir, world, edgeFlag);
}

extern "C" int boxHullSelectClosestPolygon(u8* base, const NxVec3* dir, const IceMaths::Matrix4x4* world)
{
    return SelectClosestPolygon__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4(boxOfPolygons(base), dir, world);
}

extern "C" int boxHullGetNbEdges(u8* base)
{
    return boxShapeGetNbEdges(boxOfPolygons(base));
}

extern "C" HullPolygon* boxHullGetPolygon(u8* base, u32 i)
{
    return GetPolygon__8BoxShapeCFUi(boxOfPolygons(base), i);
}

extern "C" int boxHullGetNbPolygons(u8* base)
{
    return GetNbPolygons__8BoxShapeCFv(boxOfPolygons(base));
}

extern "C" NxVec3* boxHullGetVerts(u8* base)
{
    return GetVerts__8BoxShapeCFv(boxOfPolygons(base));
}

extern "C" int boxHullGetNbVerts(u8* base)
{
    return boxShapeGetNbVerts(boxOfPolygons(base));
}

extern "C" NxVec3* boxHullGetCenter(u8* base)
{
    return GetCenter__8BoxShapeCFv(boxOfPolygons(base));
}

extern "C" const void* __vt__8BoxShape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__5ShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, (void*)computeWorldSphere__8BoxShapeCFR8NxSphere,
    (void*)setMaterial__5ShapeFUs, (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ,
    (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ, (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi,
    (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf, (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup,
    (void*)shapeGetGroup, (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__5ShapeFUi, (void*)setActorGroup__5ShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3,
    (void*)raycast__8BoxShapeCFRC5NxRayfUiR12NxRaycastHitb, (void*)checkOverlapSphere__8BoxShapeCFRC8NxSphere, (void*)checkOverlapOBB__8BoxShapeCFRC5NxBox, (void*)checkOverlapAABB__8BoxShapeCFRC9NxBounds3,
    (void*)checkOverlapCapsule__8BoxShapeCFRC9NxCapsule, (void*)setCCDSkeleton__5ShapeFP13NvCCDSkeleton, (void*)getCCDSkeleton__5ShapeCFv,
    (void*)setDimensions__8BoxShapeFRC6NxVec3, (void*)getBoxDimensions__8BoxShapeCFv, (void*)shapeSetRadius, (void*)shapeSetHeight,
    (void*)shapeGetRadius, (void*)shapeGetHeight, (void*)shapeGetCapsuleFlags, (void*)shapeSetCapsuleFlags, (void*)shapeGetWorldCapsule,
    (void*)shapeGetPlaneEquation, (void*)shapeSetPlaneEquation, (void*)shapeSetWheelRadius, (void*)shapeGetWheelRadius, (void*)shapeSetWheelSuspensionTravel,
    (void*)shapeGetWheelSuspensionTravel, (void*)shapeSetWheelInverseMass, (void*)shapeGetWheelInverseMass, (void*)shapeSetWheelFlags, (void*)shapeGetWheelFlags,
    (void*)shapeSetWheelMotorTorque, (void*)shapeGetWheelMotorTorque, (void*)shapeSetWheelBrakeTorque, (void*)shapeGetWheelBrakeTorque, (void*)shapeSetWheelSteerAngle,
    (void*)shapeGetWheelSteerAngle, (void*)shapeSetWheelSuspension, (void*)shapeGetWheelSuspension, (void*)shapeSetWheelLongitudalTireForceFunction, (void*)shapeGetWheelLongitudalTireForceFunction,
    (void*)shapeSetWheelLateralTireForceFunction, (void*)shapeGetWheelLateralTireForceFunction, (void*)shapeSetWheelLngImpulse, (void*)shapeGetWheelLngImpulse, (void*)shapeSetWheelAxleSpeed,
    (void*)shapeGetWheelAxleSpeed, (void*)shapeGetContact, (void*)shapeGetNvConvexMesh, (void*)shapeGetNvConvexMeshConst, (void*)shapeSetConvexMesh,
    (void*)shapeGetConvexMesh, (void*)shapeGetNvTriangleMesh, (void*)shapeGetNvTriangleMeshConst, (void*)shapeSetTriangleMesh, (void*)shapeGetTriangleMesh,
    (void*)shapeMapPageInstance, (void*)shapeUnmapPageInstance, (void*)shapeIsPageInstanceMapped, (void*)shapeGetMeshFlags, (void*)shapeSetMeshFlags,
    (void*)shapeGetTriangle, (void*)shapeOverlapAABBTriangles, (void*)shapeOverlapAABBTrianglesAsync, (void*)shapeGetScale, (void*)shapeSetScale,
    (void*)shapeGetNvHeightField, (void*)shapeGetNvHeightFieldConst, (void*)shapeSetHeightField, (void*)shapeGetHeightField, (void*)shapeGetHeightScale,
    (void*)shapeSetHeightScale, (void*)shapeGetRowScale, (void*)shapeSetRowScale, (void*)shapeGetColumnScale, (void*)shapeSetColumnScale,
    (void*)shapeGetMaterialIndexHighBits, (void*)shapeSetMaterialIndexHighBits, (void*)shapeGetHoleMaterial, (void*)shapeSetHoleMaterial, (void*)shapeIsShapePointOnHeightField,
    (void*)shapeGetHeightAtShapePoint, (void*)shapeGetMaterialAtShapePoint, (void*)shapeGetNormalAtShapePoint, (void*)shapeGetSmoothNormalAtShapePoint, (void*)shapeGetNvShapesConst,
    (void*)shapeGetNvShapes, (void*)shapeGetNbShapes, (void*)shapeMoveToCompound, (void*)__dt__8BoxShapeFv, (void*)visualize__8BoxShapeCFRQ212NxFoundation15DebugRenderable,
    (void*)poseChangeNotify__5ShapeFb, (void*)poseChangeNotify__5ShapeFRC7NxMat34b, (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv,
    (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv, (void*)getAbsPose__5ShapeCFv,
    (void*)getPreviousAbsPose__5ShapeCFv, (void*)computeLocalBounds__8BoxShapeCFR9NxBounds3, (void*)computeWorldBounds__8BoxShapeCFR9NxBounds3,
    (void*)computeLocalSphere__8BoxShapeCFR8NxSphere, 0, 0, (void*)boxHullGetCenter, (void*)boxHullGetNbVerts, (void*)boxHullGetVerts, (void*)boxHullGetNbPolygons,
    (void*)boxHullGetPolygon, (void*)boxHullGetNbEdges, (void*)boxHullSelectClosestPolygon, (void*)boxHullSelectClosestEdge, (void*)boxHullProjectHull,
    (void*)boxHullGetLocalBoundingSphere, (void*)GetCenter__8BoxShapeCFv, (void*)boxShapeGetNbVerts, (void*)GetVerts__8BoxShapeCFv,
    (void*)GetNbPolygons__8BoxShapeCFv, (void*)GetPolygon__8BoxShapeCFUi, (void*)boxShapeGetNbEdges, (void*)boxShapeGetEdgeDirections,
    (void*)GetEdges8__8BoxShapeCFv, (void*)GetEdgeToTriangles__8BoxShapeCFv, (void*)GetFacesByEdges16__8BoxShapeCFv, (void*)SelectClosestPolygon__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4, (void*)SelectClosestEdge__8BoxShapeCFRCQ28IceMaths5PointPCQ28IceMaths9Matrix4x4PUi,
    (void*)ProjectHull__8BoxShapeCFR13NPhaseContextRfRfRCQ28IceMaths5PointRCQ28IceMaths9Matrix4x4, (void*)GetLocalBoundingSphere__8BoxShapeCFR8NxSphere, (void*)getShape__8BoxShapeFv, (void*)getShape__8BoxShapeCFv, (void*)__opR5Shape__8BoxShapeFv, 0,
};
