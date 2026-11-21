// The functions of cFWAnimJoint.cpp that other files call.
#ifndef GAME_CFWANIMJOINT_H
#define GAME_CFWANIMJOINT_H

#include "game/gtypes.h"

class cAnimatedModel;
class cFWAnimJoint;
class cJoint;
struct sModelAnim;
struct sPointLight;
struct sVector4;

extern "C" {
f32 pointLightCalcReachMinusDistance(sPointLight* light, const sVector4* point);
sModelAnim* animatedModelGetAnim(cAnimatedModel* model);
void fwAnimJointPoseBlendModelClips(cFWAnimJoint* joint, cAnimatedModel* model);
void fwAnimJointPoseBlendModelClipsSkipMissing(cFWAnimJoint* joint, cAnimatedModel* model);
void fwAnimJointPoseBlendModelTwoClips(cFWAnimJoint* joint, cAnimatedModel* model);
void fwAnimJointPoseBlendModelTwoClipsKeepFirst(cFWAnimJoint* joint, cAnimatedModel* model);
void fwAnimJointPoseFromCurrentClip(cFWAnimJoint* joint, cAnimatedModel* model);
void fwAnimJointPoseFromModelClip(cFWAnimJoint* joint, cAnimatedModel* model);
void jointPlayModelAnimation(cFWAnimJoint* joint, cAnimatedModel* model);
void jointTreePlaceFromAnimPose(cJoint* head, const void* parent, const void* mapping);
void jointTreePlaceFromAnimPoseLimited(cJoint* head, const void* parent, const void* mapping, u32 limit, u32* counter);
void pointLightLoadToGX(sPointLight* light, int index);
int modelAddLightCallback(u8* entry, sPointLight* light);
int fwAnimJointCreateFreelist(u32 count);
void fwAnimJointDestroyFreelist();
}

#endif
