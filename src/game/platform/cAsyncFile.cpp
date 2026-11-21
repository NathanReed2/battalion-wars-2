// The file layer: the file handler table, cAsyncFile reads on the disc or the host (DVD or PC) and the opening banner
// read that keeps the disc drive awake.
#include "game/cWorld.h"
#include "game/cCompoundFileLoader.h"
#include "game/cAnimatedModel.h"
#include "game/sAreaCylinder.h"
#include "game/cProbeHit.h"
#include "game/sVectorXZ.h"
#include "game/sWaterHit.h"
#include "game/sVector3.h"
#include "game/sSegment.h"
#include "game/cStreamingBufferAllocation.h"
#include "game/cWorldChunkRead.h"
#include "game/gamefile_calls.h"
#include "game/cGameFile.h"
#include "game/cShoreGrids.h"
#include "game/cAsyncFileHost.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/net/libc.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"                 // absf
#include "revolution/DVD.h"
#include "game/engine_core_calls.h"
#include "game/sBoundsXZ.h"
#include "game/camera_fade_calls.h"
#include "game/sLockedCache.h"
#include "game/cViewer.h"
#include "game/fastSqrt.h"
#include "game/cWorldChunk.h"
#include "game/net/placement_new.h"
#include "game/sGraphicsState.h"
#include "game/sU8ColorInit.h"
#include "game/cSkydome.h"
#include "game/engine_unit_calls.h"
#include "game/texture_layer_calls.h"
#include "game/scalar_ops.h"
#include "game/fxMath.h"
#include "game/cAsyncFile.h"
#include "game/drawState.h"

// SDK functions this unit uses that the SDK headers do not declare.
extern "C" {
s32 DVDGetTransferredSize(DVDFileInfo* file);   // the SDK header lacks it
int stricmp(const char*, const char*);
void heightFieldUpdateAndInvalidateTextures(void*, f32, f32);
}

extern u32 gFrameCounter;                        // frame counter

// A file system the file layer can hand a path to (the table sFileHandlers; no unit fills it in)
class cFileHandler {
public:
    virtual void mount();
    virtual void unmount();
    virtual void exists();
    virtual int open();
};
struct sFileHandlerEntry {
  const char* mpName;
  cFileHandler* mpHandler;
};

static u8 sUseDvd = 1;                          // files are read from the disc, else from the PC
static sFileHandlerEntry* sFileHandlers;
static u32 sNumFileHandlers;
static u32 sLastReadTime;                       // gFrameCounter when the last wait read ended
static u32 sBannerInterval;                     // frames between two reads of the banner (0: never)
static u8 sBannerReading;
static cAsyncFile sOpeningBanner;               // "opening.bnr"
static u8 sBannerBuffer[0x400] __attribute__((aligned(32)));   // a DVD read destination (32-byte aligned)

extern "C" int fileHandlerFindIndexByName(const char* name) {
    sFileHandlerEntry* entry = sFileHandlers;
    for (u32 i = 0; i < sNumFileHandlers; i++) {
        if (stricmp(entry->mpName, name) == 0) {
            return i;
        }
        entry++;
    }
    return -1;
}

// mode 1 only
extern "C" int fileHandlerOpen(const char* name, u32 mode) {
    if (mode != 1 || !sFileHandlers) {
        return -1;
    }
    int index = fileHandlerFindIndexByName(name);
    if (index < 0) {
        return -1;
    }
    return sFileHandlers[index].mpHandler->open();
}

cAsyncFile::cAsyncFile() {
    __ct__14cAsyncFileHostFv(mHost);
    asyncFileReset(this);
}

cAsyncFile::~cAsyncFile() {
    asyncFileClose(this);
    __dt__14cAsyncFileHostFv(mHost, -1);
}

extern "C" u8 fileSetUseDvd(int onDisc) {
    u8 old = sUseDvd;
    sUseDvd = onDisc;
    return old;
}

extern "C" void asyncFileReset(cAsyncFile* file) {
    file->mOnDisc = sUseDvd;
    file->mOpen = 0;
    file->mLength = 0;
    file->mpDone = 0;
    file->mReading = 0;
    file->mResult = 0;
}

extern "C" int asyncFileOpen(cAsyncFile* file, const char* path) {
    if (sUseDvd) {
        if (DVDOpen(path, (DVDFileInfo*)file)) {
            file->mOnDisc = 1;
            file->mOpen = 1;
            file->mLength = file->mInfo.length;
            return 1;
        }
    } else {
        char local[0x100];
        strcpy(local, path);
        for (char* p = local; *p; p++) {
            if (*p == '/') {
                *p = '\\';
            }
        }
        if (fileHostOpen(file->mHost, local, 0)) {
            file->mOnDisc = 0;
            file->mOpen = 1;
            file->mLength = fileHostGetLength(file->mHost);
            return 1;
        }
    }
    return 0;
}

extern "C" void asyncFileClose(cAsyncFile* file) {
    if (file->mOpen) {
        if (file->mOnDisc) {
            DVDClose((DVDFileInfo*)file);
        } else {
            fileHostClose(file->mHost);
        }
        file->mOpen = 0;
    }
}

extern "C" u32 asyncFileGetLength(cAsyncFile* file) {
    return file->mLength;
}

extern "C" void asyncFileReadCallback(int result, cAsyncFile* file) {
    file->mResult = result;
    file->mReading = 0;
}

extern "C" void asyncFileReadCallbackNotify(int result, cAsyncFile* file) {
    file->mResult = result;
    file->mReading = 0;
    if (file->mpDone) {
        file->mpDone(result, file);
    }
}

extern "C" void fileWaitPollUpdate() {
    if (gResetHandler) {
        resetUpdate(gResetHandler);
    }
    gDiscErrorScreen->update();
}

extern "C" int asyncFileReadBlocking(cAsyncFile* file, void* buffer, u32 length, u32 offset) {
    if (!file->mOpen) {
        return 0;
    }
    int result = 0;
    if (file->mOnDisc) {
        result = DVDReadPrio((DVDFileInfo*)file, buffer, length, offset, 2);
    } else {
        asyncFileReadAsync(file, buffer, length, offset, 0);
    }
    file->mReading = 0;
    sLastReadTime = gFrameCounter;
    return result;
}

extern "C" int asyncFileReadAndWait(cAsyncFile* file, void* buffer, u32 length, u32 offset) {
    return asyncFileReadAsync(file, buffer, length, offset, 0);
}

// starts a read of length bytes at offset into buffer; done is told when it ends. A disc read without done
// waits for the end (polling the update); a PC file read happens at once
extern "C" int asyncFileReadAsync(cAsyncFile* file, void* buffer, u32 length, u32 offset, void (*done)(int, cAsyncFile*)) {
    if (!file->mOpen) {
        return 0;
    }
    file->mpDone = done;
    if (file->mOnDisc) {
        if (done) {
            file->mReading = 1;
            if (!DVDReadAsyncPrio((DVDFileInfo*)file, buffer, length, offset,
                                  (DVDAsyncCallback)asyncFileReadCallbackNotify, 2)) {
                return 0;
            }
            sLastReadTime = gFrameCounter;
        } else {
            file->mReading = 1;
            if (!DVDReadAsyncPrio((DVDFileInfo*)file, buffer, length, offset, (DVDAsyncCallback)asyncFileReadCallback, 2)) {
                return 0;
            }
            sLastReadTime = gFrameCounter;
            while (file->mReading) {
                fileWaitPollUpdate();
            }
        }
        return 1;
    }
    u32 position = fileHostGetPosition(file->mHost);
    if (position != offset) {
        fileHostSeek(file->mHost, offset, 0);
    }
    fileHostRead(file->mHost, buffer, length);
    if (file->mpDone) {
        file->mpDone(0, file);
    }
    file->mReading = 0;
    sLastReadTime = gFrameCounter;
    return 1;
}

extern "C" int asyncFileCancel(cAsyncFile* file) {
    if (file->mOpen && file->mOnDisc) {
        file->mReading = 0;
        return DVDCancel((DVDCommandBlock*)file);
    }
    return 0;
}

extern "C" u32 asyncFileGetTransferredSize(cAsyncFile* file) {
    u32 result = DVDGetTransferredSize((DVDFileInfo*)file);
    fileWaitPollUpdate();
    return result;
}

extern "C" int fileExists(const char* path) {
    if (sUseDvd) {
        return DVDConvertPathToEntrynum(path) >= 0;
    }
    cAsyncFile file;
    if (asyncFileOpen(&file, path)) {
        asyncFileClose(&file);
        return 1;
    }
    return 0;
}

extern "C" int fileGetDiscSize(const char* path) {
    int entry = DVDConvertPathToEntrynum(path);
    if (entry >= 0) {
        sDvdFileInfo info;
        if (DVDFastOpen(entry, (DVDFileInfo*)&info)) {
            int length = info.length;
            DVDClose((DVDFileInfo*)&info);
            return length;
        }
        return -1;
    }
    return -1;
}

extern "C" u32 asyncFileGetDvdStatus(cAsyncFile* file) {
    if (sUseDvd) {
        return DVDGetCommandBlockStatus((DVDCommandBlock*)file);
    }
    return 0;
}

extern "C" void openingBannerOnReadDone(int, cAsyncFile*) {
    sBannerReading = 0;
    asyncFileClose(&sOpeningBanner);
}

extern "C" void openingBannerStartRead() {
    if (!sBannerReading) {
        if (asyncFileOpen(&sOpeningBanner, "opening.bnr")) {
            sBannerReading = 1;
            asyncFileReadAsync(&sOpeningBanner, sBannerBuffer, 0x100, 0, openingBannerOnReadDone);
        }
    }
}

extern "C" void openingBannerReadIfDue() {
    if (!sBannerInterval) {
        return;
    }
    if (sLastReadTime + sBannerInterval > gFrameCounter) {
        return;
    }
    openingBannerStartRead();
}

extern "C" void openingBannerSetInterval(int interval) {
    sBannerInterval = interval;
}
