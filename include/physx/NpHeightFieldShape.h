// NpHeightFieldShape: the height-field shape implementation of NxHeightFieldShape: the interface, then NpShape
// (the core shape and the actor).
#ifndef PHYSX_NPHEIGHTFIELDSHAPE_H
#define PHYSX_NPHEIGHTFIELDSHAPE_H

#include "physx/NxHeightFieldShape.h"
#include "physx/NpShape.h"
#include "physx/NxUserAllocator.h"

class NxCapsule;
class NpShapeDesc;   // the shape descriptor

class NpHeightFieldShape : public NxHeightFieldShape, public NpShape {
public:
    NpHeightFieldShape();
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    bool loadDesc(const NpShapeDesc*);   // not virtual; the shape creation calls it right after the constructor, false deletes the shape
    static void operator delete(void*);   // frees through the SDK allocator; defined inline in the unit's source
    virtual ~NpHeightFieldShape();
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
    virtual void saveToDesc(NpHeightFieldShapeDesc&) const;
    virtual NpHeightField* getHeightField() const;
    virtual f32 getHeightScale() const;
    virtual f32 getRowScale() const;
    virtual f32 getColumnScale() const;
    virtual void setHeightScale(f32);
    virtual void setRowScale(f32);
    virtual void setColumnScale(f32);
    virtual int getTriangle(NxVec3*, NxVec3*, u32*, u32, int);
    virtual int overlapAABBTriangles(NxBounds3, u32, u32&, const u32*&) const;
    virtual int isShapePointOnHeightField(f32, f32);
    virtual f32 getHeightAtShapePoint(f32, f32);
    virtual int getMaterialAtShapePoint(f32, f32);
    virtual NxVec3 getNormalAtShapePoint(f32, f32) const;
    virtual NxVec3 getSmoothNormalAtShapePoint(f32, f32) const;

    // NpShape's virtuals follow; then the shape's own
    virtual void setNvShape(Shape*);  // sets the core shape
    virtual bool checkOverlapCapsule(NxCapsule&);  // forwards to the core shape
    virtual bool addTensorContribution(void*) const;  // returns 1
    virtual u16 getMaterialIndexHighBits() const;  // forwards to the core shape
    virtual u16 getHoleMaterial() const;  // forwards to the core shape
    virtual int getMeshFlags() const;  // forwards to the core shape
    virtual void setMaterialIndexHighBits(u16);  // forwards to the core shape under the lock
    virtual void setHoleMaterial(u16);  // forwards to the core shape under the lock
    virtual void setMeshFlags(u32);  // forwards to the core shape under the lock

};

#endif
