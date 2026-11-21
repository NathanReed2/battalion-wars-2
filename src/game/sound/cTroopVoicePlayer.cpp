// A troop's voice player (cTroopVoicePlayer) and the voice message class cTroopVoiceMessageBase with its reflection.
#include "game/cTroopVoiceMessageBase.h"
#include "game/cTroopVoiceManagerBase.h"
#include "game/cTroopVoicePlayer.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSoundBase.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumValue.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cVoiceOverSampleNamer.h"
#include "game/cEnumPropertyDef.h"
#include "game/cCamera.h"
#include "game/cCubicCurve.h"
#include "game/soundEngine.h"

extern "C" {
int unitHasLocalPlayer(cUnit* unit);
u32 soundPlay(cSoundBase* sound, u32 tag, void* owner, const sVector4* position, void (*callback)(void*, cTroopVoicePlayer*),
                cTroopVoicePlayer* userData, int unscaled, int forceTv);
int strnicmp(const char* a, const char* b, int length);
char* strncpy(char* dst, const char* src, unsigned long count);
char* strcat(char* dst, const char* src);
int sprintf(char* buffer, const char* format, ...);
}
extern f32 gFrameTime;                    // one frame (1/60 s)
extern f32 gGameTime;                    // game time (seconds)
extern u32 gGameFrame;

static int sInstanceCounter;
static u8 sPlaying[7];                      // cleared by every constructor
static f32 sRadioBusyUntil;                 // set by startRadio
static int sRadioCount;                     // radio lines in effect
int sUnused91C;                             // unused

cTroopVoicePlayer::cTroopVoicePlayer(cTroopVoiceManagerBase* manager, int slot, cUnit* owner) {
    mManager = manager;
    mHandle = 0;
    mPlaying = 0;
    mSlot = slot;
    mRadioId = 0x30;
    mRadioEnd = 0.0f;
    mDelay = 0.0f;
    for (int i = 0; i < 3; i++) {
        mQueueHead[i] = 0;
        mQueueTail[i] = 0;
    }
    for (int i = 0; i < 47; i++) {
        mNextPlay[i] = 0.0f;
        mQueued[i] = 0;
    }
    mInstance = sInstanceCounter++;
    for (int i = 0; i < 7; i++) {
        sPlaying[i] = 0;
    }
    sRadioBusyUntil = 0.0f;
    sRadioCount = 0;
    mOwner = owner;
}

// The position is unread; its one caller, cCharacter::onUpdate, passes the unit's.
void cTroopVoicePlayer::update(const sVector4* position) {
    f32 now = gGameTime;
    int id;
    cTroopVoiceMessageQueueItem* next = 0;
    if (mHandle == 0 && mPlaying && mDelay > 0.0f) {
        f32 dt = gFrameTime;
        mDelay -= dt;
        if (mDelay <= 0.0f) {
            mDelay = 1.0f;
            id = mPlaying->mMessageId;
            play(getMessage(id), id, now);
            mDelay = 0.0f;
        }
    }
    if (mHandle == 0 && mPlaying && mDelay <= 0.0f) {
        mQueued[mPlaying->mMessageId]--;
        gTroopVoiceMessageQueuePool->release(mPlaying);
        mPlaying = 0;
    }
    if (mPlaying) {
        cTroopVoiceMessageBase* message = getMessage(mPlaying->mMessageId);
        if (message && (message->mFlags & VOICE_INTERRUPTIBLE)) {
            if (hasQueued(message->mPriority)) {
                stop();
            }
        }
    } else {
        next = popQueued();
    }
    if (next) {
        mPlaying = next;
        id = next->mMessageId;
        play(getMessage(id), id, now);
    }
    if ((u8)mInstance == (u8)gGameFrame) {
        dropExpired(now);
    }
    if (mRadioId != 0x30 && mRadioEnd < now) {
        mRadioId = 0x30;
        sRadioCount--;
    }
}

void cTroopVoicePlayer::queue(int id) {
    cTroopVoiceMessageBase* message = troopVoiceManagerGetMessage(mManager, id);
    bool chance;
    if (message && (chance = randomFloatBelow(1.0f) < message->mPercentageChance, chance) && mQueued[id] < message->mInstanceLimit) {
        bool ready = true;
        if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
            ready = false;
        }
        if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
            ready = false;
        }
        if (!ready) {
            cTroopVoiceMessageQueueItem* item = gTroopVoiceMessageQueuePool->spawn(id);
            if (item) {
                mQueued[id]++;
                u32 flags = message->mFlags;
                int priority = message->mPriority;
                f32 now = gGameTime;
                f32 timeout = message->mQueueTimeOut;
                item->mExpireTime = now + timeout;
                if (flags & VOICE_PLAY_IMMEDIATE) {
                    item->mpNext = mQueueHead[priority];
                    mQueueHead[priority] = item;
                    if (!mQueueTail[priority]) {
                        mQueueTail[priority] = item;
                    }
                } else if (!mQueueHead[priority]) {
                    item->mpNext = mQueueHead[priority];
                    mQueueHead[priority] = item;
                    mQueueTail[priority] = item;
                } else {
                    mQueueTail[priority]->mpNext = item;
                    mQueueTail[priority] = item;
                }
            }
        }
    }
}

cTroopVoiceMessageBase* cTroopVoicePlayer::getMessage(int id) {
    return troopVoiceManagerGetMessage(mManager, id);
}

// starts the message if it is audible and not repeating too soon; a critical one may wait for the radio
void cTroopVoicePlayer::play(cTroopVoiceMessageBase* message, int id, f32 now) {
    if (message && now > mNextPlay[id]) {
        cSoundBase* sound = message->mSoundBase;
        if (sound && !sound->mHasLoop) {
            if (isInRange(sound->mFalloffMax)) {
                if (!sPlaying[mSlot]) {
                    f32 delay = mDelay;
                    if (delay <= 0.0f) {
                        delay = message->mDelayBeforePlay;
                        mDelay = delay;
                        if (delay > 0.0f) {
                            return;
                        }
                    }
                    sPlaying[mSlot] = 1;
                    mHandle = soundPlay(sound, 'TRV0', &mHandle, mPosition, voiceEnded, this, 1, 0);
                }
            } else if (message->mPriority == 0) {
                if (unitHasLocalPlayer(mOwner) && sRadioBusyUntil < now) {
                    startRadio(id);
                }
            }
        }
        mNextPlay[id] = now + message->mRepeatDelay;
    }
}

cTroopVoiceMessageQueueItem* cTroopVoicePlayer::popQueued() {
    cTroopVoiceMessageQueueItem* item;
    for (int i = 0; i < 3; i++) {
        item = mQueueHead[i];
        if (item) {
            mQueueHead[i] = mQueueHead[i]->mpNext;
            if (!mQueueHead[i]) {
                mQueueTail[i] = 0;
            }
            return item;
        }
    }
    return 0;
}

bool cTroopVoicePlayer::hasQueued(u32 priorities) {
    for (u32 i = 0; i < priorities; i++) {
        if (mQueueHead[i]) {
            return true;
        }
    }
    return false;
}

void cTroopVoicePlayer::stop() {
    soundHandleReleaseMutingUnlooped(&mHandle);
    mDelay = 0.0f;
}

void cTroopVoicePlayer::dropExpired(f32 now) {
    cTroopVoiceMessageQueueItem** link;
    cTroopVoiceMessageQueueItem* next;
    for (u32 i = 0; i < 3; i++) {
        link = &mQueueHead[i];
        while (*link) {
            cTroopVoiceMessageQueueItem* item = *link;
            if (now > item->mExpireTime) {
                mQueued[item->mMessageId]--;
                next = (*link)->mpNext;
                gTroopVoiceMessageQueuePool->release(*link);
                *link = next;
            } else {
                link = &item->mpNext;
            }
        }
        if (!mQueueHead[i]) {
            mQueueTail[i] = 0;
        }
    }
}

void cTroopVoicePlayer::voiceEnded(void* voice, cTroopVoicePlayer* player) {
    if (player) {
        sPlaying[player->mSlot] = 0;
        ((void (*)(void*, int))soundClearOwnerHandle)(voice, 0);   // the callee (sound_calls.h) reads one argument
    }
}

bool cTroopVoicePlayer::isInRange(f32 range) {
    return soundGetNearestListenerDistance(mPosition) < range;
}

void cTroopVoicePlayer::startRadio(int id) {
    cTroopVoiceMessageBase* message = getMessage(id);
    mRadioId = id;
    f32 timeOut = message->mRadioTimeOut;
    f32 now = gGameTime;
    mRadioEnd = now + timeOut;
    sRadioBusyUntil = 1.0f + (gGameTime + message->mQueueTimeOut);
    sRadioCount++;
}

REFLECT_REGISTER_PROPERTY(cTroopVoiceMessageBase)
REFLECT_SAVE(cTroopVoiceMessageBase)
REFLECT_CREATE(cTroopVoiceMessageBase)
REFLECT_ISKINDOF(cTroopVoiceMessageBase, cBase)
REFLECT_RESOLVE(cTroopVoiceMessageBase, cBase)
REFLECT_GET_CLASS(cTroopVoiceMessageBase)
REFLECT_PROPERTIES(cTroopVoiceMessageBase, cBase)

cTroopVoiceMessageBase::cTroopVoiceMessageBase() {
    mSoundBase = 0;
    mPriority = 1;
    mFlags = 0;
    mInstanceLimit = 5;
    mQueueTimeOut = 1.0f;
    mRepeatDelay = 1.0f;
    mPercentageChance = 1.0f;
    mRadioTimeOut = 1.0f;
    mDelayBeforePlay = 0.0f;
}

extern cVoiceOverSampleNamer sVoiceStream;

// a sample that is resident and valid gets the voice-over stream
void cTroopVoiceMessageBase::onLevelLoaded() {
    if (mSoundBase) {
        cSample* sample = mSoundBase->mSample[0];
        if (sample) {
            u32 flags = sample->mFlags;
            if ((flags & SAMPLE_READY) && !(flags & SAMPLE_INVALID)) {
                soundAttachVariationStream(mSoundBase, &sVoiceStream);
            }
        }
    }
}

int cTroopVoiceMessageBase::getPool() {
    return 0;
}

void cTroopVoiceMessageBase::endCreate() {
}

// ---- static initialiser: the flag and priority types, the class descriptor and the property definitions ----
static cFlagsDescriptor sVoiceFlags("eTroopVoiceFlags",
    cFlagValue("IS_INTERRUPTIBLE", VOICE_INTERRUPTIBLE) | cFlagValue("PLAY_IMMEDIATE", VOICE_PLAY_IMMEDIATE));

static cEnumDescriptor sVoicePriority("eTroopVoicePriority",
    cEnumValue("ETVP_CRITICAL", 0) | cEnumValue("ETVP_NORMAL", 1) | cEnumValue("ETVP_EARCANDY", 2));

REFLECT_STATICS(cTroopVoiceMessageBase, cBase, cTroopVoiceMessageBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cTroopVoiceMessageBaseRegistrar, sTroopVoiceMessageBaseRegistrar)

inline cTroopVoiceMessageBaseRegistrar::cTroopVoiceMessageBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cTroopVoiceMessageBase, "cSoundBase", mSoundBase, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cTroopVoiceMessageBase, "eTroopVoicePriority", mPriority, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cTroopVoiceMessageBase, "sUInt32", mFlags, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cTroopVoiceMessageBase, "sUInt32", mInstanceLimit, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cTroopVoiceMessageBase, "sFloat", mQueueTimeOut, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cTroopVoiceMessageBase, "sFloat", mRadioTimeOut, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cTroopVoiceMessageBase, "sFloat", mRepeatDelay, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cTroopVoiceMessageBase, "sFloat", mPercentageChance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cTroopVoiceMessageBase, "sFloat", mDelayBeforePlay, 1, 4);
}

static cVoiceOverSampleNamer sVoiceStream;

inline cVoiceOverSampleNamer::~cVoiceOverSampleNamer() {
}

// the directory of a "CV_<country><G|V>..." voice: "<country>runt" or "<country>et" (Grunt, Vet)
inline int cVoiceOverSampleNamer::getDirectory(char* directory, const char* base, int index) {
    if (strnicmp("CV_", base, 3) == 0) {
        char name[3];
        name[2] = 0;
        strncpy(name, base + 3, 2);
        if (name[1] == 'G') {
            strcat(name, "runt");
        } else if (name[1] == 'V') {
            strcat(name, "et");
        }
        sprintf(directory, "Data/Audio/Voiceover/%s/", name);
        return 1;
    }
    return 0;
}
