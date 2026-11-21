// Actor: the core actor embedded in the actor implementation (Actor.cpp). No vtable.
// Constructor and destructor (the member destructor passes -1).
#ifndef PHYSX_ACTOR_H
#define PHYSX_ACTOR_H

#include "physx/px_types.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxVec3.h"

class NpActor;
class BodyState;       // the body (BodyState.h)
class NvScene;       // the core scene's secondary view (Scene.h)
class Shape;       // the core shape (Shape.h)

class NxShapeInterface;
class NpShapeDesc;       // the shape descriptor
struct NxActorDesc;     // the actor descriptor (NxActorDesc.h)

class Actor {
public:
    Actor(NvScene* scene);
    ~Actor();
    int loadDesc(const NxActorDesc* desc);
    Shape* createShape(NpShapeDesc* desc);
    Shape* createShapeFromDesc(const NpShapeDesc* desc);
    void releaseShape(Shape* shape);
    int updateMassFromShapes(f32 density, f32* totalMass, NxMat34* massLocalPose, NxVec3* diagInertia,
                             int keepCenter);
    u32 getNbShapes();
    Shape** getShapes();
    NxShapeInterface** getNxShapes() const;
    void setPublicFlags_API(u32 flags);
    void setGroup_API(u16 group);
    void wakeUp();
    int isForcedToSleep();                   // int: wakeUp tests it
    // the stored pose by reference
    const NxMat34& getActor2World() const { return mActor2World; }

  NpActor* mpNpActor;  // 0 in the constructor; the implementation stores `this`
  NvScene* mpScene;  // the constructor's argument
  BodyState* mpBody;  // the body
  Shape* mpShape;  // the shape: 0 in the constructor; a compound (type 9) holds the others
  void* mActorId;           // the actor id (from the scene)
  u32 mPublicFlags;             // flag bits
  int mForcedToSleepStamp;             // -1 in the constructor
  f32 mDensity;             // the density: the actor descriptor's, updateMassFromShapes' density
  u16 mGroup;             // the actor group
  u8 pad_22[2];
  u32 mContactReportFlags;             // 0 in the constructor
  NxMat34 mActor2World;         // the pose without a body: identity in the constructor
};

#endif
