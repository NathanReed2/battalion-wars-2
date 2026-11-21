// Startup singleton cProfileDisplay.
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

cProfileDisplay* cProfileDisplay::sInstance;

void* cProfileDisplay::operator new(unsigned long size) {
    return heapAlloc(size, 1, 4);
}

void cProfileDisplay::operator delete(void* block) {}

cProfileDisplay::cProfileDisplay() {}

cProfileDisplay::~cProfileDisplay() {
    if (cProfileDisplay::sInstance) {
        cProfileDisplay::sInstance = 0;
    }
}
