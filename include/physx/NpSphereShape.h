// NpSphereShape: the sphere shape implementation (interface NxSphereShape).
// Layout: the interface, then NpShape (the core shape, the actor).
#ifndef PHYSX_NPSPHERESHAPE_H
#define PHYSX_NPSPHERESHAPE_H

#include "physx/NxSphereShape.h"
#include "physx/NpShape.h"
#include "physx/NxUserAllocator.h"

class NxCapsule;
class NpShapeDesc;   // the shape descriptor

class NpSphereShape : public NxSphereShape, public NpShape {
public:
    NpSphereShape();
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    bool loadDesc(const NpShapeDesc*);   // not virtual; the shape creation calls it right after the constructor, false deletes the shape
    static void operator delete(void*);   // defined inline in the unit's source
    virtual ~NpSphereShape();
    virtual NxActor* getActor();
    virtual void setGroup(u16);
    virtual u16 getGroup();
    virtual void getWorldBounds(NxBounds3&);
    virtual void setFlag(int, int);
    virtual bool getFlag(int) const;
    virtual void setLocalPose(NxMat34&);
    virtual void setLocalPosition(NxVec3&);
    virtual void setLocalOrientation(NxMat33&);
    virtual NxMat34 getLocalPose() const;
    virtual NxVec3 getLocalPosition();
    virtual NxMat33 getLocalOrientation();
    virtual void setGlobalPose(NxMat34&);
    virtual void setGlobalPosition(const NxVec3&);
    virtual void setGlobalOrientation(const NxMat33&);
    virtual NxMat34 getGlobalPose();
    virtual NxVec3 getGlobalPosition() const;
    virtual NxMat33 getGlobalOrientation() const;
    virtual void setMaterial(u16);
    virtual u16 getMaterial();
    virtual void setSkinWidth(f32);
    virtual f32 getSkinWidth();
    virtual int getType();
    virtual void setCCDSkeleton(NxCCDSkeleton*);
    virtual NxCCDSkeleton* getCCDSkeleton();
    virtual void setName(char*);
    virtual char* getName();
    virtual bool raycast(NxRay&, int, NxRaycastHit&, int, f32);
    virtual bool checkOverlapSphere(NxSphere&);
    virtual bool checkOverlapOBB(NxBox&);
    virtual bool checkOverlapAABB(NxBounds3&);
    virtual void setGroupsMask(NxGroupsMask&);
    virtual NxGroupsMask getGroupsMask();
    virtual void setRadius(f32);
    virtual f32 getRadius();
    virtual void getWorldSphere(NxSphere&) const;
    virtual void saveToDesc(NpSphereShapeDesc&) const;

    // the secondary group's thunks (destructor, NpShape members); then the own members
    virtual void setNvShape(Shape*);   // stores the core shape (NpShape::mCoreShape) and the interface's copy of it
    virtual bool checkOverlapCapsule(NxCapsule&);   // the core shape's checkOverlapCapsule
    virtual bool addTensorContribution(void*) const;   // NpShape's tensor contribution: returns 1

};

#endif
