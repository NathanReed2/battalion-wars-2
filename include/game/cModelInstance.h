// The functions of cModelInstance.cpp that other files call.
#ifndef GAME_CMODELINSTANCE_H
#define GAME_CMODELINSTANCE_H

#include "game/gtypes.h"

struct sCollisionShape;

class cJoint;
class cModelInstance;
class cNodeHierarchy;
struct sContactNode;
struct sMatrix;
struct sPointLight;

class cAnimatedModel;

extern "C" {
int modelUpdateBelowHeightFlag(cAnimatedModel* model, int other, f32 margin);
void modelFinishDraw(cAnimatedModel* model, f32 value, int zero);
cModelInstance* objectInstanceDestruct(cModelInstance* model, int flag);
int modelAddLight(cAnimatedModel* model, sPointLight* light);
int modelApplyLights(cAnimatedModel* model);
int modelInstanceReturnFalse(cModelInstance*);
int modelSetResourceOnce(cModelInstance* model, cNodeHierarchy* resource);
sContactNode* modelFindFirstKindJoint(cModelInstance* model);
void modelDrawJointsDepthSorted(cAnimatedModel* model, int level, int (*filter)(cJoint*, void*), void* data, f32 scale);
void modelPlaceAtMatrixScaled(cModelInstance* model, const sMatrix* matrix, f32 scale);
void modelPlaceJoints(cModelInstance* model);
void modelPlaceJointsScaled(cModelInstance* model, f32 scale);
sContactNode* collisionShapeGetTree(sCollisionShape* shape, u16* kind);
void modelPlaceJointsLimited(cModelInstance* model, u32 limit);
int modelCalcDetailLevel(cAnimatedModel* model);
int objectInstanceCreateFreelist(u32 count);
void objectInstanceDestroyFreelist();
void modelPlaceAtMatrix(cModelInstance* model, const sMatrix* matrix);
}

#endif
