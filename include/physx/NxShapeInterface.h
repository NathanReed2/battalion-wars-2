// NxShapeInterface: the common base of the five shape interfaces (NxShape).
#ifndef PHYSX_NXSHAPEINTERFACE_H
#define PHYSX_NXSHAPEINTERFACE_H

#include "physx/px_types.h"
#include "physx/NxGroupsMask.h"   // the group mask: the same four words as the core shape's

class NxVec3;
class NxMat33;
class NxMat34;
class NxBounds3;
class NxRay;
class NxSphere;
class NxBox;
class NxActor;
class Shape;   // core shape (Shape.h)
struct NxCCDSkeleton;
struct NxRaycastHit;

// The shape interface; the implementations forward each method to their core shape under the scene lock.
class NxShapeInterface {
public:
    NxShapeInterface() : userData(0), mNvShape(0) {}
    virtual ~NxShapeInterface() {}
    virtual NxActor* getActor() = 0;
    virtual void setGroup(u16) = 0;
    virtual u16 getGroup() = 0;
    virtual void getWorldBounds(NxBounds3&) = 0;
    virtual void setFlag(int, int) = 0;                                    // sets or clears the bits in the core shape's flags
    virtual bool getFlag(int) const = 0;
    virtual void setLocalPose(NxMat34&) = 0;
    virtual void setLocalPosition(NxVec3&) = 0;
    virtual void setLocalOrientation(NxMat33&) = 0;
    virtual NxMat34 getLocalPose() const = 0;
    virtual NxVec3 getLocalPosition() = 0;
    virtual NxMat33 getLocalOrientation() = 0;
    virtual void setGlobalPose(NxMat34&) = 0;
    virtual void setGlobalPosition(const NxVec3&) = 0;
    virtual void setGlobalOrientation(const NxMat33&) = 0;
    virtual NxMat34 getGlobalPose() = 0;
    virtual NxVec3 getGlobalPosition() const = 0;
    virtual NxMat33 getGlobalOrientation() const = 0;
    virtual void setMaterial(u16) = 0;
    virtual u16 getMaterial() = 0;
    virtual void setSkinWidth(f32) = 0;
    virtual f32 getSkinWidth() = 0;
    virtual int getType() = 0;
    virtual void setCCDSkeleton(NxCCDSkeleton*) = 0;                            // null allowed
    virtual NxCCDSkeleton* getCCDSkeleton() = 0;                                // the skeleton of the core shape, or 0
    virtual void setName(char*) = 0;
    virtual char* getName() = 0;
    virtual bool raycast(NxRay&, int, NxRaycastHit&, int, f32) = 0;
    virtual bool checkOverlapSphere(NxSphere&) = 0;
    virtual bool checkOverlapOBB(NxBox&) = 0;
    virtual bool checkOverlapAABB(NxBounds3&) = 0;
    virtual void setGroupsMask(NxGroupsMask&) = 0;
    virtual NxGroupsMask getGroupsMask() = 0;

  u32 userData;    // user data, passed to the descriptor save
  Shape* mNvShape;    // the core shape
};

#endif
