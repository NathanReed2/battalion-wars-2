// Base of the objects the pool creates and of the physics wrapper cAgeiaBody.
#ifndef GAME_CPHYSICSBODY_H
#define GAME_CPHYSICSBODY_H

#include "game/gtypes.h"
#include "game/sVector3.h"
#include "game/sVector4.h"

class cAgeiaShape;
class cPhysicsShape;

class cPhysicsBody {
public:
    cPhysicsBody(void* owner);
    virtual void releaseActor() = 0;
    virtual ~cPhysicsBody();
    virtual void setLinearVelocity(f32, f32, f32) = 0;
    virtual void setLinearVelocityVec3(const sVector3*) = 0;
    virtual void setLinearVelocityVec4(const sVector3*) = 0;
    virtual void getLinearVelocity(sVector3*) = 0;
    virtual void getLinearVelocityVec3(sVector3*) = 0;
    virtual void getLinearVelocityVec4(sVector3*) = 0;
    virtual void setAngularVelocity(f32, f32, f32) = 0;
    virtual void setAngularVelocityVec3(const sVector3*) = 0;
    virtual void setAngularVelocityVec4(const sVector3*) = 0;
    virtual void getAngularVelocity(sVector3*) = 0;
    virtual void getAngularVelocityVec3(sVector3*) = 0;
    virtual void getAngularVelocityVec4(sVector4*) = 0;
    virtual void setUserData(int) = 0;
    virtual void setPosition(f32, f32, f32) = 0;
    virtual void setPositionVec3(const sVector3*) = 0;
    virtual void setPositionVec4(const sVector3*) = 0;
    virtual sVector3 getPosition() = 0;
    virtual void getPositionVec4(sVector4*) = 0;
    virtual void getPositionVec3(sVector3*) = 0;
    virtual void setOrientationMatrix(const f32*) = 0;
    virtual void setOrientationAxisAngle(const f32*) = 0;
    virtual void getPose(f32*) = 0;
    virtual void setPose(const f32*) = 0;
    virtual void setKinematicPose(const f32*) = 0;
    virtual f32 getPitch() = 0;
    virtual void addForceAtPos(f32, f32, f32, f32, f32, f32) = 0;
    virtual void addForce(f32, f32, f32) = 0;
    virtual void setForce() = 0;
    virtual void getForce(sVector4*) = 0;
    virtual void addTorque(f32, f32, f32) = 0;
    virtual void addLocalTorque(f32, f32, f32) = 0;
    virtual void setTorque() = 0;
    virtual void getTorque(sVector4*) = 0;
    virtual f32 getYaw() = 0;
    virtual void setBoxMass(f32, f32, f32, f32) = 0;
    virtual void setSphereMass(f32, f32) = 0;
    virtual void setCapsuleMass(f32, f32, f32, int) = 0;
    virtual void addShape(cPhysicsShape*) = 0;   // a shape wrapper by its base class
    virtual void setEnabled() = 0;
    virtual void setCollisionEnabled(int) = 0;
    virtual void setSolverIterationCount(int) = 0;
    virtual int getShapeCount() = 0;
    static void operator delete(void* object);

  void* mpOwner;
  s32 mUserData;
};

#endif
