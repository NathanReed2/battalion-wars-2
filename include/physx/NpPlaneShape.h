// NpPlaneShape: the plane shape implementation of NxPlaneShape: the interface, then NpShape (the core shape and
// the actor).
#ifndef PHYSX_NPPLANESHAPE_H
#define PHYSX_NPPLANESHAPE_H

#include "physx/NxPlaneShape.h"
#include "physx/NpShape.h"
#include "physx/NxUserAllocator.h"

class NxCapsule;
class NpShapeDesc;   // the shape descriptor

class NpPlaneShape : public NxPlaneShape, public NpShape {
public:
    NpPlaneShape();
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    bool loadDesc(const NpShapeDesc*);   // not virtual; the shape creation calls it right after the constructor, false deletes the shape
    virtual ~NpPlaneShape();
    static void operator delete(void*);   // defined inline in NpScene.cpp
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
    virtual void setPlane(const NxVec3&, f32);
    virtual void saveToDesc(NpPlaneShapeDesc&) const;
    virtual NxPlane getPlane() const;

    // NpShape's virtuals follow; then the shape's own
    virtual void setNvShape(Shape*);  // sets the core shape
    virtual bool checkOverlapCapsule(NxCapsule&);  // forwards to the core shape
    virtual bool addTensorContribution(void*) const;  // returns 0 (the other shapes return 1)

};

#endif
