// The streamed audio player.
#include "game/cGUIButtonSpriteSet.h"
#include "game/texture_layer_calls.h"
#include "game/net/cMissionData.h"
#include "game/cGUIButtonWidget.h"
#include "game/cFrontendPageStack.h"
#include "game/ReflectBoilerplate.h"
#include "game/cStreamedAudioPlayer.h"
#include "game/cCheatCodeReader.h"
#include "game/cProbeHit.h"
#include "game/cLevelLoader.h"
#include "game/cLevelDescription.h"
#include "game/cResourceRef.h"
#include "game/cNamedEntry.h"
#include "game/cXmlReader.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cReflectionManager.h"
#include "game/cCameraManager.h"
#include "game/net/cLoadProgressScope.h"
#include "game/cCompoundFileLoader.h"
#include <stdio.h>
#include <string.h>
#include "game/cFxStringBuf.h"
#include "game/fxstring_calls.h"
#include "game/cUnit.h"
#include "game/cObjectId.h"
#include "game/cDamagedMessage.h"
#include "game/cDebugConsole.h"
#include "game/cGUIBase.h"
#include "game/GUIScript.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cTypeList.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/gamefile_calls.h"
#include "game/gcncHardwarePad.h"
#include "game/sHeapArena.h"
#include "game/cFxString8Buf.h"
#include "game/GUIStateOps.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaScale.h"
#include "game/cStreamPlayer.h"
#include "game/net/cGame.h"

// the sound stream player's storage (main constructs it in place)
u8 gStreamedAudioPlayer[sizeof(cStreamedAudioPlayer)];

extern "C" char* strcat(char* dst, const char* src);
extern u8 gWideScreen;                         // wide screen

// The global stream object the audio player forwards to; null before the audio system is set up.
struct cStreamPlayer;
extern cStreamPlayer* gStreamPlayer;

extern float gMasterVolume;
extern float gSfxVolume;
extern float gStreamDuckLevel;

// cFxStringBuf's assignments, out of line
static inline void assign(cFxStringBuf& dst, const cFxStringBuf& src) {
    dst = src;
}

static inline void assign(cFxStringBuf& dst, const u16* chars) {
    dst = chars;
}

static inline int operator==(const cFxStringBuf& a, const cFxStringBuf& b) {
    return string16CompareThreeWay(a.chars(), b.chars(), 0, 0, 1, a.length(), b.length());
}

// Copies at most capacity characters, up to and including the terminator, truncated to bytes.
static inline void copyTo(const cFxString& string, char* out, u32 capacity) {
    u32 i;
    bool done;
    done = false;
    i = 0;
    while (i <= string.length() && i < capacity && !done) {
        u16 c = string.chars()[i];
        char b = (u8)c;
        *out = c;
        if (b == 0) {
            done = true;
        }
        ++out;
        ++i;
    }
}

cStreamedAudioPlayer::cStreamedAudioPlayer() {
    mPath[0] = 0;
    mName[0] = 0;
    mVolume = 1.0f;
}

float cStreamedAudioPlayer::getVolumeScale() {
    float a = gMasterVolume;
    float b = gSfxVolume;
    float c = gStreamDuckLevel;
    return c * (b * a);
}

bool cStreamedAudioPlayer::playStereoStream(const char* path, const char* name) {
    strncpy(mPath, path, 0x7F);
    strncpy(mName, name, 0x3F);
    strcat(mName, "_L.ADP");
    streamPlayerPlayStereoADeferred(gStreamPlayer, mPath, mName, 1);
    return true;
}

void cStreamedAudioPlayer::startStereoVoices() {
    streamPlayerStartStereoAVoices(gStreamPlayer);
}

void cStreamedAudioPlayer::stopStereo() {
    streamPlayerStopStereoA(gStreamPlayer);
    int flag = gGame.mpGameLoop->mMode == 3;
    streamPlayerUpdateFade(gStreamPlayer, flag);
    streamPlayerUpdateFade(gStreamPlayer, flag);
}

int cStreamedAudioPlayer::isStereoReady() {
    streamPlayerUpdateFade(gStreamPlayer, gGame.mpGameLoop->mMode == 3);
    return streamPlayerIsStereoAReady(gStreamPlayer);
}

int cStreamedAudioPlayer::isStereoFinished() {
    return streamPlayerIsStereoAFinished(gStreamPlayer);
}

int cStreamedAudioPlayer::pushPauseAll() {
    if (gStreamPlayer) {
        return streamPlayerPauseAllPush(gStreamPlayer);
    }
    return -1;
}

int cStreamedAudioPlayer::pushPauseStereoA() {
    if (gStreamPlayer) {
        return streamPlayerPauseStereoAPush(gStreamPlayer);
    }
    return -1;
}

int cStreamedAudioPlayer::pushPauseMonoAndStereoA() {
    if (gStreamPlayer) {
        return streamPlayerPauseMonoStereoAPush(gStreamPlayer);
    }
    return -1;
}

int cStreamedAudioPlayer::pushResumeAll() {
    if (gStreamPlayer) {
        return streamPlayerResumeAllPush(gStreamPlayer);
    }
    return -1;
}

int cStreamedAudioPlayer::pushPauseStereoAndStopMono() {
    if (gStreamPlayer) {
        return streamPlayerPauseStereoStopMonoPush(gStreamPlayer);
    }
    return -1;
}

int cStreamedAudioPlayer::pushResumeStereo() {
    if (gStreamPlayer) {
        return streamPlayerResumeStereoPush(gStreamPlayer);
    }
    return -1;
}

void cStreamedAudioPlayer::removePausedState(s8 value) {
    if (gStreamPlayer) {
        streamPlayerRemovePausedState(gStreamPlayer, value);
    }
}

void cStreamedAudioPlayer::pauseAll() {
    if (gStreamPlayer) {
        streamPlayerPauseAllBase(gStreamPlayer);
    }
}

void cStreamedAudioPlayer::pauseStereoA() {
    if (gStreamPlayer) {
        streamPlayerPauseStereoABase(gStreamPlayer);
    }
}

void cStreamedAudioPlayer::pauseMonoAndStereoA() {
    if (gStreamPlayer) {
        streamPlayerPauseMonoStereoABase(gStreamPlayer);
    }
}

void cStreamedAudioPlayer::resumeAll() {
    if (gStreamPlayer) {
        streamPlayerResumeAllBase(gStreamPlayer);
    }
}

void cStreamedAudioPlayer::pauseStereoAndStopMono() {
    if (gStreamPlayer) {
        streamPlayerPauseStereoStopMonoBase(gStreamPlayer);
    }
}

void cStreamedAudioPlayer::resumeStereo() {
    if (gStreamPlayer) {
        streamPlayerResumeStereoBase(gStreamPlayer);
    }
}

int cStreamedAudioPlayerBase::getValue() {
    return mValue;
}

void cStreamedAudioPlayerBase::setValue(int value) {
    mValue = value;
}

void cStreamedAudioPlayer::setVolume(float volume) {
    mVolume = volume;
}

float cStreamedAudioPlayer::getVolume() {
    return mVolume;
}

cStreamedAudioPlayer::~cStreamedAudioPlayer() {
}
