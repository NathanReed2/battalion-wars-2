// The physics engine wrapper cAgeiaEngine with the engine's allocator and message sink.
#include "game/cPhysicsEngineInterface.h"
#include "game/cAgeiaAllocator.h"
#include "game/cAgeiaEngine.h"
#include "game/cAgeiaOutputStream.h"
#include <stdio.h>
#include "game/boot_screens_calls.h"
#include "game/cAgeiaScene.h"
#include "game/sHeightTilePool.h"
#include "game/physics_scene_calls.h"
#include "game/physicsAllocator.h"

extern "C" {
extern "C" void physicsStepperDrawDebug(void* object);
}
struct sEngineDesc;
extern "C" NxPhysicsSDK* NxCreatePhysicsSDK(u32 version, cAgeiaAllocator* allocator, cAgeiaOutputStream* output, const sEngineDesc* desc);
cAgeiaEngine* gAgeiaEngine;
cAgeiaAllocator gAgeiaAllocator;
cAgeiaOutputStream gAgeiaOutputStream;
u32 sAgeiaEngineAllocSize;                                       // size of the last cAgeiaEngine

struct sEngineDesc {
    u32 hwPageSize;
    u32 hwPageMax;
    u32 hwConvexMax;
    u32 flags;
};

// Starts the physics engine (the version, the allocator object, the message sink and a four-word description) and sets
// its parameters.
cAgeiaEngine::cAgeiaEngine() {
    mTimeScale = 1.0f;
    sEngineDesc desc;
    desc.hwPageSize = 0x10000;
    desc.hwConvexMax = 0x800;
    desc.hwPageMax = 0x100;
    desc.flags = 0;
    mpEngine = NxCreatePhysicsSDK(0x02040100, &gAgeiaAllocator, &gAgeiaOutputStream, &desc);
    setParameters();
    setDefaults();
}

void cAgeiaEngine::setDefaults() {
    mHead.y = 1.0f;
    mSettings.mTriple[0].a = 0.1f;
    mSettings.mTriple[0].b = 1.0f;
    mSettings.mTriple[1].a = 0.1f;
    mSettings.mTriple[1].b = 0.1f;
    mSettings.mTriple[2].a = 0.1f;
    mSettings.mTriple[2].b = 10.0f;
    mSettings.mTriple[3].a = 0.1f;
    mSettings.mTriple[3].b = 0.5f;
    mSettings.mTriple[4].a = 0.1f;
    mSettings.mTriple[4].b = 0.75f;
    mSettings.mTriple[5].a = 0.1f;
    mSettings.mTriple[5].b = 0.5f;
    mSettings.mTriple[6].a = 0.1f;
    mSettings.mTriple[6].b = 0.25f;
    mSettings.mTriple[7].a = 0.1f;
    mSettings.mTriple[7].b = 1.0f;
}

cAgeiaEngine::~cAgeiaEngine() {
    mpEngine->release();
    mpEngine = 0;
}

void* cAgeiaEngine::operator new(u32 size) {
    sAgeiaEngineAllocSize = size;
    return physicsAlloc(size);
}

void cAgeiaEngine::operator delete(void* p) {
    physicsFree(p, 0);
}

void cAgeiaEngine::init() {
    mpStepper = (cPhysicsStepper*)createScene();
    void* a = sPhysShapeGroup::operator new(0x324);
    if (a) {
        a = physicsCreateObjectPool((sPhysObjectPool*)a);
    }
    mpObjectPool = a;
    sHeightTilePool* b = (sHeightTilePool*)cPhysicsHeightTile::operator new(0xA8);
    if (b) {
        b = physicsCreateItemPool(b, mpStepper);
    }
    mpHeightTilePool = b;
}

void* cAgeiaEngine::createScene() {
    return new cAgeiaScene((const f32*)&mHead);
}

void cAgeiaEngine::destroyScene() {
}

void cAgeiaEngine::drawDebug() {
    heightGridPoolDraw((sHeightTilePool*)mpHeightTilePool);
    physicsStepperDrawDebug(mpStepper);
}

// Makes the engine wrapper and gives it the description's gravity and settings.
extern "C" void physicsEngineCreate(const sPhysicsSceneDesc* desc) {
    cAgeiaEngine* engine = new cAgeiaEngine();
    gAgeiaEngine = engine;
    static_cast<sVector3&>(engine->mHead) = desc->mGravity;
    engine->mSettings = desc->mSettings;
}

extern "C" void physicsEngineDestroy() {
    if (gAgeiaEngine) {
        delete gAgeiaEngine;
    }
}

void cAgeiaEngine::step(f32 step) {
    f32 scaled = step * mTimeScale;
    mpStepper->stepSimulation(scaled);
    setParameters();
}

struct sPhysicsParameter {
    s32 mId;
    f32 mValue;
};

sPhysicsParameter gAgeiaParameterSettings[17] = {
    {1, 0.05f}, {9, 0.0f}, {12, 0.0f}, {37, 0.0f}, {10, 0.0f}, {43, 0.0f}, {42, 0.0f}, {36, 0.0f}, {34, 0.0f},
    {39, 0.0f}, {40, 0.0f}, {27, 0.0f}, {11, 0.0f}, {20, 0.0f}, {19, 0.0f}, {13, 0.0f}, {14, 0.0f},
};

void cAgeiaEngine::setParameters() {
    for (int i = 0; i < 17; i++) {
        mpEngine->setParameter(gAgeiaParameterSettings[i].mId, gAgeiaParameterSettings[i].mValue);
    }
}

int cAgeiaEngine::isSupported() {
    return 1;
}

inline cAgeiaAllocator::cAgeiaAllocator() {}

inline void cAgeiaAllocator::free(void* memory) {
    physicsFree(memory, 0);
}

inline void* cAgeiaAllocator::realloc(void* memory, u32 newSize) {
    return physicsRealloc(memory, 0, newSize);
}

inline void* cAgeiaAllocator::malloc(u32 size) {
    return physicsAlloc(size);
}

inline void* cAgeiaAllocator::malloc(u32 size, int type) {
    return malloc(size);
}

inline void* cAgeiaAllocator::mallocDEBUG(u32 size, const char* file, int line, int a, int b) {
    return physicsAllocDebug(size, file, line, a, b);
}

inline void* cAgeiaAllocator::mallocDEBUG(u32 size, const char* file, int line) {
    return physicsAllocDebug(size, file, line, 0, -1);
}

inline void cAgeiaOutputStream::print(const char* message) {
    printf("AGEIA PHYSX: %s\n", message);
}

inline int cAgeiaOutputStream::reportAssertViolation() {
    return 0;
}

inline void cAgeiaOutputStream::reportError(int code, const char* message, const char* file, int line) {
    if (code < 205) {
        print(message);
    }
}
