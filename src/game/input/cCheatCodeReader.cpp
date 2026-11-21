// The cheat code reader.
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

// --- cCheatCodeReader: cheat code reader (and its base cCheatCodeReaderBase) ---

// The cheat sequence table (one sequence) and the reader's globals.
cCheatSequence cCheatCodeReader::sSequences[1] = {
    {"Dummy", "WUZZY", 1, 0, cCheatCodeReader::getLastCode},
};
char cCheatCodeReader::sButtonLetters[20] = {    // letter of each button number, 0 for none
    0, 0, 0, 0, 0, 0, 0, 0, 'L', 'R', 'D', 'U', 'Z', 0, 0, 'A', 'B', 'X', 'Y', 0
};
cCheatCodeReader* cCheatCodeReader::sInstance;
int (*cCheatCodeReader::sScanHook)(cCheatPadReader* source);
u8 cCheatCodeReader::sShowStringIds;
u8 cCheatCodeReader::sLoadSpecialDay;
int cCheatCodeReader::sSpecialDay;
s16 cCheatCodeReader::sBestSequence = -1;
const char* cCheatCodeReader::sLastCode = "OFF";

float cCheatCodeReader::sButtonValues[20];
extern float gGameTime;
#include "game/cControllerState.h"                 // here, where the type was declared before
#include "revolution/OS.h"
#include "game/cGameFile.h"
#include "game/textureLayer.h"
extern "C" {
cFxString copyMissionName(const cLevelDescription* mission);  // an inline of cGame.cpp
}
extern u32 gGameFrame;

struct cPlayerView {
  u8 pad_00[0xDC];
    cUnit* mpUnit;
};
struct cPlayerSlot {
  u32 pad_00[2];
  cPlayerView* mpLocalPlayer;
};
extern cPlayerSlot* gPlayerControllers;

cCheatCodeReader::cCheatCodeReader() {
    mId = gNoObject[0];
    cCheatCodeReader::sInstance = this;
    reset();
}

cCheatCodeReader::~cCheatCodeReader() {
    if (cCheatCodeReader::sInstance == this) {
        cCheatCodeReader::sInstance = 0;
    }
}

void cCheatCodeReader::scanButtons(void*) {
    int busy = gControllerState.mpController[0]->Update();
    gControllerState.mpController[0]->GetButtons();
    if (busy) {
        return;
    }
    cCheatPadReader source;
    source.mpController = gControllerState.mpController[0];
    source.mpReader = this;
    if (gControllerState.mpController[0]->GetButtonValue(0x13) > 50.0f) {
        mCode = -1;
    }
    if (sScanHook) {
        if (!sScanHook(&source)) {
            sScanHook = 0;
        }
        return;
    }
    char letter;
    s16 i;
    char pressed = 0;
    float threshold = 50.0f;
    for (i = 0; i < 20; ++i) {
        float value = gControllerState.mpController[0]->GetButtonValue(i);
        if (value > threshold && sButtonValues[i] < threshold) {
            letter = sButtonLetters[i];
            if (letter) {
                pressed = letter;
            }
        }
        sButtonValues[i] = value;
    }
    if (!pressed) {
        return;
    }
    sBestSequence = -1;
    for (int i = 0; i < 1; ++i) {
        cCheatSequence* seq = &sSequences[i];
        if (seq->mHandler && ((seq->mFlags & 2) || !gGame.mbFrontend) && pressed == seq->mPattern[seq->mPosition]) {
            if (!seq->mPattern[++seq->mPosition]) {
                matched(this, seq->mHandler, seq->mHandler());
                restartSequence();
                return;
            }
        } else if (seq->mPosition) {
            seq->mPosition = 0;
        }
        if (seq->mPosition) {
            if (sBestSequence < 0 || sSequences[sBestSequence].mPosition < seq->mPosition) {
                sBestSequence = i;
                mCode = -1;
            }
        }
    }
}

// a loop over the one-entry table (it unrolls); the code is the matched entry's index
void cCheatCodeReader::matched(cCheatCodeReader* reader, cCheatHandler code, int value) {
    for (int i = 0; i < 1; ++i) {
        if (sSequences[i].mHandler == code) {
            reader->mValue = value;
            reader->mTime = gGameTime;
            reader->mCode = i;
        }
    }
}

// a count-down walk over the one-entry table
void cCheatCodeReader::restartSequence() {
    sBestSequence = -1;
    cCheatSequence* seq = sSequences;
    int left = 1;
    while (left--) {
        seq->mPosition = 0;
        seq++;
    }
}

void cCheatCodeReader::drawOverlay() {
}

void cCheatCodeReader::updateFreeCamera() {
    switch (mState) {
    case 0:
        break;
    case 1:
        gCameraManager.setMode(6);
        mState = 2;
        break;
    case 2:
        break;
    case 3:
    default:
        gCameraManager.setMode(1);
        mState = 0;
        break;
    }
}

bool cCheatCodeReader::isFreeCameraActive() {
    return mState == 2;
}

void cCheatCodeReader::reset() {
    clearFlags();
    mValue = 0;
    mCode = -1;
    mTime = 0.0f;
    mField28 = 0;
    mField4C = 0;
    mField2C = 0;
    mState = 0;
    mField34 = 0;
    mField24 = 0;
    mId = gNoObject[0];
    mField3C = 0;
    mField40 = 0;
    mField44 = 0.0f;
    mField48 = 0;
    mField4D = 0;
    init(0);
    restartSequence();
    for (int i = 0; i < 20; ++i) {
        sButtonValues[i] = 0.0f;
    }
}

int cCheatCodeReader::getLastCode() {
    return (int)sLastCode;
}

int cCheatCodeReaderBase::isHudHidden() {
    return mFlag16;
}

void cCheatCodeReader::sendToUnit(const s32* id) {
    cUnit* unit = 0;
    if (*id == gNoObject[0]) {
        unit = gPlayerControllers->mpLocalPlayer->mpUnit;
    } else {
        cReflect* object = static_cast<cReflect*>(cReflectionManager::get().findObject(*reinterpret_cast<const cObjectId*>(id)));
        cUnit* candidate = object ? static_cast<cUnit*>(object) : 0;
        if (candidate && candidate->isKindOf(&cUnit::sClass)) {
            unit = candidate;
        }
    }
    if (unit) {
        cDamagedMessage message;
        if (cCheatCodeReader::sInstance->mField48 == 1) {
            unit->setHealthPercent(0);
            message.mFlag14 = 1;
        } else {
            unit->setHealthPercent(100);
        }
        unit->mpLastAttacker = 0;
        message.send(&static_cast<cMsgQueue&>(*unit));
    }
}

// Easter Sunday of the Gregorian year: March (3) or April (4) and the day of that month.
void cCheatCodeReader::getEasterDate(u32 year, u32* month, u32* day) {
    u32 a = year % 19;
    u32 century = year / 100;
    u32 h = (19 * a + (century - century / 4 - (8 * century + 13) / 25) + 15) % 30;
    u32 d = h - (h / 28) * (1 - (h / 28) * (29 / (h + 1)) * ((21 - a) / 11));
    u32 p = d - ((year + year / 4 + d + 2 - century + century / 4) % 7);
    *day = p + 28;
    *month = 3;
    if (*day > 31) {
        *month = 4;
        *day -= 31;
    }
}

int cCheatCodeReader::getSpecialDay() {
    int day = 0;
    OSCalendarTime now;
    OSTicksToCalendarTime(OSGetTime(), &now);
    u32 easterMonth;
    u32 easterDay;
    getEasterDate(now.year, &easterMonth, &easterDay);
    if (now.month == easterMonth && now.mday == easterDay) {
        day = 2;
    } else if (now.month == 12 && (u32)(now.mday - 24) <= 1) {
        day = 1;
    } else if (now.month == 10 && now.mday == 31) {
        day = 3;
    }
    return day;
}

void cCheatCodeReader::loadSpecialDayCheatFileIfRequested() {
    if (sLoadSpecialDay) {
        loadSpecialDayCheatFile();
    }
}

void cCheatCodeReader::loadSpecialDayCheatFile() {
    sSpecialDay = getSpecialDay();
    if (sSpecialDay) {
        char path[256];
        char fileName[256];
        char directory[256];
        char base[256];
        {
            cFxString name = copyMissionName(gGame.mpMissionInfo);
            copyTo(name, fileName, 256);
        }
        sprintf(path, "Data/CompoundFiles/%s_Cheat%d.btf", fileName, sSpecialDay);
        splitGamePath(directory, base, path);
        if (gameFileExists(directory, base)) {
            textureGroupLoad(directory, base, 0, 1);
        }
    }
}

float cCheatPadReader::read(int index) {
    int button;
    switch (index) {
    case 1:
        button = 0xc;
        break;
    case 2:
        button = 0xf;
        break;
    case 3:
        button = 0x10;
        break;
    case 4:
        button = 0x11;
        break;
    case 6:
        button = 0xe;
        break;
    case 7:
        button = 0xd;
        break;
    case 0:
        button = 0x13;
        break;
    case 16:
        button = 0xa;
        break;
    case 17:
        button = 9;
        break;
    case 18:
        button = 7;
        break;
    case 19:
        button = 8;
        break;
    default:
        button = index;
        break;
    }
    float value = mpController->GetButtonValue(button) - 50.0f;
    float excess = value - 10.0f;
    return excess >= 0.0f ? value : 0.0f;
}

int cCheatCodeReader::isGameFrozen() {
    return mField34;
}

void cCheatCodeReader::resetCheatState() {
    reset();
}

void cCheatCodeReader::initialise() {
}
