// A sound the mission scripts play (PlaySound, TriggerMessage).
#ifndef GAME_CSCRIPTEDSOUND_H
#define GAME_CSCRIPTEDSOUND_H

#include "game/cObject.h"

class cSoundBase;
class cTypeList;
struct cObjectCreateArgs;

class cScriptedSound : public cObject {
public:
    REFLECT_DECLARE(cScriptedSound)
    cScriptedSound();
    virtual ~cScriptedSound();                              // deletes its sound
    virtual void onLevelLoaded();                                  // a looping sound is dropped
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cSoundBase* mSound;    // owned: the destructor deletes it
};

#endif
