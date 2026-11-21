// The common base of the joint interfaces.
#ifndef PHYSX_NXJOINT_H
#define PHYSX_NXJOINT_H

#include "physx/px_types.h"

class NxVec3;
class NxActor;
class NxScene;

// No table of its own: methods 1-19 are the same code in every implementation.
class NxJoint {
public:
    NxJoint() : userData(0), appData(0) {}
    virtual ~NxJoint() {}
    virtual void getActors(NxActor**, NxActor**) = 0;
    virtual void setGlobalAnchor(const NxVec3&) = 0;
    virtual void setGlobalAxis(const NxVec3&) = 0;
    virtual NxVec3 getGlobalAnchor() = 0;
    virtual NxVec3 getGlobalAxis() const = 0;
    virtual int getState() = 0;
    virtual void setBreakable(f32, f32) = 0;
    virtual void getBreakable(f32&, f32&) = 0;
    virtual void setLimitPoint(NxVec3&, int) = 0;
    virtual bool getLimitPoint(NxVec3&) = 0;
    virtual bool addLimitPlane(NxVec3&, NxVec3&) = 0;
    virtual void purgeLimitPlanes() = 0;
    virtual void resetLimitPlaneIterator() = 0;
    virtual bool hasMoreLimitPlanes() = 0;
    virtual bool getNextLimitPlane(NxVec3&, f32&) = 0;
    virtual int getType() = 0;
    virtual void setName(char*) = 0;                                 // the shapes' name table
    virtual char* getName() = 0;
    virtual NxScene* getScene() = 0;                           // the first actor's scene

  u32 userData;    // the user data; loadFromDesc stores the description's
  u32 appData;
};

#endif
