// NpD6Joint: the D6 joint implementation (interface NxD6Joint). Layout: NxJoint, then NpJoint; size 0x28, no own
// members. The core joint is NpJoint::mCoreJoint.
#ifndef PHYSX_NPD6JOINT_H
#define PHYSX_NPD6JOINT_H

#include "physx/NxD6Joint.h"
#include "physx/NpJoint.h"

class CoreJoint;   // core joint

class NpD6Joint : public NxD6Joint, public NpJoint {
public:
    static void* operator new(unsigned long, int);   // defined inline in NpScene.cpp
    static void operator delete(void*);   // defined inline in NpD6Joint.cpp
    NpD6Joint(u32);   // the user data
    virtual ~NpD6Joint();
    virtual void getActors(NxActor**, NxActor**);
    virtual void setGlobalAnchor(const NxVec3&);
    virtual void setGlobalAxis(const NxVec3&);
    virtual NxVec3 getGlobalAnchor();
    virtual NxVec3 getGlobalAxis() const;
    virtual int getState();
    virtual void setBreakable(f32, f32);
    virtual void getBreakable(f32&, f32&);
    virtual void setLimitPoint(NxVec3&, int);
    virtual bool getLimitPoint(NxVec3&);
    virtual bool addLimitPlane(NxVec3&, NxVec3&);
    virtual void purgeLimitPlanes();
    virtual void resetLimitPlaneIterator();
    virtual bool hasMoreLimitPlanes();
    virtual bool getNextLimitPlane(NxVec3&, f32&);
    virtual int getType();
    virtual void setName(char*);
    virtual char* getName();
    virtual NxScene* getScene();
    virtual void loadFromDesc(const NpD6JointDesc&);
    virtual void saveToDesc(NpD6JointDesc&);
    virtual void setDrivePosition(NxVec3&);
    virtual void setDriveOrientation(NxQuat&);
    virtual void setDriveLinearVelocity(NxVec3&);
    virtual void setDriveAngularVelocity(const NxVec3&);

    // secondary group: thunks; then the own methods
    virtual void setNvJoint(CoreJoint*);   // stores the core joint (NpJoint::mCoreJoint) and the interface's copy
    virtual void onJointChanged();   // override of NpJoint::onJointChanged, empty
};

#endif
