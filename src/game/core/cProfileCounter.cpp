// The profiling counters' manager and counters.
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
#include "game/net/cKNETSession.h"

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

extern "C" char* strcpy(char* dst, const char* src);
extern const float kNearlyOne;              // 0.95: weight of the old value in the moving averages
static const float kNewWeight = 1.0f - 0.95f;     // weight of the new value, as the float subtraction

// The counters' manager and the counters
#include "game/cProfileCounterManager.h"
#include "game/cProfileCounter.h"

void cProfileCounterManager::resetAll() {
    mFrame = 0;
    mMaxTotal = 0.0f;
    mTotal = 0.0f;
    for (u32 i = 0; i < mCount; ++i) {
        mCounters[i]->reset();
    }
}

void cProfileCounterManager::update() {
    if (++mFrame == 0) {
        resetAll();
    }
    for (u32 i = 0; i < mCount; ++i) {
        mCounters[i]->update();
    }
    float sum = 0.0f;
    mTotal = sum;
    for (u32 i = 0; i < mCount; ++i) {
        mTotal += mCounters[i]->getAverageTime();
        sum += mCounters[i]->getPeriodTime();
        if (sum > mMaxTotal) {
            mMaxTotal = sum;
        }
    }
}

void cProfileCounterManager::add(cProfileCounter* counter) {
    if (mCount >= 255) {
        return;
    }
    mCounters[mCount++] = counter;
}

// nothing calls it; exported so that the link keeps it
__declspec(export) void cProfileCounterManager::empty() {}

// the last counter through a pointer one past it
void cProfileCounterManager::remove(cProfileCounter* counter) {
    int count = mCount;
    for (int i = 0; i < count; ++i) {
        if (mCounters[i] == counter) {
            if (i == count - 1) {
                mCount = mCount - 1;
                return;
            }
            cProfileCounter** last = &mCounters[mCount];
            mCounters[i] = last[-1];
            mCount = mCount - 1;
            return;
        }
    }
}

void cProfileCounterManager::report(char* buffer, int size) {
    if (size >= 0x80) {
        int i;
        int count = 0;
        int maxCount = 0;
        for (i = 0; i < mCount; ++i) {
            count += mCounters[i]->getPeriodCount();
            maxCount += mCounters[i]->getMaxPeriodCount();
        }
        sprintf(buffer, "%20s %4d, %4d, %8.2f, %8.2f", "Totals", count, maxCount, mTotal, mMaxTotal);
    }
}

cProfileCounter::cProfileCounter(const char* name) {
    mCount = 0;
    mAverage = 0.0f;
    mRecentMax = 0;
    mMax = 0;
    mRecentFrame = -1;
    mPeriodCount = 0;
    mAveragePeriodCount = 0.0f;
    mMaxPeriodCount = 0;
    mPeriodStart = 0;
    mPeriodTime = 0.0f;
    mAverageTime = 0.0f;
    mMaxTime = 0.0f;
    strcpy(mName, name);
    cProfileCounterManager::get().add(this);
}

cProfileCounter::~cProfileCounter() {
    cProfileCounterManager::get().remove(this);
}

void cProfileCounter::reset() {
    mCount = 0;
    mAverage = 0.0f;
    mRecentMax = 0;
    mMax = 0;
    mRecentFrame = -1;
    mTime = 0.0f;
    mPeriodCount = 0;
    mLastPeriodCount = 0;
    mAveragePeriodCount = 0.0f;
    mMaxPeriodCount = 0;
    u32 now;
    getTimeMs(reinterpret_cast<int*>(&now));
    mPeriodStart = now;
    mPeriodTime = 0.0f;
    mAverageTime = 0.0f;
    mMaxTime = 0.0f;
}

// the manager's frame
static inline u32 profileFrame() {
    u32 frame = cProfileCounterManager::get().mFrame;
    return frame;
}

void cProfileCounter::update() {
    u32 frame = profileFrame();
    mAverage = kNewWeight * (float)mCount + kNearlyOne * mAverage;
    if (mCount > mRecentMax || 1800.0f + (float)mRecentFrame < (float)frame) {
        mRecentMax = mCount;
        mRecentFrame = frame;
        if (mCount > mMax) {
            mMax = mCount;
        }
    }
    mPeriodCount += mCount;
    mPeriodTime += mTime;
    u32 now;
    getTimeMs(reinterpret_cast<int*>(&now));
    if (0.001f * (float)(int)(now - mPeriodStart) >= 1.0f) {
        if (mPeriodCount > mMaxPeriodCount) {
            mMaxPeriodCount = mPeriodCount;
        }
        if (mPeriodTime > mMaxTime) {
            mMaxTime = mPeriodTime;
        }
        u32 count = mPeriodCount;
        mAveragePeriodCount = kNewWeight * (float)count + kNearlyOne * mAveragePeriodCount;
        mAverageTime = kNewWeight * mPeriodTime + kNearlyOne * mAverageTime;
        mLastPeriodTime = mPeriodTime;
        mLastPeriodCount = count;
        mPeriodCount = 0;
        mPeriodTime = 0.0f;
        u32 restart;
        getTimeMs(reinterpret_cast<int*>(&restart));
        mPeriodStart = restart;
    }
    mCount = 0;
    mTime = 0.0f;
}

void cProfileCounter::report(char* buffer, int size) {
    if (size >= 0x80) {
        sprintf(buffer, "%20s %4d, %4d, %8.2f, %8.2f", mName, getPeriodCount(), getMaxPeriodCount(), getAverageTime(),
                getMaxTime());
    }
}

u32 cProfileCounter::getPeriodCount() const {
    return mLastPeriodCount;
}

u32 cProfileCounter::getMaxPeriodCount() const {
    return mMaxPeriodCount;
}

float cProfileCounter::getPeriodTime() const {
    return mLastPeriodTime;
}

float cProfileCounter::getAverageTime() const {
    return mAverageTime;
}

float cProfileCounter::getMaxTime() const {
    return mMaxTime;
}
