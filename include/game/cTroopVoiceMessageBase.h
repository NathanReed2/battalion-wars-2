// One spoken line of a troop: the sound and when it
// may play.
#ifndef GAME_CTROOPVOICEMESSAGEBASE_H
#define GAME_CTROOPVOICEMESSAGEBASE_H

#include "game/cBase.h"
#include "game/cTypeList.h"

class cSoundBase;
class cObjectCreateArgs;

// mFlags (eTroopVoiceFlags)
enum {
    VOICE_PLAY_IMMEDIATE = 0x1,     // queued in front of the other messages of its priority
    VOICE_INTERRUPTIBLE = 0x2       // a message of a higher priority cuts it off
};

class cTroopVoiceMessageBase : public cBase {
public:
    REFLECT_DECLARE(cTroopVoiceMessageBase)
    cTroopVoiceMessageBase();
    virtual void onLevelLoaded();                                      // gives the sound its voice-over files
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  cSoundBase* mSoundBase;
  int mPriority;                   // eTroopVoicePriority: 0 ETVP_CRITICAL, 1 ETVP_NORMAL, 2 ETVP_EARCANDY
  u32 mFlags;                      // eTroopVoiceFlags
  u32 mInstanceLimit;              // queued copies of this message at most
  f32 mQueueTimeOut;
  f32 mRepeatDelay;
  f32 mPercentageChance;           // compared with a random value in [0, 1)
  f32 mRadioTimeOut;
  f32 mDelayBeforePlay;
};

#endif
