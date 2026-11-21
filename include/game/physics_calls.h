// Functions of other files that the vehicle physics calls.
// Vector operations are the out-of-line versions of the vector
// class's operators; vec3Sub, vec3Add, vec4Scale, vec4ScaleInto, vectorNegate3 and vec3Divide
// return their result by value.
#ifndef GAME_PHYSICS_CALLS_H
#define GAME_PHYSICS_CALLS_H

#include "game/cObject.h"
#include "game/sVector4.h"
#include "game/sVector4_ctor_call.h"   // vec4Make
#include "game/cPhysicsObject.h"
#include "game/sphere_calls.h"           // cMatrix4x4's constructor, sSegmentConstruct
#include "game/collision_box_calls.h"      // vec4Copy, boundsFindFaceTowardDirection, boundsIntersectBoxesByEdges, boundsAreBoxesIntersecting
#include "game/physics_pose_calls.h"      // physicsHandleGetPoseMatrix
#include "game/vector_matrix_calls.h"      // matrixTransformDirection
#include "game/gtypes.h"
#include "game/physics_scene_calls.h"      // physicsSceneEnsureHeightCells, physicsSceneAddMaterial, physicsSceneAddVehicle, physicsSceneAcquireShapeItem, physicsSceneSetCallback, physicsSceneFindHeightForMatrix, physicsSceneGetEngineHeadY, physicsSceneEndItemsOfOwner

class cPhysicsObject;
class cSurfaceVehicleSounds;
class cHitHandler;
class cSurfaceVehiclePhysics;
class cWorld;
struct sUnitLink;
struct sActorDesc;
class cPhysHandle;
struct sDriver;
struct sUnitTuning;
struct sCollisionShape;
struct sContactEvent;
struct sContact;
struct sTransform;
struct sContactInfo;
struct sContactNode;
class sDestroyBase;
struct sMatrix;
struct sPose;

extern "C" {
void surfaceVehiclePlayCollisionImpact(cPhysicsObject* unit, cPhysicsObject* target, const sVector4* matrix);
int physHandleGetRecordKind(cPhysHandle* handle);
void playerStartRumble(sDriver* driver, int port, u8 amount, f32 duration);
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);
void unitSetAngularVelocity(cPhysicsObject* unit, const sVector4* angularVelocity);
void vec4CopyByFloats(sVector4* out, const sVector4* in);
f32 vec3Length(const sVector4* v);
sVector4 vec4ScaleInto(const sVector4& v, f32 s);
void vec4ScaleInPlace(sVector4* v, f32 s);
void matrixRotateX(sMatrix* m, f32 angle);
void matrixRotateY(sMatrix* m, f32 angle);
f32 gameGetFrameTime();  // gFrameTime
bool unitIsCommandedByLocalPlayer(sPlayerManager* playerManager, cPhysicsObject* unit);
sUnitTuning** unitSelectWeapon(cPhysicsObject* unit, int kind);
sUnitLink* unitGetActions(cPhysicsObject* unit);
f32 mathMin(f32 a, f32 b);
sMatrix* objectGetMatrix(void* object);  // returns the object's matrix
f32 physicsGetGravityStep();
void unitSetSpeed(cPhysicsObject* unit, f32 value);
f32 unitGetSpeed(cPhysicsObject* unit);
void surfaceVehiclePlayImpactAtMatrix(cPhysicsObject* unit, int kind, const sMatrix* matrix, int flag);
const sVector4* physHandleGetVelocity(cPhysHandle* handle);
const sVector4* physHandleGetRotationAngles(cPhysHandle* handle);
void surfaceSoundPlaySpring(int effect, f32 strength, const sVector4* position);
void surfaceSoundPlayRattle(int effect, f32 strength, const sVector4* position);             // as above (second effect)
void unitStartPlayerRumble(cPhysicsObject* unit, f32 strength);
void unitSetRotationAngles(cPhysicsObject* unit, const sVector4* angles);
sCollisionShape* collisionShapeFromSphere(sVector4* sphere);  // the sphere member of the shape
bool boundsIntersectSphereThroughMatrix(const void* bounds, const sVector4* point, const sMatrix* matrix, sVector4* localPoint);
void surfaceVehicleRunOver(cPhysicsObject* unit, cPhysicsObject* target);
f32 gameGetTimeSeconds();                                                                // the float gGameTime
f32 physGetBodyAYaw(cPhysHandle* handle);
void physHandleResetRotation(cPhysHandle* handle);
sPose* physGetBodyBPose(const cPhysHandle* handle, sPose* out);
sPose* physGetBodyAPoseOrIdentity(const cPhysHandle* handle, sPose* out);
void physDriveMotorB(cPhysHandle* handle, f32 rate);
void physDriveMotorC(cPhysHandle* handle, f32 rate);
f32 physHandleGetBodyCPitch(cPhysHandle* handle);
f32 physGetMotorCValue(cPhysHandle* handle);
}

#endif
