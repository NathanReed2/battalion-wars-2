// The root of the effect engine, cParticleInterface ("Particle Interface"): the interface the game talks to
// and its forwarding to the particle system, the definitions and the sets.
#include "game/cParticleInterface.h"
#include "game/cEffectPlatform.h"
#include "game/cEngineParticleInterface.h"
#include "game/tequila.h"
#include "game/cTequilaFrameOfReference.h"
#include "game/cTequilaSimpleSprite.h"
#include "game/sLockedCache.h"
#include "revolution/OS.h"
#include "game/sVector4.h"
#include "game/tequilaTables.h"
#include "game/tequilaParticleSet.h"
#include "game/cTequilaParticleList.h"
#include "game/cTequilaParticleSystem.h"

static inline sLockedCache* lockedCache() {
    return (sLockedCache*)OS_CACHE_BASE;
}

extern "C" {
void tequilaClearSinCosCopyFlag(void*);
void tequilaSetUpFogAndClip(void*);
}

extern cParticleInterface* gParticleInterface;
extern int gTequilaDrawMode;                // the draw mode
extern int gTequilaFlaggedNodesOnly;

cParticleInterface::cParticleInterface() {
    if (gParticleInterface) {
        reportError("Particle Interface instantiated multiple times");
    }
    mbDrawParticleLists = 0;
    mbAdvanceFrame = 1;
    mbSortParticles = 1;
    gParticleInterface = this;
    mpStripVerticesA = 0;
    mpStripVerticesB = 0;
    mStripCountA = 0;
    mStripCountB = 0;
}

void cParticleInterface::reportError(const char*) {}

cParticleInterface::~cParticleInterface() {
    gParticleInterface = 0;
}

// sets the engine up: the sine table, the empty list of definitions, the blocks of particles and the pool of links; 1
int cParticleInterface::init() {
    tequilaFillSinCosTable();
    tequilaResetSets();
    gTequilaParticleSystem.mTime = 0.0f;
    gTequilaParticleSystem.mpBlocks = 0;
    gTequilaParticleSystem.mpFree = 0;
    gTequilaParticleSystem.mLive = 0;
    int blocks = gParticleInterface->getBlockCount();
    for (int i = 0; i < blocks; i++) {
        void* block = sTequilaAllocated::operator new(sizeof(sTequilaBlock));
        if (block) {
            __ct__13sTequilaBlockFv((sTequilaBlock*)block);
        }
    }
    cParticleInterface* engine = gParticleInterface;
    int particles = engine->getParticlesPerBlock();
    int count = engine->getBlockCount();
    tequilaCreateLinkPool(count * particles);
    gTequilaNodeChain.mpHead = 0;
    tequilaCopySinCosTable(lockedCache());
    mpStripVerticesA = (u32)lockedCache();
    mpStripVerticesB = (u32)lockedCache() + 0x600;
    tequilaClearSinCosCopyFlag(lockedCache());
    return 1;
}

// shuts the system, the definitions and the sets down
void cParticleInterface::shutdown() {
    tequilaClearSystem(&gTequilaParticleSystem);
    tequilaBlockFree(gTequilaParticleSystem.mpBlocks, 1);
    tequilaFreeLinkPool();
    gTequilaParticleSystem.mpBlocks = 0;
    tequilaChainDeleteNodes(&gTequilaNodeChain);
    tequilaFreeSets();
    gTequilaNodeChain.mpHead = 0;
    gTequilaNodeChain.mCount = 0;
    tequilaFreeSets();
    mpStripVerticesA = 0;
    mpStripVerticesB = 0;
}

extern "C" void tequilaStartEffect(cEffectPlatform*, int index, cEffectHandle* handle, const sVector4* position, int a, int b) {
    tequilaStartParticle(&gTequilaParticleSystem, (cTequilaNode*)index, handle, position, a, b, 0);
}

// sets the value of a definition (index is the definition, as in tequilaFindDefinition)
// (cEffectManager's stopEffect calls it with two arguments)
extern "C" void tequilaSetDefinitionMode(cEffectPlatform*, int index, int value) {
    tequilaNodeSetMode((cTequilaNode*)index, value);
}

extern "C" void tequilaSetDrawMode(int mode) {
    gTequilaDrawMode = mode;
}

// one update step of the system; true while instances are still running
bool cParticleInterface::update(f32 amount, int flag) {
    tequilaCopySinCosTable(lockedCache());
    beginFrame();
    int running = tequilaUpdateSystem(&gTequilaParticleSystem, amount, flag) != 0;
    tequilaClearSinCosCopyFlag(lockedCache());
    return running;
}

extern "C" void tequilaInterpolateEffects(cEffectPlatform* engine) {
    tequilaCopySinCosTable(lockedCache());
    engine->beginFrame();
    tequilaSystemInterpolateHandles(&gTequilaParticleSystem);
    tequilaClearSinCosCopyFlag(lockedCache());
}

void cParticleInterface::advanceFrame() {
    gTequilaParticleSystem.mFrame = gTequilaParticleSystem.mFrame + 1;
}

void cParticleInterface::sortParticles() {
    tequilaSortParticleLists(&gTequilaParticleSystem);
}

// one frame: the system's update steps in the engine's order
void cParticleInterface::render() {
    if (mbAdvanceFrame) {
        advanceFrame();
    }
    beginFrame();
    if (mbDrawParticleLists) {
        beginMeshDraw();
        tequilaRunMeshNodeParticles(&gTequilaParticleSystem);
        endMeshDraw();
        tequilaCopySinCosTable(lockedCache());
        tequilaSetUpFogAndClip(lockedCache());
        beginParticleDraw();
        if (mbSortParticles) {
            sortParticles();
        }
        gTequilaParticleSystem.drawParticles();
        endParticlePass();
    } else {
        beginMeshDraw();
        tequilaRunMeshNodeParticles(&gTequilaParticleSystem);
        endMeshDraw();
        tequilaCopySinCosTable(lockedCache());
        tequilaSetUpFogAndClip(lockedCache());
        beginParticleDraw();
        tequilaRunNonMeshNodeParticles(&gTequilaParticleSystem);
        endParticlePass();
    }
    tequilaClearSinCosCopyFlag(lockedCache());
}

void cParticleInterface::beginMeshDraw() {}

void cParticleInterface::endMeshDraw() {}

void cParticleInterface::beginParticleDraw() {}

extern "C" int tequilaLoadParticleFile(cEngineParticleInterface*, const char* name, int flag) {
    return tequilaChainLoadParticleFile(&gTequilaNodeChain, name, flag) != 0;
}

// the callers keep the definition in an int
extern "C" int tequilaFindDefinition(cEffectPlatform*, const char* name) {
    return (int)tequilaChainFindNode(&gTequilaNodeChain, name);
}

extern "C" int tequilaGetFirstDefinition(cEffectPlatform*) {
    return (int)tequilaChainGetFirstNode(&gTequilaNodeChain);
}

extern "C" int tequilaCountDefinitions(cEngineParticleInterface*) {
    return tequilaChainCountNodes(&gTequilaNodeChain);
}

extern "C" const char* tequilaGetDefinitionName(cEffectPlatform*, int index) {
    return ((cTequilaNode*)index)->mName;
}

// index is the definition (the callers keep it in an int)
extern "C" f32 tequilaGetDefinitionLength(cEffectPlatform*, int index) {
    cTequilaNode* node = (cTequilaNode*)index;
    if (node->getType() == 0xC) {
        node = ((cTequilaFrameOfReference*)node)->mpInitial;
    }
    if (node) {
        sTequilaParticle* particle = node->mpHead;
        if (particle) {
            cTequilaParticleList* list = particle->mpChildList;
            if (list) {
                sTequilaLink* entry = list->mEnd.mpNext;
                if (entry) {
                    sTequilaParticle* item = entry->mpParticle;
                    if (item) {
                        if (item->mpOwner->getType() == 1) {
                            f32 length = ((cTequilaSimpleSprite*)item->mpOwner)->mLength;
                            return length >= 0.0f ? length : 0.0f;
                        }
                    }
                }
            }
        }
    }
    return 0.0f;
}

int cParticleInterface::getParticlesPerBlock() {
    return 0x200;
}

int cParticleInterface::getBlockCount() {
    return 8;
}

// the smallest squared distance of the engine's points to the given point
f32 cParticleInterface::getNearestViewDistanceSq(const sVector4* point) {
    int count = (int)getViewCount();
    f32 best = 0.0f;
    for (int i = 0; i < count; i++) {
        const sVector4* p = (const sVector4*)getViewPosition(i);
        sVector4 offset;
        psSubVec3(&offset, p, point);
        f32 z = offset.z;
        f32 d = z * z + psLengthSqXySum(&offset);
        if (i == 0) {
            best = d;
        } else {
            best = (d - best) >= 0.0f ? best : d;
        }
    }
    return best;
}

const char* cParticleInterface::getParticleDirectory() {
    return "ParticleSets\\";
}

extern "C" void particleInterfaceSetModeFilter(int a, int b) {
    tequilaSetModeFilter(a, b);
}

extern "C" void tequilaSetFlaggedNodesOnly(int value) {
    gTequilaFlaggedNodesOnly = value;
}

void cParticleInterface::freeDynamic(void* block) {
    free(block);
}

int cParticleInterface::getVertexBufferSize() {
    return 0x64;
}

// The statics the unit's initialiser sets: a settings record, the camera axes, an identity matrix, and zero
// vectors.
struct sTequilaSettings {
    sTequilaSettings() : mFlag(0), mScale(1.0f), mCylinderLowDetailRatio(30.0f), mCylinderMediumDetailRatio(300.0f), mSphereLowDetailRatio(30.0f), mSphereMediumDetailRatio(300.0f) {}
  u8 mFlag;
  f32 mScale;
  f32 mCylinderLowDetailRatio;
  f32 mCylinderMediumDetailRatio;
  f32 mSphereLowDetailRatio;
  f32 mSphereMediumDetailRatio;
};

__declspec(weak) sVector4 gParticleInterfaceZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
sTequilaSettings gTequilaDetailSettings;
sVector4 gEffectDefaultStartPoint(0.0f, 0.0f, 0.0f, 0.0f);
// The rows are built on the stack and copied member by member
struct sTequilaIdentity {
    sTequilaIdentity() {
        sVector4 z(0.0f, 0.0f, 1.0f, 0.0f);
        sVector4 y(0.0f, 1.0f, 0.0f, 0.0f);
        sVector4 x(1.0f, 0.0f, 0.0f, 0.0f);
        m[0][0] = x.x;
        m[0][1] = x.y;
        m[0][2] = x.z;
        m[0][3] = x.w;
        m[1][0] = y.x;
        m[1][1] = y.y;
        m[1][2] = y.z;
        m[1][3] = y.w;
        m[2][0] = z.x;
        m[2][1] = z.y;
        m[2][2] = z.z;
        m[2][3] = z.w;
    }
  f32 m[3][4];
};
sTequilaIdentity gParticleIdentityAxes;
