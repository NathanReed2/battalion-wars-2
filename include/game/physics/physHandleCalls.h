// The extern "C" functions shared by the physics handle files
#ifndef GAME_PHYSICS_PHYSHANDLECALLS_H
#define GAME_PHYSICS_PHYSHANDLECALLS_H

#include "game/physics/cPhysHandle.h"
#include "game/cVehiclePhysHandle.h"
#include "game/physicsAllocator.h"
#include "game/sPhysicsScene.h"

// declared here, not in a shared header: they differ from other declarations
extern "C" {
void fadeSetDistances(f32* fade, const f32* params, f32 a, f32 b, f32 c);
void draw3dLineTwoColours(const sVector4* from, const sVector4* to, const sU8Color* fromColour, const sU8Color* toColour, const cMatrix4x4* matrix);
void matrixMultiply(sMatrix* out, const sMatrix* a, const sMatrix* b);
}

// defined in the physics handle files
extern "C" {
void physShapeInitBox(cAgeiaShape* self, f32 a, f32 b, f32 c, int material);
void physShapeInitSphereByIndex(cAgeiaShape* self, f32 a, int material);
void physShapeInitSphereById(cAgeiaShape* self, f32 a, u16 material);
void physShapeInitCapsule(cAgeiaShape* self, f32 a, f32 b, int material);
sHeightTilePool* physicsCreateItemPool(sHeightTilePool* self, cPhysicsStepper* stepper);
void heightGridFillSamples(cAgeiaHeightTile* self, f32* centre, f32* step);
void physSetupCollisionGroups(cAgeiaScene* self);
void physSetMaterialsFromSettings(cAgeiaScene* self, const f32* settings);
void physicsStepperDrawDebug();
int physAddMaterial(cAgeiaScene* self, const f32* v, f32 value);
void physDispatchContact(sShapeRef* a, sShapeRef* b, cPhysHandle* c, cPhysHandle* d, const sVector4* v);
void bodyTrackerSetBody(sBodyTracker* self, cEngineBody* body);
void bodyTrackerStep(sBodyTracker* self, f32 step);
void bodyTrackerClearVectors(sBodyTracker* self);
void physClassifyShapePair(sShapeRef* a, sShapeRef* b, cPhysHandle* c, cPhysHandle* d, sContactPair* rec);
void physGiveContactVector(sContactPair* rec, sVector4 vector);
void physLinkNodePair(sLinkNode* a, sLinkNode* b);
u32 physHandleSetUp(cPlainPhysHandle* self, void* owner, const sPhysDesc* desc, cEngineHit* world, int param, f32 x, f32 y, f32 z);
int physBuildContainersFromDesc(cPhysHandle* self, f32 x, f32 y, f32 z, cEngineHit* world, const sPhysDesc* desc);
void physItemDeliverPush(cPhysPushItem* self);
void physItemStepTracker(cPhysPushItem* self, f32 value);
cEngineBody* physWorldCreateBodyIfKind1(void*, cEngineHit* object, int kind);
sPhysObjectPool* physicsCreateObjectPool(sPhysObjectPool* self);
void physPoolStepItems(sPhysObjectPool* self, f32 time, f32 step);
cPhysPushItem* physPoolFindByKey(sPhysObjectPool* self, u32 value);
int physPoolEndItemsOfOwner(sPhysObjectPool* self, u32 value);
cPhysPushItem* physPoolAcquireItem(sPhysObjectPool* self, u32 key, f32 time, int keepTime);
void physPoolForwardColour(sPhysObjectPool* self, const u8* colour);
int physContainerBuildEngineObjects(sPhysShapeGroup* self, cEngineHit* world, const sVector3* size, const sVector3* position, int a);
u32 physVehicleSetUp(cVehiclePhysHandle* self, void* owner, const sVehiclePhysDesc* desc, cEngineHit* world, int param, f32 x, f32 y, f32 z);
void physVehicleClearWheelContacts(cVehiclePhysHandle* self);
int physIsInWater(cPhysHandle* self);
void vec3ScaleToLength(sVector3* v, f32 length);
void physVehicleAverageSideSums(cPhysHandle* handle, f32* out);
void physVehicleApplyCommand(cVehiclePhysHandle* self, const sTrackCommand* command, u8 inWater);
int physBuildVehicleContainersFromDesc(cVehiclePhysHandle* self, f32 x, f32 y, f32 z, cEngineHit* world, const sVehiclePhysDesc* desc);
void* physVehicleWriteWheelMatrixForId(cVehiclePhysHandle* self, void* a, const sMatrix* parent, u32 id, sMatrix* out);
int physicsSceneAddMaterial(sPhysicsScene* s, sActorDesc* descIn);
cPhysHandle* physicsSceneAddVehicle(sPhysicsScene* s, void* owner, int param, sActorDesc* desc);
cPhysHandle* physicsSceneAddPlainHandle(sPhysicsScene* s, void* owner, int param, sActorDesc* desc);
void physicsSceneCreate(const void* a, int b, int c);
void physicsSceneDestroy();
void physicsSceneSetCallback(sPhysicsScene* s, bool (*callback)(cPhysicsObject*, cPhysicsObject*), cPhysicsObject* a, cPhysicsObject* b);
void physicsSceneEndItemsOfOwner(sPhysicsScene* s, cSurfaceVehiclePhysics* owner);
void physicsSceneAcquireShapeItem(sPhysicsScene* s, int engine, const sBounds* bounds, const sMatrix* matrix, int kind, u32 flags, const sMatrix* nodeMatrix, cSurfaceVehiclePhysics* other, f32 a, f32 strength, f32 b, f32 c);
void physicsSceneStep(sPhysicsScene* self, f32 time, f32 stamp, cWorld* a, u32 b);
bool physicsSceneFindHeightForMatrix(sPhysicsScene* s, void* object, sMatrix* matrix, void* data);
bool physicsSceneEnsureHeightCells(sPhysicsScene* s, cWorld* world, void* object, f32 x, f32 y, f32 z);
void physicsSceneSetAngleCosines(sPhysicsScene* scene, f32 a, f32 b);
f32 physicsSceneGetEngineHeadY(int engine);
void physAllocatorCreate(u32 size);
void physAllocatorDestroy();
void physAllocatorPrepare();
void* physicsAlloc(u32 size);
void* physicsAllocDebug(u32 size, const char*, int, int, int);
void physicsFree(void* block, int);
void* physicsRealloc(void* oldBlock, u32, u32 newSize);
void heightGridPoolInit(sHeightTilePool* self, cPhysicsStepper*, u8 flag);
int heightGridPoolEnsureCells(sHeightTilePool* pool, const f32* box, cWorld* world, u32 stamp);
int heightGridPoolFindForMatrix(sHeightTilePool* pool, u32 stamp, const f32* matrix, const f32* box);
int heightGridPoolFindForCell(sHeightTilePool* pool, int x, int z, cWorld* world, u32 stamp);
void heightGridPoolDraw(sHeightTilePool* self);
void heightGridZeroLowHeights(cPhysicsHeightTile* self);
void heightGridSetCell(cPhysicsHeightTile* self, int a, int b, int c);
void heightGridSetMatrix(cPhysicsHeightTile* self, const f32* matrix, u32 stamp);
void heightGridDrawLines(cPhysicsHeightTile* item, const u8*, int);
int heightGridSampleWorld(cPhysicsHeightTile* self, cWorld* world, f32* position);
f32 heightGridGetHeight(cPhysicsHeightTile* self, int row, int column);
int heightGridGetMaterial(cPhysicsHeightTile* self, int row, int column);
void physHandleReleaseContainers(cPhysHandle* self);
void physDriveMotorB(cPhysHandle* handle, f32 rate);
void physDriveMotorC(cPhysHandle* handle, f32 rate);
void physHandleResetRotation(cPhysHandle* handle);
f32 physHandleGetBodyCPitch(cPhysHandle* handle);
f32 physGetMotorCValue(cPhysHandle* handle);
f32 physGetMotorBValue(cPhysHandle* self);
sPose* physGetBodyBPose(const cPhysHandle* handle, sPose* out);
sPose* physCopyBodyCPose(const cPhysHandle* self, sPose* out);
sMatrix* physicsHandleGetPoseMatrix(const cPhysHandle* handle, sMatrix* out);
const sVector4* physHandleGetRotationAngles(cPhysHandle* handle);
const sVector4* physHandleGetVelocity(cPhysHandle* handle);
sVector4* physGetTrackerVelocity(cPhysHandle* self);
void physCacheHeightCellsAroundBody(cPhysHandle* self, cWorld* world, u32 stamp);
void physKeepContact(cPhysHandle* self, cPhysHandle* other, sVector4* normal, int type);
sPose* physGetBodyAPoseOrIdentity(const cPhysHandle* handle, sPose* out);
f32 physGetBodyAYaw(cPhysHandle* handle);
void physPassVectorToBodyA(cPhysHandle* self, const sVector4* v);
sVector4* physGetBodyAForce(cPhysHandle* self);
void physSetBodyAForce(cPhysHandle* self);
sVector4* physGetBodyATorque(cPhysHandle* self);
void physSetBodyATorque(cPhysHandle* self, const sVector3* v);
int physHandleGetRecordKind(cPhysHandle* handle);
f32 physGetMassScale(cPhysHandle* self);
void physCallDrawHook(f32* matrix, f32 radius, const u8* colour);
f32 angleWrapPi(f32 angle);
void fadeParamsSetDefault(sVector4* v);
void fadeSetDistances(f32* fade, const f32* params, f32 a, f32 b, f32 c);
int fadeComputeAlpha(const f32* fade, const f32* position, u8* alpha);
}

#endif
