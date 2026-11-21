// Reflected class. What one surface type does when something hits it:
// a sound, a Tequila effect and an explosion.
#ifndef GAME_CIMPACTBASE_H
#define GAME_CIMPACTBASE_H

#include "game/cBase.h"
#include "game/cTypeList.h"

class cSoundBase;
class cTequilaEffect;
class sExplodeBase;
class cWorldObject;
struct cObjectCreateArgs;
struct cObjectId;
struct sMatrix;

class cImpactBase : public cBase {
public:
    REFLECT_DECLARE(cImpactBase)                                                        // writeProperties

    cImpactBase();
    virtual ~cImpactBase();
    virtual void onLevelLoaded();
    cWorldObject* play(const sMatrix* matrix, cWorldObject* owner, const cObjectId* id, int flag, f32 intensity);

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cSoundBase* mSoundBase;
  f32 mChanceOfSound;                  // 0..1: the sound plays when a random value is not above it
  u8 pad_1C[4];
  sExplodeBase* mExplosionType;
  cTequilaEffect* mTequilaEffect;
};

#endif
