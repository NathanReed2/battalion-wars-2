// The physics actor that cAgeiaBody wraps: only the virtuals the body calls have a signature;
// the others are named after NpActor's table and keep it in order.
// Vectors come back by value, matrices as rows of three floats.
#ifndef GAME_CAGEIAACTORINTERFACE_H
#define GAME_CAGEIAACTORINTERFACE_H

#include "game/gtypes.h"
#include "game/sVector3.h"
#include "game/sVector4.h"

struct sActorMat33 {
    f32 m[9];
};

struct sActorMat34 {
    sActorMat34() {                             // identity, zero position
        m[11] = 0.0f;
        m[10] = 0.0f;
        m[9] = 0.0f;
        m[0] = 1.0f;
        m[1] = 0.0f;
        m[2] = 0.0f;
        m[3] = 0.0f;
        m[4] = 1.0f;
        m[5] = 0.0f;
        m[6] = 0.0f;
        m[7] = 0.0f;
        m[8] = 1.0f;
    }

    f32 m[12];
};

class cAgeiaActorInterface {
public:
    virtual void destroy();
    virtual void getScene();
    virtual void saveToDesc(sActorMat34* matrix);
    virtual void setName();
    virtual void getName();
    virtual void setGlobalPose(const sActorMat34* matrix);
    virtual void setGlobalPosition(const sVector3* position);
    virtual void setGlobalOrientation(const sActorMat33* orientation);
    virtual void setGlobalOrientationQuat(const sVector4* orientation);                    // quaternion x, y, z, w
    virtual sActorMat34 getGlobalPose();                                        // pose, rotation then position
    virtual sVector3 getGlobalPosition();                                          // position
    virtual sActorMat33 getGlobalOrientation();                                       // orientation
    virtual void getGlobalOrientationQuat();
    virtual void moveGlobalPose(const sActorMat34* pose);
    virtual void moveGlobalPosition();
    virtual void moveGlobalOrientation();
    virtual void moveGlobalOrientationQuat();
    virtual class cEngineShape* createShape(class NxShapeDesc* shape);        // adds a shape, returns the engine's
    virtual void releaseShape();
    virtual int getNbShapes();
    virtual class cEngineShape** getShapes();                              // the actor's shapes
    virtual void setGroup(int flag);                                      // given the wrapper's mActorGroup
    virtual void getGroup();
    virtual void raiseActorFlag(int index);
    virtual void clearActorFlag(int index);
    virtual void readActorFlag();
    virtual int isDynamic();                                               // non-zero while the actor can be moved
    virtual void setCMassOffsetLocalPose();
    virtual void setCMassOffsetLocalPosition();
    virtual void setCMassOffsetLocalOrientation();
    virtual void setCMassOffsetGlobalPose();
    virtual void setCMassOffsetGlobalPosition();
    virtual void setCMassOffsetGlobalOrientation();
    virtual void setCMassGlobalPose();
    virtual void setCMassGlobalPosition();
    virtual void setCMassGlobalOrientation();
    virtual void getCMassLocalPose();
    virtual void getCMassLocalPosition();
    virtual void getCMassLocalOrientation();
    virtual void getCMassGlobalPose();
    virtual void getCMassGlobalPosition();
    virtual void getCMassGlobalOrientation();
    virtual void setMass();
    virtual void getMass();
    virtual void setMassSpaceInertiaTensor();
    virtual void getMassSpaceInertiaTensor();
    virtual void getGlobalInertiaTensor();
    virtual void getGlobalInertiaTensorInverse();
    virtual void updateMassFromShapes();
    virtual void setLinearDamping();
    virtual void getLinearDamping();
    virtual void setAngularDamping();
    virtual void getAngularDamping();
    virtual void setLinearVelocity(const sVector3* force);
    virtual void setAngularVelocity(const sVector3* torque);
    virtual sVector3 getLinearVelocity();
    virtual sVector3 getAngularVelocity();
    virtual void setMaxAngularVelocity();
    virtual void getMaxAngularVelocity();
    virtual void setCCDMotionThreshold();
    virtual void getCCDMotionThreshold();
    virtual void setLinearMomentum();
    virtual void setAngularMomentum();
    virtual void getLinearMomentum();
    virtual void getAngularMomentum();
    virtual void addForceAtPos(const sVector3* a, const sVector3* b, int flag);
    virtual void addForceAtLocalPos();
    virtual void addLocalForceAtPos();
    virtual void addLocalForceAtLocalPos();
    virtual void addForce(const sVector3* v, int flag);
    virtual void addLocalForce();
    virtual void addTorque(const sVector3* v, int flag);
    virtual void addLocalTorque(const sVector3* v, int flag);
    virtual void computeKineticEnergy();
    virtual void getPointVelocity();
    virtual void getLocalPointVelocity();
    virtual void isGroupSleeping();
    virtual void isSleeping();
    virtual void getSleepLinearVelocity();
    virtual void setSleepLinearVelocity();
    virtual void getSleepAngularVelocity();
    virtual void setSleepAngularVelocity();
    virtual void wakeUp();
    virtual void putToSleep();
    virtual void raiseBodyFlag(int flag);
    virtual void clearBodyFlag();
    virtual int readBodyFlag(int flag);                                       // non-zero when the flag is set
    virtual void saveBodyToDesc();
    virtual void setSolverIterationCount();

    void setUserData(int value);
    int getUserData();

  int mUserData;
};

#endif
