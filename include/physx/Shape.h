// Shape: the common base of the core shape classes (sphere, box, capsule, plane, compound, height field).
// 121 virtual functions plus three pure ones (121-123) every derived class defines. Functions without a known name
// are named slotN after their place in the table; slots 45-80 only have the base's empty versions here.
#ifndef PHYSX_SHAPE_H
#define PHYSX_SHAPE_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxQuat.h"
#include "physx/NxMat34.h"
#include "physx/NxBounds3.h"
#include "physx/NxSphere.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxRay.h"
#include "physx/NxPlane.h"
#include "physx/NxGroupsMask.h"
#include "physx/TireFunctionDesc.h"

class NxShapeInterface; // shape interface base
class Body; // Body.h
class CompoundShape; // CompoundShape.h
class HeightField;   // HeightField.h
class NvHeightField; // the height field interface the shape is given
class Scene;         // Scene.h
class NvShapeDesc;   // the shape description
struct InertiaTensorComputer; // Actor.cpp

// An object the core shape owns: the core actor deletes it through its
// virtual destructor when it releases the shape.
class NpShapeCoreView {
public:
    virtual ~NpShapeCoreView();
    virtual bool addTensorContribution(InertiaTensorComputer* out); // the shape's unit-density mass properties

  u8 pad_04[0x10];
  f32 mDensity; // density
  f32 mMass; // mass
};

// The shape types (the SDK's NxShapeType, 2.4 order: plane 0, ..., compound 9)
enum NxShapeType {
    NX_SHAPE_PLANE,
    NX_SHAPE_SPHERE,
    NX_SHAPE_BOX,
    NX_SHAPE_CAPSULE,
    NX_SHAPE_WHEEL,
    NX_SHAPE_CONVEX,
    NX_SHAPE_MESH,
    NX_SHAPE_HEIGHTFIELD,
    NX_SHAPE_RAW_MESH,
    NX_SHAPE_COMPOUND,
    NX_SHAPE_COUNT,
    NX_SHAPE_FORCE_DWORD = 0x7FFFFFFF
};

class Shape {
public:
    Shape(const NvShapeDesc& desc, Scene* scene, unsigned int id);
    void sizeChangeNotify();

    virtual void release(); // release: CCD skeleton cleared, detached from the compound or the scene, deleted
    virtual int getShapeType(); // mType
    NxShapeType getType() const { return (NxShapeType)mType; } // the type
    virtual Body* getNvBody(); // the actor
    virtual NpShapeCoreView* getNpShape(); // the owned object (the core actor deletes it with the shape)
    virtual NxShapeInterface** getNxShapes(); // &mNxShape
    virtual NxShapeInterface* getNxShape(); // the shape interface
    virtual int getNxActor(); // the actor interface
    virtual void computeWorldSphere(NxSphere*) = 0; // world bounding sphere (centre and radius)
    virtual void setMaterial(u16); // sets the material index
    virtual u16 getMaterial(); // the material index
    virtual NxVec3 getLocalPosition(); // local position
    virtual NxQuat getLocalOrientation(); // local orientation as a quaternion
    virtual void setLocalPosition(const NxVec3*); // sets the local position, then updates the pose
    virtual void setLocalOrientation(NxQuat*); // sets the local orientation, then updates the pose
    virtual void setLocalPose(const NxVec3*, const NxQuat*); // sets the local position and orientation
    virtual void setFlags(u32); // sets the shape flags
    virtual u32 getFlags(); // the shape flags
    virtual void setSkinWidth(f32); // sets the skin width
    virtual f32 getSkinWidth(); // the skin width
    virtual void setGroup(u32); // sets the collision group (checked < 32)
    virtual u16 getGroup(); // the collision group
    virtual void setGroupsMask(NxGroupsMask*); // sets the groups mask
    virtual NxGroupsMask getGroupsMask(); // the groups mask
    virtual void setActorPublicFlags(int); // sets the actor's public flags
    virtual void setActorGroup(u16); // sets the actor group
    virtual int getId(); // the shape id
    virtual void getWorldBounds(NxBounds3*); // the world bounds from the broad phase's box table
    virtual bool raycast(NxRay*, f32, u32, void*, int) = 0; // ray test: ray, max distance, hint flags, hit record, first hit only
    virtual bool checkOverlapSphere(NxSphere*); // overlap tests: false in the base
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(NxBounds3*);
    virtual bool checkOverlapCapsule(NxCapsule*);
    virtual void setCCDSkeleton(int); // sets the CCD skeleton (and the actor flag 0x100)
    virtual int getCCDSkeleton(); // the CCD skeleton
    virtual void setDimensions(NxVec3*); // box: sets the dimensions
    virtual NxVec3 getDimensions(); // box: the dimensions
    virtual void setRadius(f32); // sphere / capsule: sets the radius
    virtual void setHeight(f32); // capsule: sets the height (stores half of it)
    virtual f32 getRadius(); // sphere / capsule: the radius
    virtual f32 getHeight(); // capsule: the height
    virtual int getCapsuleFlags(); // capsule: the flags
    virtual void setCapsuleFlags(int); // capsule: sets the flags
    virtual void getWorldCapsule(NxCapsule*); // capsule: the world segment and radius
    virtual NxPlane getPlaneEquation(); // plane: the plane
    virtual void setPlaneEquation(NxPlane*); // plane: sets the plane (checks the normal)
    virtual void setWheelRadius(); // slots 45-80: empty in the base
    virtual f32 getWheelRadius();
    virtual void setWheelSuspensionTravel();
    virtual f32 getWheelSuspensionTravel();
    virtual void setWheelInverseMass();
    virtual f32 getWheelInverseMass();
    virtual void setWheelFlags();
    virtual int getWheelFlags();
    virtual void setWheelMotorTorque();
    virtual f32 getWheelMotorTorque();
    virtual void setWheelBrakeTorque();
    virtual f32 getWheelBrakeTorque();
    virtual void setWheelSteerAngle();
    virtual f32 getWheelSteerAngle();
    virtual void setWheelSuspension();
    virtual NxVec3 getWheelSuspension();
    virtual void setWheelLongitudalTireForceFunction();
    virtual TireFunctionDesc getWheelLongitudalTireForceFunction();
    virtual void setWheelLateralTireForceFunction();
    virtual TireFunctionDesc getWheelLateralTireForceFunction();
    virtual void setWheelLngImpulse();
    virtual f32 getWheelLngImpulse();
    virtual void setWheelAxleVelocity();
    virtual f32 getWheelAxleVelocity();
    virtual int getContact();
    virtual int getNvConvexMesh();
    virtual int getNvConvexMeshConst();
    virtual void setConvexMesh();
    virtual int getConvexMesh();
    virtual int getNvTriangleMesh();
    virtual int getNvTriangleMeshConst();
    virtual void setTriangleMesh();
    virtual int getTriangleMesh();
    virtual int mapPageInstance();
    virtual void unmapPageInstance();
    virtual int isPageInstanceMapped();
    virtual int getMeshFlags() const; // height field shape members
    virtual void setMeshFlags(NxU32);
    virtual int getTriangle(NxVec3*, NxVec3*, u32*, u32, int); // three vertices, optional edge vertices, optional flags
    virtual int overlapAABBTriangles(NxBounds3, u32, u32&, const u32*&) const; // bounds, flags, out count, out list
    virtual int overlapAABBTrianglesAsync();
    virtual f32 getScale();
    virtual void setScale();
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
    virtual Shape** getNvShapesConst(); // compound: the child array's begin
    virtual Shape** getNvShapes(); // compound: the child array
    virtual int getNbShapes(); // compound: the child count
    virtual void moveToCompound(Shape*); // compound: adds a child
    virtual ~Shape(); // deleting destructor
    virtual void visualize();
    virtual void poseChangeNotify(int); // builds the pose from the actor and updates the shape
    virtual void setAbsPose(NxMat34*, int); // sets the absolute pose
    virtual bool getFlag(u32); // tests a mask against the shape flags
    virtual u16 getCollisionGroup(); // the collision group
    virtual int getActorPublicFlags(); // the actor's public flags
    virtual bool isTrigger(); // any of the first three shape flags set
    virtual NxMat34* getAbsPose(); // &mAbsPose
    virtual NxMat34* getPreviousAbsPose(); // &mPreviousAbsPose
    virtual void computeLocalBounds(NxBounds3*) = 0; // local-space bounds
    virtual void computeWorldBounds(NxBounds3*) = 0; // world-space bounds
    virtual void computeLocalSphere(NxSphere*) = 0; // local bounding sphere

  CompoundShape* mCompound; // the compound holding this shape
  int mPrevPoseStamp;            // the scene's time stamp - 1
  NxMat34 mAbsPose;        // identity
  NxMat34 mPreviousAbsPose;        // identity
  NxMat34 mLocalPose;        // local pose
  int mNpShape;
  int mNxShape;
  int mActorInterface;
  NxVec3 mBoundsMin;
  NxVec3 mBoundsMax;
  int mBroadPhase;
  u8 mPrunable[0x2C];       // the shape's prunable
  Body* mBody; // the actor
  Scene* mScene;
  NxGroupsMask mGroupsMask; // groups mask
  int mType;          // 0x7FFFFFFF until set
  int mId;
  int mActorPublicFlags;
  u16 mGroup;
  u16 mActorGroup;
  u16 mMaterialIndex;
  u16 mUpdateFlags;          // 0xE in the constructor
  u16 mShapeFlags;
  u16 pad_11E;
  f32 mSkinWidth;
  int mCCDSkeleton;
};

#endif
