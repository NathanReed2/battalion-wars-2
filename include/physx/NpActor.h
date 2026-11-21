// NpActor: the actor implementation of NxActor: the interface, a ReadWriteMutex and the embedded core actor.
#ifndef PHYSX_NPACTOR_H
#define PHYSX_NPACTOR_H

#include "physx/NxActor.h"
#include "physx/ReadWriteMutex.h"
#include "physx/NxMat33.h"
#include "physx/NxVec3.h"
#include "physx/Actor.h"

class NvScene;   // core scene (Scene.h)
class BodyState;   // the body the slots forward to (BodyState.h)
class NpActor;
class NxShapeInterface;   // shape interface base

class NpActor : public NxActor, public ReadWriteMutex {
public:
    NpActor(NvScene*);
    virtual ~NpActor();
    static void* operator new(unsigned long, int);   // defined inline in NpScene.cpp
    static void operator delete(void*);   // defined inline in NpActor.cpp
    virtual NxScene* getScene();
    virtual void saveToDesc(NxActorDescBase*);
    virtual void setName(char*);
    virtual char* getName();
    virtual void setGlobalPose(const NxMat34*);
    virtual void setGlobalPosition(const NxVec3*);
    virtual void setGlobalOrientation(const NxMat33*);
    virtual void setGlobalOrientationQuat(const NxQuat*);
    virtual NxMat34 getGlobalPose();
    virtual NxVec3 getGlobalPosition();
    virtual NxMat33 getGlobalOrientation();
    virtual NxQuat getGlobalOrientationQuat();
    virtual void moveGlobalPose(const NxMat34*);
    virtual void moveGlobalPosition(NxVec3*);
    virtual void moveGlobalOrientation(const NxMat33*);
    virtual void moveGlobalOrientationQuat(NxQuat*);
    virtual NxShapeInterface* createShape(NpShapeDesc*);
    virtual void releaseShape(NxShapeInterface*);
    virtual u32 getNbShapes();
    virtual NxShapeInterface** getShapes();
    virtual void setGroup(u16);
    virtual u16 getGroup();
    virtual void raiseActorFlag(u32);
    virtual void clearActorFlag(u32);
    virtual bool readActorFlag(u32);
    virtual bool isDynamic();
    virtual void setCMassOffsetLocalPose(const NxMat34*);
    virtual void setCMassOffsetLocalPosition(NxVec3*);
    virtual void setCMassOffsetLocalOrientation(const NxMat33*);
    virtual void setCMassOffsetGlobalPose(const NxMat34*);
    virtual void setCMassOffsetGlobalPosition(const NxVec3*);
    virtual void setCMassOffsetGlobalOrientation(const NxMat33*);
    virtual void setCMassGlobalPose(NxMat34*);
    virtual void setCMassGlobalPosition(const NxVec3*);
    virtual void setCMassGlobalOrientation(const NxMat33*);
    virtual NxMat34 getCMassLocalPose();
    virtual NxVec3 getCMassLocalPosition();
    virtual NxMat33 getCMassLocalOrientation();
    virtual NxMat34 getCMassGlobalPose();
    virtual NxVec3 getCMassGlobalPosition();
    virtual NxMat33 getCMassGlobalOrientation();
    virtual void setMass(f32);
    virtual f32 getMass();
    virtual void setMassSpaceInertiaTensor(NxVec3*);
    virtual NxVec3 getMassSpaceInertiaTensor();
    virtual NxMat33 getGlobalInertiaTensor();
    virtual NxMat33 getGlobalInertiaTensorInverse();
    virtual void updateMassFromShapes(f32, f32);
    virtual void setLinearDamping(f32);
    virtual f32 getLinearDamping();
    virtual void setAngularDamping(f32);
    virtual f32 getAngularDamping();
    virtual void setLinearVelocity(const NxVec3*);
    virtual void setAngularVelocity(const NxVec3*);
    virtual NxVec3 getLinearVelocity();
    virtual NxVec3 getAngularVelocity();
    virtual void setMaxAngularVelocity(f32);
    virtual f32 getMaxAngularVelocity();
    virtual void setCCDMotionThreshold(f32);
    virtual f32 getCCDMotionThreshold();
    virtual void setLinearMomentum(NxVec3*);
    virtual void setAngularMomentum(NxVec3*);
    virtual NxVec3 getLinearMomentum();
    virtual NxVec3 getAngularMomentum();
    virtual void addForceAtPos(const NxVec3*, const NxVec3*, int);
    virtual void addForceAtLocalPos(NxVec3*, NxVec3*, int);
    virtual void addLocalForceAtPos(NxVec3*, NxVec3*, int);
    virtual void addLocalForceAtLocalPos(NxVec3*, NxVec3*, int);
    virtual void addForce(const NxVec3*, int);
    virtual void addLocalForce(NxVec3*, int);
    virtual void addTorque(const NxVec3*, int);
    virtual void addLocalTorque(const NxVec3*, int);
    virtual f32 computeKineticEnergy();
    virtual NxVec3 getPointVelocity(const NxVec3*);
    virtual NxVec3 getLocalPointVelocity(const NxVec3*);
    virtual bool isGroupSleeping() const;
    virtual bool isSleeping();
    virtual f32 getSleepLinearVelocity();
    virtual void setSleepLinearVelocity(f32);
    virtual f32 getSleepAngularVelocity();
    virtual void setSleepAngularVelocity(f32);
    virtual void wakeUp(f32);
    virtual void putToSleep();
    virtual void raiseBodyFlag(u32);
    virtual void clearBodyFlag(u32);
    virtual bool readBodyFlag(u32);
    virtual bool saveBodyToDesc(NpBodyDesc*);
    virtual void setSolverIterationCount(u32);
    virtual u32 getSolverIterationCount();

  Actor mCoreActor;    // the embedded core actor
};

#endif
