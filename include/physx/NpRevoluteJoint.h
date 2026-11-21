// NpRevoluteJoint: the revolute joint implementation behind the NxRevoluteJoint interface; no members of its own.
// The core joint is NpJoint::mCoreJoint.
#ifndef PHYSX_NPREVOLUTEJOINT_H
#define PHYSX_NPREVOLUTEJOINT_H

#include "physx/NxRevoluteJoint.h"
#include "physx/NpJoint.h"

class CoreJoint;   // core joint

class NpRevoluteJoint : public NxRevoluteJoint, public NpJoint {
public:
    NpRevoluteJoint(u32);   // the user data (from the description)
    static void* operator new(unsigned long, int);   // the SDK allocator
    static void operator delete(void*);   // the SDK allocator
    virtual ~NpRevoluteJoint();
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
    virtual void loadFromDesc(const NpRevoluteJointDesc&);
    virtual void saveToDesc(NpRevoluteJointDesc&);
    virtual void setLimits(const NxJointLimitPairDesc&);
    virtual bool getLimits(NxJointLimitPairDesc&);
    virtual void setMotor(const NxMotorDesc&);
    virtual bool getMotor(NxMotorDesc&);
    virtual void setSpring(NxSpringDesc&);
    virtual bool getSpring(NxSpringDesc&);
    virtual f32 getAngle();
    virtual f32 getVelocity();
    virtual void setFlags(int);
    virtual int getFlags();
    virtual void setProjectionMode(int);
    virtual int getProjectionMode();

    // the secondary base's overrides
    virtual void setNvJoint(CoreJoint*);   // the core joint
    virtual void onJointChanged();   // override of NpJoint::onJointChanged, empty
};

#endif
