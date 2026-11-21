// A sound and a Tequila effect that a script starts together (the pool object cScriptedEffect plays one
// instance).
#ifndef GAME_CSCRIPTEDEFFECTBASE_H
#define GAME_CSCRIPTEDEFFECTBASE_H

#include "game/cObject.h"
#include "game/cTypeList.h"

class cScriptedEffect;
struct sVector4;

class cSoundBase;
class cTequilaEffect;
struct cObjectCreateArgs;

class cScriptedEffectBase : public cObject {
public:
    REFLECT_DECLARE(cScriptedEffectBase)
    cScriptedEffectBase();
    virtual ~cScriptedEffectBase() {}
    virtual void onLevelLoaded();                                  // a looping sound is dropped
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  int meScriptedEffectAnchorType;              // "eEffectCameraAnchorType": 0 follows the object, else the camera
  cSoundBase* mSoundEffect;
  cTequilaEffect* mTequilaEffect;              // a cEffectDef
  f32 mTequilaTimeOut;                         // seconds the instance lasts; 0 or less: until the effect ends
};

extern "C" {
f32 scriptedEffectGetGameTime(cScriptedEffect* self);
void scriptedEffectFollowPosition(cScriptedEffect* self, sVector4* position);
void scriptedEffectGetWorldPosition(cScriptedEffect* self, sVector4* position);
void scriptedEffectMoveVoice(cScriptedEffect* self, sVector4* position);
void scriptedEffectOnSoundEnded(void* handle);
void scriptedEffectStart(cScriptedEffect* self, sVector4* position);
void scriptedEffectStartSound(cScriptedEffect* self, const sVector4* position);
}
#endif
