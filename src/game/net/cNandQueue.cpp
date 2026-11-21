// The NAND request queue with the save-file banner.
#include "game/net/cMpLevelStats.h"
#include "game/net/cEffectEmitter.h"
#include "game/net/cNandQueue.h"
#include "game/net/cWiiProfile.h"
#include "game/net/cNandFile.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/sdk_calls.h"
#include "game/net/cMatcher.h"
#include "game/net/cMissionData.h"
#include "game/cSceneRenderer.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/sHeapArena.h"
#include "game/cGameFile.h"

extern f32 gFrameRate;            // frames per second (60.0, written by cGameLoop)

// ---- NAND request queue and the save-file banner ----

static const char* const sBannerFile = "banner.bin";
static const char* const sLoadingDir = "/data/loading/";
static const char* const sLogoFile = "bwii_logo.tpl";
static const char* const sIconFile = "bwii_icon.tpl";

cBannerBuffer::cBannerBuffer() {
    mpBanner = 0;
}

int cBannerBuffer::alloc() {
    void* block = heapAlloc(sizeof(NANDBanner) + 0x20, 1, 4);
    mpBanner = (NANDBanner*)block;
    if (block) {
        mpBanner = (NANDBanner*)(((u32)block + 31) & ~31);      // 32-byte aligned
        memset(mpBanner, 0, sizeof(NANDBanner));
        return 1;
    }
    return 0;
}

void cBannerBuffer::release() {
}

int loadTpl(TPLPalette** palette, const char* directory, const char* name) {
    int file = openGameFile(directory, name, 1);
    if (file >= 0) {
        u32 size = getGameFileSize(file);
        readGameFile(file, *palette, size);
        closeGameFile(file);
        TPLBind(*palette);
        return 1;
    }
    return 0;
}

#if BUILD_VERSION < BW2_JP   // JP writes the banner text in place
const wchar_t* getText(u32 id) {
    if (id) {
        u32 first = gMissionData->getTextCount();
        return gMissionData->getTextAux(id + first)->mpText;
    }
    return L"";
}
#endif

int cBannerBuffer::build() {
    u8 buffer[0xA000];
#if BUILD_VERSION == BW2_JP
    // "Totsugeki!! Famicom Wars VS"; "This time, charge on the Wii!!"
    wchar_t title[32] = L"\x7a81\x6483!!\x30d5\x30a1\x30df\x30b3\x30f3\x30a6\x30a9\x30fc\x30ba\xff36\xff33";
    wchar_t comment[32] = L"\x4eca\x5ea6\x306f\x3001Wii\x3067\x7a81\x6483\x3043\x3063!!";
    NANDInitBanner(mpBanner, 0, title, comment);
#else
    NANDInitBanner(mpBanner, 0, getText(0x2D), getText(0x2E));
#endif
    TPLPalette* palette = (TPLPalette*)buffer;
    if (loadTpl(&palette, sLoadingDir, sLogoFile)) {
        TPLDescriptor* tpl = TPLGet((TPLPalette*)buffer, 0);
        memcpy(mpBanner->bannerTexture, tpl->textureHeader->data, sizeof(mpBanner->bannerTexture));
    } else {
        return 0;
    }
    if (loadTpl(&palette, sLoadingDir, sIconFile)) {
        for (u32 i = 0; i < NAND_BANNER_ICON_MAX_FRAME; i++) {
            TPLDescriptor* tpl = TPLGet((TPLPalette*)buffer, i);
            memcpy(&mpBanner->iconTexture[0][0] + i * NAND_BANNER_ICON_SIZE, tpl->textureHeader->data, NAND_BANNER_ICON_SIZE);   // the SDK declares the array [size][frame]
            mpBanner->iconSpeed = (mpBanner->iconSpeed & ~(3 << (i * 2))) | (2 << (i * 2));
        }
    } else {
        return 0;
    }
    return 1;
}

cNandRequest::cNandRequest() {
    reset();
}

void cNandRequest::reset() {
    mpPath = 0;
    mpBuffer = 0;
    mSize = 0;
    mKind = 0;
    mState = 0;
    mpNext = 0;
    mFlag = 1;
}

void cNandRequest::set(const char* path, void* buffer, u32 size, int kind, int flag) {
    mpPath = path;
    mpBuffer = buffer;
    mSize = size;
    mKind = kind;
    mState = NAND_STATE_QUEUED;
    mFlag = flag;
}

void cNandRequest::setPair(int first, int second, int kind) {
    mpPath = 0;
    mpBuffer = 0;
    mHalf[0] = first;
    mHalf[1] = second;
    mKind = kind;
    mState = NAND_STATE_QUEUED;
    mFlag = 0;
}

cNandQueue::cNandQueue() : mpHead(0) {
}

cNandQueue::~cNandQueue() {
}

void cNandQueue::init() {
    gNandFile.init();
    mBanner.alloc();
    gResetHandler->mpIdleWait = waitForNandIdle;
}

void cNandQueue::startRequest() {
    cNandRequest* request = mpHead;
    int started = 0;
    switch (request->mKind) {
    case NAND_REQUEST_CREATE:
        started = gNandFile.requestCreate(request->mpPath, request->mpBuffer, request->mSize, request->mFlag);
        break;
    case NAND_REQUEST_READ:
        started = gNandFile.requestRead(request->mpPath, request->mpBuffer, request->mSize);
        break;
    case NAND_REQUEST_WRITE:
        started = gNandFile.requestWrite(request->mpPath, request->mpBuffer, request->mSize);
        break;
    case NAND_REQUEST_DELETE:
        started = gNandFile.requestDelete(request->mpPath);
        break;
    case NAND_REQUEST_5:
        started = gNandFile.requestCreateDir(request->mpPath);
        break;
    case NAND_REQUEST_6:
        started = gNandFile.requestChangeDir(request->mpPath);
        break;
    case NAND_REQUEST_7:
        started = gNandFile.requestCheck(request->mHalf[0], request->mHalf[1]);
        break;
    }
    if (started) {
        mpHead->mState = NAND_STATE_RUNNING;
    }
}

void cNandQueue::pollRequest() {
    gNandFile.update();
    if (gNandFile.getBusyState() != CARDERR_BUSY) {
        mpHead->mState = NAND_STATE_DONE;
    }
}

void cNandQueue::retireRequest() {
    cNandRequest* request = mpHead;
    if (gNandFile.getBusyState() == 0) {
        mpHead = request->mpNext;
        if (request) {
            request->reset();
        }
    } else {
        while (request) {
            mpHead = request->mpNext;
            if (request) {
                request->reset();
            }
            request = mpHead;
        }
    }
}

void cNandQueue::update() {
    if (!mpHead) {
        return;
    }
    switch (mpHead->mState) {
    case NAND_STATE_QUEUED:
        startRequest();
        break;
    case NAND_STATE_RUNNING:
        pollRequest();
        break;
    case NAND_STATE_DONE:
        retireRequest();
        break;
    }
}

void cNandQueue::shutdown() {
    gNandFile.shutdown();
    mBanner.release();
}

cNandRequest* cNandQueue::allocRequest() {
    cNandRequest* request = 0;
    for (int i = 0; i < 16; i++) {
        if (mRequest[i].mState == NAND_STATE_FREE) {
            request = &mRequest[i];
            break;
        }
    }
    if (request) {
        request->mpNext = mpHead;
        mpHead = request;
    }
    return request;
}

int cNandQueue::post(const char* path, void* buffer, u32 size, int kind, int flag) {
    cNandRequest* request = allocRequest();
    if (request) {
        request->set(path, buffer, size, kind, flag);
        return 1;
    }
    return 0;
}

int cNandQueue::postPair(int first, int second, int kind) {
    cNandRequest* request = allocRequest();
    if (request) {
        request->setPair(first, second, kind);
        return 1;
    }
    return 0;
}

int cNandQueue::postRead(const char* path, void* buffer, u32 size) {
    return post(path, buffer, size, NAND_REQUEST_READ, 1);
}

int cNandQueue::postCreate(const char* path, void* buffer, u32 size) {
    return post(path, buffer, size, NAND_REQUEST_CREATE, 1);
}

int cNandQueue::postWrite(const char* path, void* buffer, u32 size) {
    return post(path, buffer, size, NAND_REQUEST_WRITE, 1);
}

int cNandQueue::postDelete(const char* path) {
    return post(path, 0, 0, NAND_REQUEST_DELETE, 0);
}

int cNandQueue::postCreateWithBanner(const char* path, void* buffer, u32 size) {
    if (!mBanner.build()) {
        return 0;
    }
    if (!post(path, buffer, size, NAND_REQUEST_CREATE, 1)) {
        return 0;
    }
    int posted = post(sBannerFile, mBanner.mpBanner, sizeof(NANDBanner), NAND_REQUEST_CREATE, 0);
    return posted;
}

int cNandQueue::postDeleteWithBanner(const char* path) {
    if (!post(path, 0, 0, NAND_REQUEST_DELETE, 1)) {
        return 0;
    }
    int posted = post(sBannerFile, 0, 0, NAND_REQUEST_DELETE, 1);
    return posted;
}

int cNandQueue::postPath5(const char* path) {
    if (!path || !*path) {
        return 0;
    }
    return post(path, 0, 0, NAND_REQUEST_5, 0);
}

int cNandQueue::postPath6(const char* path) {
    if (!path || !*path) {
        return 0;
    }
    return post(path, 0, 0, NAND_REQUEST_6, 0);
}

int cNandQueue::postRange(int first, int second) {
    if (!first && !second) {
        return 0;
    }
    return postPair(first, second, NAND_REQUEST_7);
}

void waitForNandIdle() {
    cNandQueue* queue = &gNandQueue;
    bool busy = true;
    f32 seconds = 4.0f;                 // time limit
    f32 fps = gFrameRate;
    u32 frames = (u32)(seconds * fps);
    while (busy) {
        busy = queue->mpHead != 0;
        if (busy) {
            queue->update();
            VIWaitForRetrace();
            frames--;
            if (frames == 0) {
                busy = false;
            }
        }
    }
}

// (static initialiser)
cNandQueue gNandQueue;
