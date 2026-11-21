// The program's entry: main, the set-up it runs first, the system heap behind malloc and free, and the assert handler
// that asks the player which way to go.
#include "game/version.h"
#include "game/net/cGame.h"
#include <stdio.h>
#include "game/net/placement_new.h"
#include "game/gamefile_calls.h"
#include "game/sSystemMallocHeap.h"
#include "game/cNullLog.h"
#include "game/cStreamedAudioPlayer.h"
#include "game/cControllerState.h"
#include "game/cFxStringPool.h"
#include "revolution/DVD.h"
#include "revolution/VI.h"
#include "game/net/cMoviePlayer.h"
#include "game/cAsyncFile.h"
#include "game/cDiscErrorScreenFont.h"
#include "game/cFlatDecal.h"
#include "game/cGameFile.h"
#include "game/platformInit.h"

// the sound stream player, built in place in the storage cStreamedAudioPlayer.cpp reserves
extern cStreamedAudioPlayer gStreamedAudioPlayer;

// is the out-of-line copy of this inline destructor; is sSystemMallocHeap's.
inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

// the first word is the stream buffer size handed to the game-file layer
static u32 sStreamSizes[3] = {0x30000, 0, 0};

// the heap's name
char gSystemHeapName[] = "SystemMallocHeap";

// the engine set-up block, the defaults with two limits changed
static sEngineInit sInit;

// the constructor is inlined into the static initialiser
inline sSystemMallocHeap::sSystemMallocHeap() : mSize(0), mpBuffer(0) {
    fastCastInitOnce(0, 0);
    if (!gLockedCacheEnabled) {
        LCEnable();
        gLockedCacheEnabled = 1;
    }
    u32 size = 0x8B000;
    mSize = size;
    mpBuffer = mem2ArenaTake(size);
    mHeap.initFromBuffer(gSystemHeapName, mpBuffer, size);
    initFxStringPool();
}

// constructed by the static initialiser
sSystemMallocHeap gSystemMallocHeap;

// the build name
char gBuildName[] = "B2.29";

extern "C" void* malloc(u32 size) {
    return gSystemMallocHeap.mHeap.allocAligned(size, 32);
}

extern "C" void free(void* block) {
    gSystemMallocHeap.mHeap.freeAligned(block, 0);
}

extern "C" void* __sys_alloc(unsigned int size) {
    return malloc(size);
}

extern "C" void __sys_free(void* block) {
    free(block);
}

// The assert handler (set in main): the player picks A (continue, 0), B (suppress, 1) or X (break, 2) on the controller.
int assertPrompt() {
    gcncHardwarePad* controller = gControllerState.mpController[0];
    if (!controller) {
        return 2;
    }
    printf("A - continue, B - suppress, X - break\n");
    float zero = 0.0f;                                  // a button's analogue value when it is up
    for (;;) {
        controller->Update();
        controller->GetButtons();
        float value = controller->GetButtonValue(0x10);
        bool released = !(value != zero);              // NaN counts as released too
        if (!released) {
            printf(" : Suppressed\n");
            return 1;
        }
        value = controller->GetButtonValue(0x11);
        if (value != zero) {
            printf(" : BREAK !\n");
            return 2;
        }
        value = controller->GetButtonValue(0xF);
        if (value != zero) {
            printf(" : Continuing\n");
            return 0;
        }
        VIWaitForRetrace();
    }
}

// Start-up: the language, the logs, the platform, the game-file layer and the engine with the default limits.
void initSystem() {
#if BUILD_VERSION >= BW2_JP
    char version[] = "Version 845";
#elif BUILD_VERSION >= BW2_EU
    char version[] = "Version 785";
#else
    char version[] = "Version 744";
#endif
    static char sBuild[4] = {version[8], version[9], version[10]};
#if BUILD_VERSION == BW2_JP
    setLanguageMask(0x20);                              // JP: Japanese only
#elif BUILD_VERSION == BW2_EU
    setLanguageMask(0x1F);                              // EU: five languages
#else
    setLanguageMask(1);
#endif
    fileSetUseDvd(1);
    openingBannerSetInterval(0x78);
    new (gLog) cNullLog;
    new (&gStreamedAudioPlayer) cStreamedAudioPlayer;
    platformInit();
    if (consoleGetKind() == 3) {
#if BUILD_VERSION == BW2_JP
        DVDGenerateDiskID(const_cast<DVDDiskID*>(DVDGetCurrentDiskID()), "G8WJ", "01", 0, 0);
#elif BUILD_VERSION == BW2_EU
        DVDGenerateDiskID(const_cast<DVDDiskID*>(DVDGetCurrentDiskID()), "G8WP", "01", 0, 0);
#else
        DVDGenerateDiskID(const_cast<DVDDiskID*>(DVDGetCurrentDiskID()), "G8WE", "01", 0, 0);
#endif
    }
    gPlatformInitDone = 1;
#if BUILD_VERSION == BW2_JP
    sForceLanguageFlag[0] = 1;                          // JP: Japanese text whatever the console's language
#endif
    gameFileStartUp("foo", sStreamSizes);
    sInit = gEngineInitDefaults;
    sInit.mSpriteCount = 800;
    sInit.mTextureCount = 700;
#if BUILD_VERSION == BW2_EU
    engineStart(0, &sInit, 0xE0000, 0x1000);            // EU: 50 Hz video (EuRGB60 when set)
#else
    engineStart(1, &sInit, 0xE0000, 0x1000);
#endif
    discErrorScreenStartUp();
    gBuildNameString = gBuildName;
    gBuildNumberString = sBuild;
    cMoviePlayer::create();                             // the movie player
}

void shutdownSystem() {
    cMoviePlayer::destroy();
    engineShutDown();
    gameFileShutDown();
    platformShutDown();
}

int main() {
    initSystem();
    gGame.init();
    assertSetHandler(assertPrompt);
    gFxStringsPermanent = 0;
    while (gGame.update()) {
    }
    gGame.shutdown();
    shutdownSystem();
    return 0;
}
