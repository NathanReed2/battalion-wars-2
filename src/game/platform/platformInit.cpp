// Platform start-up (SDK init, the first-call GQR set-up) and shut-down.
#include "game/gtypes.h"
#include "game/sHeapArena.h"
#include "game/fastcast.h"
#include "revolution/DVD.h"
#include "revolution/OS.h"
#include "revolution/PAD.h"
#include "revolution/SC.h"
#include "revolution/VI.h"
#include "game/cLog.h"
#include "game/soundEngine.h"

class cStreamedAudioPlayerBase;

extern "C" {
void OSReport(const char* msg, ...);
}

extern void* gActiveLog;                  // active log
extern cStreamedAudioPlayerBase* gAudioPlayer;          // the audio player
u8 gFastCastInitialised;                            // the GQRs are set
#include "game/sFreelistSlot.h"

char kFastCastInitMessage[] = "OSInitFastCast\n";

// sets the quantisation registers on the first call
static inline void initFastCastOnce() {
    if (!gFastCastInitialised) {
        gFastCastInitialised = 1;
        OSInitFastCast();
        OSReport(kFastCastInitMessage);
    }
}

// (the arguments are not read)
extern "C" void fastCastInitOnce(int, int) {
    initFastCastOnce();
}

// the freelist slots all marked free, walked as findFreeSlot walks them
extern "C" void platformInit() {
    OSInit();
    initFastCastOnce();
    DVDInit();
    VIInit();
    PADInit();
    SCInit();
    while (SCCheckStatus() == 1) {
    }
    if (!gActiveLog) {
        logCreate();
    }
    if (!gAudioPlayer) {
        soundCreateDefaultPlayer();
    }
    heapSetUpArenas();
    debugLogInit();
    for (u8* p = gFreelistSlots; p + sizeof(sFreelistSlot) <= gFreelistSlots + sizeof(gFreelistSlots); p += sizeof(sFreelistSlot)) {
        sFreelistSlot* slot = (sFreelistSlot*)p;
        slot->mUsed = 0;
    }
}

extern "C" void platformShutDown() {
    debugLogShutDown();
    heapShutDown();
}

// The static object whose constructor runs the first-call set-up at start-up; a __dt__
class cFastCastInitialiser {
public:
    cFastCastInitialiser() {
        initFastCastOnce();
    }
    ~cFastCastInitialiser() {}

  int mReserved;     // 4 bytes, not read or written by any function of the unit
};

cFastCastInitialiser sFastCastInitialiser;
u8 gLockedCacheEnabled;                             // the locked cache is on (main, the movie players)
