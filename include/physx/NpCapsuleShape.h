// NpCapsuleShape: the capsule shape implementation behind the NxCapsuleShape interface.
#ifndef PHYSX_NPCAPSULESHAPE_H
#define PHYSX_NPCAPSULESHAPE_H

#include "physx/NxCapsuleShape.h"
#include "physx/NpShape.h"
#include "physx/NxUserAllocator.h"

class NxCapsule;
class NpShapeDesc;   // shape descriptor base

class NpCapsuleShape : public NxCapsuleShape, public NpShape {
public:
    NpCapsuleShape();
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    bool loadDesc(const NpShapeDesc*);   // not virtual; the shape creation calls it right after the constructor; false deletes the shape
    static void operator delete(void*);   // the SDK allocator
    virtual ~NpCapsuleShape();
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
    virtual void setDimensions(f32, f32);
    virtual void setRadius(f32);
    virtual f32 getRadius();
    virtual void setHeight(f32);
    virtual f32 getHeight() const;
    virtual void getWorldCapsule(NxCapsule&) const;
    virtual void saveToDesc(NpCapsuleShapeDesc&) const;

    // the secondary base's overrides
    virtual void setNvShape(Shape*);   // the core shape
    virtual bool checkOverlapCapsule(NxCapsule&);   // forwards to the core shape
    virtual bool addTensorContribution(void*) const;   // override of NpShape::addTensorContribution; returns 1

};

#endif
