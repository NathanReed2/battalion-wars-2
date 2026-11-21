// The actor interface.
// The implementation embeds the core actor and keeps its body pointer.
// (here 90 virtuals: the sleep energy pair, linearSweep and getCompartment are absent).
#ifndef PHYSX_NXACTOR_H
#define PHYSX_NXACTOR_H

#include "physx/px_types.h"

class NxVec3;
class NxQuat;
class NxMat33;
class NxMat34;
class NxScene;          // scene interface
class NxShapeInterface;      // shape interface base
class NpShapeDesc;          // shape descriptor base
class NxActorDescBase;         // actor descriptor
class NpBodyDesc;         // body descriptor

class NxActor {
public:
    NxActor() : userData(0) {}
    virtual ~NxActor() {}
    virtual NxScene* getScene() = 0;
    virtual void saveToDesc(NxActorDescBase*) = 0;
    virtual void setName(char*) = 0;
    virtual char* getName() = 0;
    virtual void setGlobalPose(const NxMat34*) = 0;
    virtual void setGlobalPosition(const NxVec3*) = 0;
    virtual void setGlobalOrientation(const NxMat33*) = 0;
    virtual void setGlobalOrientationQuat(const NxQuat*) = 0;
    virtual NxMat34 getGlobalPose() = 0;
    virtual NxVec3 getGlobalPosition() = 0;
    virtual NxMat33 getGlobalOrientation() = 0;
    virtual NxQuat getGlobalOrientationQuat() = 0;
    virtual void moveGlobalPose(const NxMat34*) = 0;
    virtual void moveGlobalPosition(NxVec3*) = 0;
    virtual void moveGlobalOrientation(const NxMat33*) = 0;
    virtual void moveGlobalOrientationQuat(NxQuat*) = 0;
    virtual NxShapeInterface* createShape(NpShapeDesc*) = 0;
    virtual void releaseShape(NxShapeInterface*) = 0;
    virtual u32 getNbShapes() = 0;
    virtual NxShapeInterface** getShapes() = 0;
    virtual void setGroup(u16) = 0;
    virtual u16 getGroup() = 0;
    virtual void raiseActorFlag(u32) = 0;
    virtual void clearActorFlag(u32) = 0;
    virtual bool readActorFlag(u32) = 0;
    virtual bool isDynamic() = 0;
    virtual void setCMassOffsetLocalPose(const NxMat34*) = 0;
    virtual void setCMassOffsetLocalPosition(NxVec3*) = 0;
    virtual void setCMassOffsetLocalOrientation(const NxMat33*) = 0;
    virtual void setCMassOffsetGlobalPose(const NxMat34*) = 0;
    virtual void setCMassOffsetGlobalPosition(const NxVec3*) = 0;
    virtual void setCMassOffsetGlobalOrientation(const NxMat33*) = 0;
    virtual void setCMassGlobalPose(NxMat34*) = 0;
    virtual void setCMassGlobalPosition(const NxVec3*) = 0;
    virtual void setCMassGlobalOrientation(const NxMat33*) = 0;
    virtual NxMat34 getCMassLocalPose() = 0;
    virtual NxVec3 getCMassLocalPosition() = 0;
    virtual NxMat33 getCMassLocalOrientation() = 0;
    virtual NxMat34 getCMassGlobalPose() = 0;
    virtual NxVec3 getCMassGlobalPosition() = 0;
    virtual NxMat33 getCMassGlobalOrientation() = 0;
    virtual void setMass(f32) = 0;
    virtual f32 getMass() = 0;
    virtual void setMassSpaceInertiaTensor(NxVec3*) = 0;
    virtual NxVec3 getMassSpaceInertiaTensor() = 0;
    virtual NxMat33 getGlobalInertiaTensor() = 0;
    virtual NxMat33 getGlobalInertiaTensorInverse() = 0;
    virtual void updateMassFromShapes(f32, f32) = 0;
    virtual void setLinearDamping(f32) = 0;
    virtual f32 getLinearDamping() = 0;
    virtual void setAngularDamping(f32) = 0;
    virtual f32 getAngularDamping() = 0;
    virtual void setLinearVelocity(const NxVec3*) = 0;
    virtual void setAngularVelocity(const NxVec3*) = 0;
    virtual NxVec3 getLinearVelocity() = 0;
    virtual NxVec3 getAngularVelocity() = 0;
    virtual void setMaxAngularVelocity(f32) = 0;
    virtual f32 getMaxAngularVelocity() = 0;
    virtual void setCCDMotionThreshold(f32) = 0;
    virtual f32 getCCDMotionThreshold() = 0;
    virtual void setLinearMomentum(NxVec3*) = 0;
    virtual void setAngularMomentum(NxVec3*) = 0;
    virtual NxVec3 getLinearMomentum() = 0;
    virtual NxVec3 getAngularMomentum() = 0;
    virtual void addForceAtPos(const NxVec3*, const NxVec3*, int) = 0;
    virtual void addForceAtLocalPos(NxVec3*, NxVec3*, int) = 0;
    virtual void addLocalForceAtPos(NxVec3*, NxVec3*, int) = 0;
    virtual void addLocalForceAtLocalPos(NxVec3*, NxVec3*, int) = 0;
    virtual void addForce(const NxVec3*, int) = 0;
    virtual void addLocalForce(NxVec3*, int) = 0;
    virtual void addTorque(const NxVec3*, int) = 0;
    virtual void addLocalTorque(const NxVec3*, int) = 0;
    virtual f32 computeKineticEnergy() = 0;   // 0 without a body
    virtual NxVec3 getPointVelocity(const NxVec3*) = 0;
    virtual NxVec3 getLocalPointVelocity(const NxVec3*) = 0;
    virtual bool isGroupSleeping() const = 0;   // true without a body
    virtual bool isSleeping() = 0;   // true without a body
    virtual f32 getSleepLinearVelocity() = 0;
    virtual void setSleepLinearVelocity(f32) = 0;
    virtual f32 getSleepAngularVelocity() = 0;
    virtual void setSleepAngularVelocity(f32) = 0;
    virtual void wakeUp(f32) = 0;
    virtual void putToSleep() = 0;
    virtual void raiseBodyFlag(u32) = 0;
    virtual void clearBodyFlag(u32) = 0;
    virtual bool readBodyFlag(u32) = 0;
    virtual bool saveBodyToDesc(NpBodyDesc*) = 0;
    virtual void setSolverIterationCount(u32) = 0;
    virtual u32 getSolverIterationCount() = 0;

  void* userData;  // the user data
};

#endif
