// The secondary base of the two joint implementations: the actors from the description, the core joint.
// initFromDescription takes the name and the actors from the joint description; the joints' setNvJoint stores the core joint.
// Size 0x1C.
#ifndef PHYSX_NPJOINT_H
#define PHYSX_NPJOINT_H

#include "physx/ReadWriteMutex.h"

class NxActor;   // actor
class CoreJoint;   // core joint

class NpJoint : public ReadWriteMutex {
public:
    NpJoint();
    virtual ~NpJoint();
    virtual void initFromDescription(void*);         // the joint description
    void wakeUp();
    virtual void onJointChanged();              // empty; out of line

  NxActor* mActor0;    // set from the description; getActors returns it
  NxActor* mActor1;    // set from the description; getActors returns it
  CoreJoint* mCoreJoint;    // the joints' setNvJoint stores the core joint
  u32 mLimitPlaneCount;    // zeroed
};

#endif
