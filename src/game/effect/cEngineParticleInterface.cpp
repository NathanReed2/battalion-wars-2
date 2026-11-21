// cEngineParticleInterface: the effect engine's (Tequila) middle class. It answers the engine's questions about the platform: its
// memory, the time, the camera, text files and the objects it loads by name.
#include "game/cEngineParticleInterface.h"
#include "game/cTequilaModel.h"
#include "game/cTequilaVertexBuffer.h"
#include "game/cTequilaTexture.h"
#include "game/sTequilaHeap.h"
#include "game/cViewer.h"
#include "game/cMatrix4x4.h"
#include "game/cProbeHit.h"
#include "game/cWorld.h"
#include "game/cGameFile.h"
#include "game/gamefile_calls.h"
#include "game/net/os_types.h"
#include "game/net/settings_calls.h"
#include "game/drawState.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cParticleInterface.h"

// the whole of this destructor is cNetAllocator's
inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

extern s32 gCurrentMemoryFrame;                            // heap of the level being set up (1 or 2)
extern cViewer* gCurrentView;                  // the current view
extern sTequilaAxes gParticleIdentityAxes;                   // copied into both matrices

static u32 sObjectSize;                             // the size operator new was asked for
static int sOutOfMemoryCount;

const char* cEngineParticleInterface::getParticleDirectory() {
    return "";
}

// turnByRows over psXformDirInPlace
static inline void turnByRowsInPlace(void* d, const void* v, const void* m) {
    psXformDirInPlace(d, v, m);
}

// the attach point's position row
static inline const sVector4* positionOf(const cAttachPoint& attach) {
    return &attach.mPosition;
}

// The view matrix as a local 4 x 4 (rows: the camera's axes by column, then the inverse translation -(p turned), w of p) that
// nothing reads; mAxesByRow is copied from its columns.
void cEngineParticleInterface::updateCamera() {
    cViewer* view = gCurrentView;
    cAttachPoint& camera = view->mAttach;
    mAxesByColumn.m[0][0] = camera.mRight.x;
    mAxesByColumn.m[0][1] = camera.mUp.x;
    mAxesByColumn.m[0][2] = camera.mForward.x;
    mAxesByColumn.m[0][3] = 0.0f;
    mAxesByColumn.m[1][0] = camera.mRight.y;
    mAxesByColumn.m[1][1] = camera.mUp.y;
    mAxesByColumn.m[1][2] = camera.mForward.y;
    mAxesByColumn.m[1][3] = 0.0f;
    mAxesByColumn.m[2][0] = camera.mRight.z;
    mAxesByColumn.m[2][1] = camera.mUp.z;
    mAxesByColumn.m[2][2] = camera.mForward.z;
    mAxesByColumn.m[2][3] = 0.0f;
    cMatrix4x4 axes;
    axes.m[0][0] = camera.mRight.x;
    axes.m[0][1] = camera.mUp.x;
    axes.m[0][2] = camera.mForward.x;
    axes.m[0][3] = 0.0f;
    axes.m[1][0] = camera.mRight.y;
    axes.m[1][1] = camera.mUp.y;
    axes.m[1][2] = camera.mForward.y;
    axes.m[1][3] = 0.0f;
    axes.m[2][0] = camera.mRight.z;
    axes.m[2][1] = camera.mUp.z;
    axes.m[2][2] = camera.mForward.z;
    axes.m[2][3] = 0.0f;
    const sVector4* position = positionOf(camera);
    turnByRowsInPlace(axes.m[3], position, &axes);
    axes.m[3][0] = -axes.m[3][0];
    axes.m[3][1] = -axes.m[3][1];
    axes.m[3][2] = -axes.m[3][2];
    mAxesByRow.m[0][0] = axes.m[0][0];
    mAxesByRow.m[0][1] = axes.m[1][0];
    mAxesByRow.m[0][2] = axes.m[2][0];
    mAxesByRow.m[0][3] = 0.0f;
    mAxesByRow.m[1][0] = axes.m[0][1];
    mAxesByRow.m[1][1] = axes.m[1][1];
    mAxesByRow.m[1][2] = axes.m[2][1];
    mAxesByRow.m[1][3] = 0.0f;
    mAxesByRow.m[2][0] = axes.m[0][2];
    mAxesByRow.m[2][1] = axes.m[1][2];
    mAxesByRow.m[2][2] = axes.m[2][2];
    mAxesByRow.m[2][3] = 0.0f;
    mPosition.x = position->x;
    mPosition.y = position->y;
    mPosition.z = position->z;
    mPosition.w = position->w;
    mViewId = view->mId;
}

void cEngineParticleInterface::endRender() {
    endDrawPass();
}

void cEngineParticleInterface::beginParticleDraw() {
    beginDrawPass();
}

void cEngineParticleInterface::endParticleDraw() {
    endDrawPass();
}

void cEngineParticleInterface::beginMeshDraw() {
    tequilaBeginModelDraw();
}

void cEngineParticleInterface::endMeshDraw() {
    tequilaEndModelDraw();
}

void cEngineParticleInterface::render() {
    updateCamera();
    cParticleInterface::render();
    endRender();
}

bool cEngineParticleInterface::update(f32 amount, int flag) {
    u32 now = OSGetTick();
    mTime += (f32)(now - mLastTick) / (f32)OS_TIMER_CLOCK;
    mLastTick = now;
    return cParticleInterface::update(amount, flag);
}

int cEngineParticleInterface::init() {
    mFile = -1;
    mFileSize = 0;
    mMemoryFile = -1;
    mTime = 0.0f;
    mLastTick = OSGetTick();
    initDrawState(getDrawBufferSize());
    mpHeap = new sTequilaHeap;
    int heap;
    sTequilaHeap* tequilaHeap;
    const char* name;
    u32 size;
    heap = gCurrentMemoryFrame;
    size = getHeapSize();
    name = "Tequila Heap";
    tequilaHeap = mpHeap;
    tequilaHeap->mpBuffer = heapAlloc(size, heap, 10);
    tequilaHeap->mHeap.initFromBuffer(name, tequilaHeap->mpBuffer, size);
    mAxesByColumn = gParticleIdentityAxes;
    mAxesByRow = gParticleIdentityAxes;
    if (!cParticleInterface::init()) {
        shutdown();
        return 0;
    }
    return 1;
}

int cEngineParticleInterface::getHeapSize() {
    return 0x20000;
}

void cEngineParticleInterface::shutdown() {
    cParticleInterface::shutdown();
    shutdownDrawState();
    if (mpHeap) {
        delete mpHeap;
        mpHeap = 0;
        mHeapUsed = 0;
    }
}

int cEngineParticleInterface::getDrawBufferSize() {
    return 0x2000;
}

void cEngineParticleInterface::reloadTextures() {}

cTequilaTexture* cEngineParticleInterface::createTexture(const char* path) {
    return new cTequilaTexture(path);
}

cTequilaModel* cEngineParticleInterface::createModel(const char* path) {
    return new cTequilaModel(path);
}

void cEngineParticleInterface::destroyTexture(cTequilaTexture* object) {
    if (object) {
        delete object;
    }
}

void cEngineParticleInterface::destroyModel(cTequilaModel* object) {
    if (object) {
        delete object;
    }
}

cTequilaVertexBuffer* cEngineParticleInterface::createVertexBuffer(int) {
    return new cTequilaVertexBuffer;
}

void cEngineParticleInterface::destroyVertexBuffer(cTequilaVertexBuffer* object) {
    if (object) {
        delete object;
    }
}

void cEngineParticleInterface::setAdditiveBlend() {
    setFogBlend(2);
}

void cEngineParticleInterface::setAlphaBlend() {
    setFogBlend(1);
}

void cEngineParticleInterface::applyEffectMode(int mode) {
    setEffectMode(mode);
}

sVector4* cEngineParticleInterface::getCameraPosition() {
    return &mPosition;
}

sTequilaAxes* cEngineParticleInterface::getCameraAxesByColumn() {
    return &mAxesByColumn;
}

sTequilaAxes* cEngineParticleInterface::getCameraAxesByRow() {
    return &mAxesByRow;
}

// the terrain probe at (x, z), as getTerrainHeight fills it
static inline void probeAt(cWorld* world, f32 x, f32 z, cProbeHit* hit) {
    f32 xz[2];
    xz[0] = x;
    xz[1] = z;
    worldProbeTerrainAt(world, xz, hit);
}

static inline bool probeTerrainHeight(cWorld* world, const sVector4* position, f32* height) {
    cProbeHit hit;
    probeAt(world, position->x, position->z, &hit);
    *height = hit.mPosition.y;
    return *height > -1.0f;
}

// the terrain probe
static inline bool terrainHeightAt(cWorld* world, const sVector4* position, f32* height) {
    return probeTerrainHeight(world, position, height);
}

f32 cEngineParticleInterface::getTerrainHeight(const sVector4* position) {
    if (gWorldInstance) {
        f32 height;
        if (terrainHeightAt(gWorldInstance, position, &height)) {
            return height;
        }
    }
    return -999999.0f;
}

int cEngineParticleInterface::loadParticleFile(int file, int size) {
    int result = 0;
    void* buffer = arenaPushBlock(0x5346584D, size, 10);
    if (!buffer) {
        return 0;
    }
    readGameFile(file, buffer, size);
    mMemoryFile = openMemoryFile(buffer, size);
    if (mMemoryFile >= 0) {
        cGameFile* gameFile = getGameFile(file);
        result = tequilaLoadParticleFile(this, gameFile->mName, tequilaCountDefinitions(this) > 0);
    }
    arenaPopBlock(0x5346584D, 10);
    return result;
}

int cEngineParticleInterface::openFile(const char* path) {
    char directory[256];
    char name[256];
    if (mMemoryFile >= 0) {
        mFile = mMemoryFile;
        mMemoryFile = -1;
    } else {
        splitGamePath(directory, name, path);
        mFile = openGameFile(directory, name, 1);
    }
    if (mFile >= 0) {
        mFileSize = getGameFileSize(mFile);
        return 1;
    }
    mFileSize = 0;
    return 0;
}

int cEngineParticleInterface::isEndOfFile() {
    return 0;
}

int cEngineParticleInterface::readLine(char* line, int size) {
    char* c;
    if (mFile < 0 || mFileSize == 0) {
        return 1;
    }
    int i = 0;
    do {
        u32 position = getGameFilePosition(mFile);
        if (position == mFileSize) {
            line[i] = 0;
            return 1;
        }
        c = line + i;
        readGameFile(mFile, c, 1);
        if (*c == '\n') {
            *c = 0;
            for (int j = 0; j < i; j++) {
                if (line[j] == '\r') {
                    line[j] = 0;
                }
            }
            return 0;
        }
        i++;
    } while (i < size);
    *(line + i - 1) = 0;
    return 1;
}

void cEngineParticleInterface::rewindFile() {}

void cEngineParticleInterface::closeFile() {
    if (mFile >= 0) {
        closeGameFile(mFile);
        mFile = -1;
        mFileSize = 0;
    }
}

f32 cEngineParticleInterface::getTime() {
    return mTime;
}

f32 cEngineParticleInterface::getInterpolationAlpha() {
    return 1.0f;
}

void* cEngineParticleInterface::alloc(u32 size) {
    return heapAlloc(size, 1, 10);
}

void cEngineParticleInterface::free(void*) {}

void* cEngineParticleInterface::allocDynamic(u32 size) {
    void* block = mpHeap->mHeap.alloc(size);
    if (!block) {
        if (sOutOfMemoryCount++ == 0) {
            reportError("Tequila effect error: Out of dynamic heap memory!\nIncrease using Level Settings -> Global Particle Parameters -> Tequila Memory Heap Size\n");
        }
        if (sOutOfMemoryCount >= 30) {
            sOutOfMemoryCount = 0;
        }
    }
    mHeapUsed += mpHeap->mHeap.getBlockSize(block);
    return block;
}

void cEngineParticleInterface::freeDynamic(void* block) {
    mHeapUsed -= mpHeap->mHeap.getBlockSize(block);
    mpHeap->mHeap.free(block, 0);
}

void cEngineParticleInterface::reportError(const char*) {}

void cEngineParticleInterface::logMessage(const char*) {}

int cEngineParticleInterface::isSpawnBlocked() {
    return 0;
}

int cEngineParticleInterface::findCommand(const char*) {
    return -1;
}

// the rows of the matrix are the rotation's columns, the last row is the position
static inline void setTransform(cMatrix4x4& matrix, const sVector4* position, const sTequilaAxes* rotation) {
    matrix.m[0][0] = rotation->m[0][0];
    matrix.m[0][1] = rotation->m[1][0];
    matrix.m[0][2] = rotation->m[2][0];
    matrix.m[0][3] = 0.0f;
    matrix.m[1][0] = rotation->m[0][1];
    matrix.m[1][1] = rotation->m[1][1];
    matrix.m[1][2] = rotation->m[2][1];
    matrix.m[1][3] = 0.0f;
    matrix.m[2][0] = rotation->m[0][2];
    matrix.m[2][1] = rotation->m[1][2];
    matrix.m[2][2] = rotation->m[2][2];
    matrix.m[2][3] = 0.0f;
    matrix.m[3][0] = position->x;
    matrix.m[3][1] = position->y;
    matrix.m[3][2] = position->z;
    matrix.m[3][3] = 1.0f;
}

int cEngineParticleInterface::startNamedCommand(void* object, const sVector4* position, const sTequilaAxes* rotation) {
    static cMatrix4x4 matrix;
    setTransform(matrix, position, rotation);
    return executeNamedCommand(object, &matrix);
}

int cEngineParticleInterface::executeNamedCommand(void*, void*) {
    return 0;
}

int cEngineParticleInterface::startCommand(void* object, const sVector4* position, const sTequilaAxes* rotation) {
    static cMatrix4x4 matrix;
    setTransform(matrix, position, rotation);
    return executeCommand(object, &matrix);
}

int cEngineParticleInterface::executeCommand(void*, void*) {
    return 0;
}

void cEngineParticleInterface::stopCommand(int) {}

cEngineParticleInterface::cEngineParticleInterface() : mFile(-1), mFileSize(0), mMemoryFile(-1), mpHeap(0), mHeapUsed(0), mTime(0.0f), mLastTick(0), mViewId(0) {}

cEngineParticleInterface::~cEngineParticleInterface() {
    if (mpHeap) {
        delete mpHeap;
        mpHeap = 0;
        mHeapUsed = 0;
    }
}

void* cEngineParticleInterface::operator new(unsigned long size) {
    sObjectSize = size;
    return heapAlloc(size, 1, 10);
}

void cEngineParticleInterface::operator delete(void* block) {
    heapReleaseNoop(block, sObjectSize, 1, 10);
}

int cEngineParticleInterface::getHeapUsed() {
    return mHeapUsed;
}

// the static initialiser
static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);
