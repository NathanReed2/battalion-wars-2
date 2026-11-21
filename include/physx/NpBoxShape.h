// NpBoxShape: the box shape implementation (interface NxBoxShape).
// Layout: the interface, then NpShape (core shape, actor); size 0x28.
#ifndef PHYSX_NPBOXSHAPE_H
#define PHYSX_NPBOXSHAPE_H

#include "physx/NxBoxShape.h"
#include "physx/NpShape.h"
#include "physx/NxUserAllocator.h"

class NxCapsule;
class NpShapeDesc;   // shape descriptor base

class NpBoxShape : public NxBoxShape, public NpShape {
public:
    NpBoxShape();
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    bool loadDesc(const NpShapeDesc*);   // not virtual; the shape creation calls it right after the constructor and setNvShape, false deletes the shape
    static void operator delete(void*);   // frees through gPxAllocator; defined inline in the source
    virtual ~NpBoxShape();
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
    virtual void setDimensions(NxVec3&);
    virtual NxVec3 getDimensions() const;
    virtual void getWorldOBB(NxBox&) const;
    virtual void saveToDesc(NpBoxShapeDesc&) const;

    // secondary group: thunks (dtor, addTensorContribution), (onShapeChanged, not overridden); then the own methods
    virtual void setNvShape(Shape*);   // stores the core shape (NpShape::mCoreShape) and the interface's copy
    virtual bool checkOverlapCapsule(NxCapsule&);   // forwards to the core shape's checkOverlapCapsule
    virtual bool addTensorContribution(void*) const;   // override of NpShape::addTensorContribution; returns true

};

#endif
