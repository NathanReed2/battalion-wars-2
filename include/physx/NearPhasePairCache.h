// NearPhasePairCache: the narrow phase's record of two touching shapes: the pair's contact stream and its
// contact patches (the first embedded, the others in an array). The contact generators take it by reference;
// each shape instance pair holds one.
#ifndef PHYSX_NEARPHASEPAIRCACHE_H
#define PHYSX_NEARPHASEPAIRCACHE_H

#include "physx/ContactStream.h"
#include "physx/Joint.h"
#include "physx/NxArray.h"
#include "physx/NxVec3.h"
#include "physx/px_types.h"

class AxisConstraintPool;  // NPhaseCoreSingle::processGroupToAxisConstraints passes it on
class Body;   // the actor of a shape (Body.h)
class Shape;  // the core shape
class Scene;

class NearPhasePairCache {
public:
    NearPhasePairCache(Shape* shape0, Shape* shape1);
    ~NearPhasePairCache();
    static void operator delete(void* block);  // defined inline in Joint.cpp
    // the separation before the point
    void addContact(Shape* shape0, Shape* shape1, f32 separation, const NxVec3& point,
                    const NxVec3& normal, u16 material0, u16 material1);
    void addContact(Shape* shape0, Shape* shape1, f32 separation, const NxVec3& point,
                    const NxVec3& normal, u16 material0, u16 material1, u32 feature0, u32 feature1);
    void refreshPatches(u32 timestamp);
    FrictionPatch* getPatch(unsigned int index);
    void processContacts(AxisConstraintPool& pool, Scene& scene, f32 frictionScale, f32 invDt);

  Shape* mShape0;
  Shape* mShape1;
  Body* mActor[2]; // the shapes' actors; addContact orders a contact's shapes by them
  ContactStream mContacts;
  u8 mBoxBoxSatCode;
  u8 pad_49;
  u16 mNumPatches;          // mPatch0 and the entries of mPatches
  FrictionPatch mPatch0;    // its pair cache is this pair
  NxArray<FrictionPatch*> mPatches;  // the patches after the first; the destructor frees them
  f32 mDroppedNormalImpulse;               // the dropped patches' normal impulses summed
  u32 mTimestamp;           // the scene's time stamp at the last refreshPatches; a patch survives only consecutive steps
};

#endif
