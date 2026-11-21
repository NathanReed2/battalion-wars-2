// Wrapper of a physics actor; the engine object it holds does the work.
#ifndef GAME_CAGEIABODY_H
#define GAME_CAGEIABODY_H

#include "game/cPhysicsBody.h"
#include "game/cAgeiaActorInterface.h"
#include "game/sVector4.h"

class cAgeiaShape;

class cAgeiaSceneInterface {
public:
    virtual void destroyScene();
    virtual void saveToDesc();
    virtual void getInternal();
    virtual void setGravity();
    virtual void getGravity();
    virtual cAgeiaActorInterface* createActor(const struct sNewActorDesc* desc);    // makes an actor
    virtual void releaseActor(cAgeiaActorInterface* actor);        // takes the actor back
};

// The physics utility object (NxGetUtilLib hands it out): NxComputeBoxInertiaTensor turns four floats into a vector.
class NxUtilLib {
public:
    virtual void NxBoxContainsPoint();
    virtual void NxCreateBox();
    virtual void NxComputeBoxPlanes();
    virtual void NxComputeBoxPoints();
    virtual void NxComputeBoxVertexNormals();
    virtual void NxGetBoxEdges();
    virtual void NxGetBoxEdgesAxes();
    virtual void NxGetBoxTriangles();
    virtual void NxGetBoxLocalEdgeNormals();
    virtual void NxComputeBoxWorldEdgeNormal();
    virtual void NxComputeCapsuleAroundBox();
    virtual void NxIsBoxAInsideBoxB();
    virtual void NxGetBoxQuads();
    virtual void NxBoxVertexToQuad();
    virtual void NxComputeBoxAroundCapsule();
    virtual void NxSetFPUPrecision24();
    virtual void NxSetFPUPrecision53();
    virtual void NxSetFPUPrecision64();
    virtual void NxSetFPURoundingChop();
    virtual void NxSetFPURoundingUp();
    virtual void NxSetFPURoundingDown();
    virtual void NxSetFPURoundingNear();
    virtual void NxSetFPUExceptions();
    virtual void NxIntChop();
    virtual void NxIntFloor();
    virtual void NxIntCeil();
    virtual void NxComputeDistanceSquared();
    virtual void NxComputeSquareDistance();
    virtual void NxComputeSphere();
    virtual void NxFastComputeSphere();
    virtual void NxMergeSpheres();
    virtual void NxNormalToTangents();
    virtual void NxDiagonalizeInertiaTensor();
    virtual void NxFindRotationMatrix();
    virtual void NxComputeBounds();
    virtual void NxCrc32();
    virtual void NxComputeSphereMass();
    virtual void NxComputeSphereDensity();
    virtual void NxComputeBoxMass();
    virtual void NxComputeBoxDensity();
    virtual void NxComputeEllipsoidMass();
    virtual void NxComputeEllipsoidDensity();
    virtual void NxComputeCylinderMass();
    virtual void NxComputeCylinderDensity();
    virtual void NxComputeConeMass();
    virtual void NxComputeConeDensity();
    virtual void NxComputeBoxInertiaTensor(f32 a, f32 b, f32 c, f32 d, sVector3* out);
};

class cAgeiaBody : public cPhysicsBody {
public:
    cAgeiaBody(int owner, u32 flag);
    virtual void releaseActor();                                               // gives the actor back to its owner
    virtual ~cAgeiaBody();
    virtual void setLinearVelocity(f32 x, f32 y, f32 z);                            // force on the actor
    virtual void setLinearVelocityVec3(const sVector3* v);
    virtual void setLinearVelocityVec4(const sVector3* v);
    virtual void getLinearVelocity(sVector3* out);                                  // velocity, or zero
    virtual void getLinearVelocityVec3(sVector3* out);
    virtual void getLinearVelocityVec4(sVector3* out);
    virtual void setAngularVelocity(f32 x, f32 y, f32 z);                            // negated torque
    virtual void setAngularVelocityVec3(const sVector3* v);
    virtual void setAngularVelocityVec4(const sVector3* v);
    virtual void getAngularVelocity(sVector3* out);                                 // negated angular velocity, or zero
    virtual void getAngularVelocityVec3(sVector3* out);
    virtual void getAngularVelocityVec4(sVector4* out);
    virtual void setUserData(int value);
    virtual void setPosition(f32 x, f32 y, f32 z);                           // moves the actor
    virtual void setPositionVec3(const sVector3* v);
    virtual void setPositionVec4(const sVector3* v);
    virtual sVector3 getPosition();                                          // position of the actor
    virtual void getPositionVec4(sVector4* out);                                 // position with w = 1
    virtual void getPositionVec3(sVector3* out);
    virtual void setOrientationMatrix(const f32* matrix);                             // orientation from a 4x4
    virtual void setOrientationAxisAngle(const f32* axisAngle);                         // axis x, y, z and angle in degrees
    virtual void getPose(f32* out);                                      // pose as a 4x4
    virtual void setPose(const f32* matrix);
    virtual void setKinematicPose(const f32* matrix);
    virtual f32 getPitch();
    virtual void addForceAtPos(f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz);
    virtual void addForce(f32 x, f32 y, f32 z);
    virtual void setForce();
    virtual void getForce(sVector4* out);
    virtual void addTorque(f32 x, f32 y, f32 z);
    virtual void addLocalTorque(f32 x, f32 y, f32 z);
    virtual void setTorque();
    virtual void getTorque(sVector4* out);
    virtual f32 getYaw();
    virtual void setBoxMass(f32 a, f32 b, f32 c, f32 d);
    virtual void setSphereMass(f32 a, f32 b);
    virtual void setCapsuleMass(f32 a, f32 b, f32 c, int mode);
    virtual void addShape(cPhysicsShape* shapeWrapper);                    // makes the actor, or adds the shape to it
    virtual void setEnabled();
    virtual void setCollisionEnabled(int flag);
    virtual void setSolverIterationCount(int value);
    virtual int getShapeCount();

    void applyAxisAngle();
    static void* operator new(u32 size);
    static void operator delete(void* p);

  cAgeiaActorInterface* mpActor;
  sVector3 mMassSpaceInertia;                 // stores the vector it gets from the physics world
  f32 mMass;
  f32 mAxisAngleX;
  f32 mAxisAngleY;
  f32 mAxisAngleZ;
  f32 mAxisAngleDegrees;
  u8 mActorGroup;
  u8 pad_31[3];
  int mSolverIterationCount;
};

#endif
