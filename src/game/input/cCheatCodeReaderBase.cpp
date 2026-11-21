// The cheat code reader's base.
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

extern "C" char* strcat(char* dst, const char* src);
extern u8 gWideScreen;                         // wide screen

// The global stream object the audio player forwards to; null before the audio system is set up.
struct cStreamPlayer;
extern cStreamPlayer* gStreamPlayer;

extern float gMasterVolume;
extern float gSfxVolume;
extern float gStreamDuckLevel;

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

cCheatCodeReaderBase* cCheatCodeReaderBase::sInstance;
extern u32 gGameFrame;

// pi as fxMath and cHardwarePad read it (nothing in this file reads it), then a zero word
extern const f32 kPiPair[2];
const f32 kPiPair[2] = {3.141592f, 0.0f};

cCheatCodeReaderBase::cCheatCodeReaderBase() {
    cCheatCodeReaderBase::sInstance = this;
    clearFlags();
}

cCheatCodeReaderBase::~cCheatCodeReaderBase() {
    if (cCheatCodeReaderBase::sInstance == this) {
        cCheatCodeReaderBase::sInstance = 0;
    }
}

void cCheatCodeReaderBase::clearFlags() {
    float scale = 30.0f;
    mFlag14 = 0;
    mFlag15 = 0;
    mFlag16 = 0;
    mScale = scale;
}

void cCheatCodeReaderBase::init(int owner) {
    float scale = 30.0f;
    mOwner = owner;
    mScale = scale;
    if (gGameFrame) {
        mOffset = mScale * (float)(gGameFrame % 10);
    } else {
        mOffset = 0.0f;
    }
}
