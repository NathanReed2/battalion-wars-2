// The functions of sPhysicsScene.cpp that other files call.
#ifndef GAME_SPHYSICSSCENE_H
#define GAME_SPHYSICSSCENE_H

#include "game/gtypes.h"

class cPhysHandle;
class cPhysicsObject;
class cSurfaceVehiclePhysics;
class cWorld;
struct sActorDesc;
struct sBounds;
struct sMatrix;
struct sPhysicsScene;

extern "C" {
bool physicsSceneEnsureHeightCells(sPhysicsScene* s, cWorld* world, void* object, f32 x, f32 y, f32 z);
bool physicsSceneFindHeightForMatrix(sPhysicsScene* s, void* object, sMatrix* matrix, void* data);
cPhysHandle* physicsSceneAddPlainHandle(sPhysicsScene* s, void* owner, int param, sActorDesc* desc);  // the same in a plain world
cPhysHandle* physicsSceneAddVehicle(sPhysicsScene* s, void* owner, int param, sActorDesc* desc);  // the void*: the owner's model, which the handle reads its boxes from
f32 physicsSceneGetEngineHeadY(int engine);
int physicsSceneAddMaterial(sPhysicsScene* s, sActorDesc* descIn);
void physicsSceneAcquireShapeItem(sPhysicsScene* s, int engine, const sBounds* bounds, const sMatrix* matrix, int kind, u32 flags, const sMatrix* nodeMatrix, cSurfaceVehiclePhysics* other, f32 a, f32 strength, f32 b, f32 c);
void physicsSceneCreate(const void* a, int b, int c);
void physicsSceneDestroy();
void physicsSceneEndItemsOfOwner(sPhysicsScene* s, cSurfaceVehiclePhysics* owner);
void physicsSceneSetAngleCosines(sPhysicsScene* scene, f32 a, f32 b);
void physicsSceneSetCallback(sPhysicsScene* s, bool (*callback)(cPhysicsObject*, cPhysicsObject*), cPhysicsObject* a, cPhysicsObject* b);  // sets the scene's shape hit callback and its two objects
void physicsSceneStep(sPhysicsScene* self, f32 time, f32 stamp, cWorld* a, u32 b);
}

#endif
