// The physics scene
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 gPhysicsScene;                            // the physics scene (a pointer)

#include "game/physics/physVecHelpers.h"

// constructor of the scene: the ten vehicle worlds and the fifty plain worlds, the physics allocator and the engine
// wrapper (the second slot's engine); registers itself
sPhysicsScene::sPhysicsScene(const void* desc, u32 heapSize)
    : mStepCount(0), mFrameCount(0), mActiveWorld(-1), mVehicleCount(0), mPlainCount(0), mContactCount(0), mPairCount(0), mShapeCount(0), mJointCount(0),
      mbPaused(0), mbDebugDraw(0), mbStepping(0), mbContactsReady(0), mSubSteps(1), mpShapeHitCallback(0), mpCallbackObjectA(0), mpCallbackObjectB(0),
      mCosAngleA(0.0f), mCosAngleB(0.0f), mStepStamp(0.0f), mWaterLevel(0.0f), mEngineMode(2) {
    physAllocatorCreate(heapSize);
    physAllocatorPrepare();
    physicsEngineCreate((const sPhysicsSceneDesc*)((const char*)desc + 0x6C));
    mSlots[1].mpEngine = gAgeiaEngine;
    mSlots[1].mActive = 1;
    gPhysicsScene = (u32)this;
}

// destructor of the scene: the worlds let go of their bodies, the engine wrapper and the allocator are destroyed
sPhysicsScene::~sPhysicsScene() {
    for (u32 i = 0; i < 10; i++) {
        cPhysHandle* world = &mVehicles[i];
        world->release();
    }
    for (u32 i = 0; i < 50; i++) {
        cPhysHandle* world = &mWorlds[i];
        world->release();
    }
    mSlots[0].mpEngine = 0;
    mSlots[0].mActive = 0;
    mSlots[1].mpEngine = 0;
    mSlots[1].mActive = 0;
    physicsEngineDestroy();
    physAllocatorDestroy();
    gPhysicsScene = 0;
}

// makes the material of an actor description of kind 1 in the active engine (-1 otherwise)
extern "C" int physicsSceneAddMaterial(sPhysicsScene* s, sActorDesc* descIn) {
    sActorDescRec* desc = (sActorDescRec*)descIn;
    if (desc->mKind == 1) {
        if (s->mSlots[1].isActive()) {
            cAgeiaScene* factory = (cAgeiaScene*)s->mSlots[1].mpEngine->mpStepper;
            f32 k = 0.1f;
            f32 c;
            f32 b;
            f32 a = k * desc->mLongSlip;
            c = a * desc->mFriction;
            b = k * desc->mLatSlip;
            f32 d = b * desc->mFriction;
            f32 v[4];
            v[0] = c;
            v[2] = d;
            f32 e = k * c;
            f32 f = k * d;
            v[1] = e;
            v[3] = f;
            return physAddMaterial(factory, v, k);
        }
    }
    return -1;
}

// engine index of an actor kind: kind 2 uses the second engine when the scene is in mode 2
static inline int pickEngine(int mode, int kind) {
    if (mode != 2) {
        return mode;
    }
    if (kind == 2) {
        return 1;
    }
    return kind;
}

// makes the actor in the first free vehicle world of the engine its description selects (kind 2 uses the second
// engine when the scene is in mode 2); 0 when there is none.
extern "C" cPhysHandle* physicsSceneAddVehicle(sPhysicsScene* s, void* owner, int param, sActorDesc* desc) {
    sActorDescRec* rec = (sActorDescRec*)desc;
    cAnimatedModel* model = (cAnimatedModel*)owner;
    int kind = rec->mKind;
    int engine = pickEngine(s->mEngineMode, kind);
    if (!s->mSlots[engine].isActive()) {
        return 0;
    }
    void* body = s->mSlots[engine].mpEngine->mpHeightTilePool;
    void* world = s->mSlots[engine].mpEngine->mpStepper;
    cVehiclePhysHandle* vehicle = s->mVehicles;
    for (int i = 0; i < 10; i++, vehicle++) {
        if (!vehicle->mEnabled) {
            vehicle->release();
            if (vehicle->readContainersFromModel(model) == 1) {
                if (physVehicleSetUp(vehicle, body, (const sVehiclePhysDesc*)rec, (cEngineHit*)world, param, 0.0f, 0.0f, 0.0f) == 1) {
                    return vehicle;
                }
            } else {
                return 0;
            }
        }
    }
    return 0;
}

// the same in the first free plain world
extern "C" cPhysHandle* physicsSceneAddPlainHandle(sPhysicsScene* s, void* owner, int param, sActorDesc* desc) {
    sActorDescRec* rec = (sActorDescRec*)desc;
    cAnimatedModel* model = (cAnimatedModel*)owner;
    int kind = rec->mKind;
    int engine = pickEngine(s->mEngineMode, kind);
    if (!s->mSlots[engine].isActive()) {
        return 0;
    }
    void* body = s->mSlots[engine].mpEngine->mpHeightTilePool;
    void* world = s->mSlots[engine].mpEngine->mpStepper;
    cPlainPhysHandle* plain = s->mWorlds;
    for (int i = 0; i < 50; i++, plain++) {
        if (!plain->mEnabled) {
            plain->release();
            if (plain->readContainersFromModel(model) == 1) {
                if (physHandleSetUp(plain, body, (const sPhysDesc*)rec, (cEngineHit*)world, param, 0.0f, 0.0f, 0.0f) == 1) {
                    return plain;
                }
            } else {
                return 0;
            }
        }
    }
    return 0;
}

extern "C" void physicsSceneCreate(const void* a, int b, int c) {
    sPhysicsScene* scene = new sPhysicsScene(a, c);
    gPhysicsScene = (u32)scene;
    scene->mEngineMode = b;
}

extern "C" void physicsSceneDestroy() {
    if (gPhysicsScene) {
        delete (sPhysicsScene*)gPhysicsScene;
        gPhysicsScene = 0;
    }
}

// sets the shape hit callback and its two objects
extern "C" void physicsSceneSetCallback(sPhysicsScene* s, bool (*callback)(cPhysicsObject*, cPhysicsObject*), cPhysicsObject* a, cPhysicsObject* b) {
    s->mpShapeHitCallback = (void*)callback;
    s->mpCallbackObjectA = a;
    s->mpCallbackObjectB = b;
}

extern "C" void physicsSceneEndItemsOfOwner(sPhysicsScene* s, cSurfaceVehiclePhysics* owner) {
    for (int i = 0; i < 2; i++) {
        if (s->mSlots[i].isActive()) {
            physPoolEndItemsOfOwner(poolOf(s->mSlots[i].mpEngine), (u32)owner);
        }
    }
}

// v / divisor with the guard of inlined: xyz are zero when the divisor is not above 1e-6, w is kept
inline sVector4 divided(const sVector4& v, f32 divisor) {
    sVector4 result;
    if (divisor > 1.0e-6f) {
        f32 inverse = 1.0f / divisor;
        result.x = v.x * inverse;
        result.y = v.y * inverse;
        result.z = v.z * inverse;
    } else {
        result.z = 0.0f;
        result.y = 0.0f;
        result.x = 0.0f;
    }
    result.w = v.w;
    return result;
}

// a copy from a by-value vector, each pair through a pointer of its own
static inline void copyPairs(sVector4& dst, const sVector4& src) {
    psCopyVec4Pairs(dst, &src);
}

// The radius halved; the halves,
// the box's size and the capsule's extent are temporaries.
extern "C" void physicsSceneAcquireShapeItem(sPhysicsScene* s, int engine, const sBounds* bounds, const sMatrix* matrix, int kind, u32 flags, const sMatrix* nodeMatrix, cSurfaceVehiclePhysics* other, f32 a, f32 strength, f32 b, f32 c) {
    if (!s->mSlots[engine].isActive()) {
        return;
    }
    cAgeiaEngine* rec = s->mSlots[engine].mpEngine;
    sMatrix pose = *matrix;
    sVector4 translation;
    psCopyVec4(&translation, &matrix->mRow[3]);
    int keepTime = 0;
    if (flags & 0x20) {
        keepTime = 1;
    }
    cPhysPushItem* item = physPoolAcquireItem(poolOf(rec), (u32)nodeMatrix, a, keepTime);
    item->mOwner = (s32)other;
    if (!item) {
        return;
    }
    if (item->mpShape) {
        return;
    }
    strength = strength * physicsSceneGetEngineHeadY(rec->isSupported());
    item->setPushCallback((tPushFunc)s->mpShapeHitCallback, (s32)s->mpCallbackObjectA, (s32)s->mpCallbackObjectB);
    switch (kind) {
    case 1: {
        f32 two = 2.0f;
        sVector4 centre = psAdd3(bounds->mMin, divided(psSub3(bounds->mMax, bounds->mMin), two));
        psXformDirWAfterHigh(&centre, &centre, matrix);
        psAddVec3To(&translation, &centre);
        psCopyVec4(&pose.mRow[3], &translation);
        sVector4 arg;
        copyPairs(arg, psSub3(bounds->mMax, bounds->mMin));
        item->startBox(strength, (cEngineHit*)rec->mpStepper, &arg.x, (int)&pose, flags);
        break;
    }
    case 0:
        item->startSphere(b, strength, (cEngineHit*)rec->mpStepper, (int)matrix, flags);
        break;
    case 2: {
        f32 two;
        sVector4 size = psSub3(bounds->mMax, bounds->mMin);
        two = 2.0f;
        sVector4 centre = psAdd3(bounds->mMin, divided(psSub3(bounds->mMax, bounds->mMin), two));
        f32 radius;
        if (size.x > size.z && size.x > size.y) {
            radius = size.y + size.z;
            radius *= 0.5f;
        } else if (size.y > size.z) {
            radius = size.x + size.z;
            radius *= 0.5f;
        } else {
            radius = size.x + size.y;
            radius *= 0.5f;
        }
        f32 length = size.y - radius;
        psXformDirWAfterHigh(&centre, &centre, matrix);
        psAddVec3(&pose.mRow[3], &pose.mRow[3], &centre);
        radius *= 0.5f;
        if (length > 0.0f) {
            item->startCapsule(radius, length, strength, (cEngineHit*)rec->mpStepper, (int)&pose, flags);
        } else {
            item->startSphere(b, strength, (cEngineHit*)rec->mpStepper, (int)&pose, flags);
        }
        break;
    }
    }
}

// two counters: i serves the first and the last two walks, j the second and third
extern "C" void physicsSceneStep(sPhysicsScene* self, f32 time, f32 stamp, cWorld* a, u32 b) {
    self->mStepStamp = stamp;
    u32 i;
    u32 j;
    cVehiclePhysHandle* vehicle = self->mVehicles;
    for (i = 0; i < 10; i++, vehicle++) {
        if (vehicle->mEnabled) {
            physCacheHeightCellsAroundBody(vehicle, a, b);
        }
    }
    cPlainPhysHandle* plain = self->mWorlds;
    for (j = 0; j < 50; j++, plain++) {
        if (plain->mEnabled && plain->mbCacheHeightCells) {
            physCacheHeightCellsAroundBody(plain, a, b);
        }
    }
    vehicle = self->mVehicles;
    for (j = 0; j < 10; j++, vehicle++) {
        if (vehicle->mEnabled) {
            vehicle->mbTerrainContact = 0;
            vehicle->mbObjectContact = 0;
            physVehicleClearWheelContacts(vehicle);
        }
    }
    plain = self->mWorlds;
    for (int k = 0; k < 50; plain++, k++) {
        if (plain->mEnabled) {
            plain->mbTerrainContact = 0;
            plain->mbObjectContact = 0;
            plain->mbGroundContact = 0;
        }
    }
    for (int k = 0; k < 2; k++) {
        if (self->mSlots[k].mActive) {
            self->mSlots[k].mpEngine->step(time);
            physPoolStepItems(poolOf(self->mSlots[k].mpEngine), stamp, time);
        }
    }
    vehicle = self->mVehicles;
    for (i = 0; i < 10; i++, vehicle++) {
        if (vehicle->mEnabled) {
            bodyTrackerStep(&vehicle->mTracker, time);
        }
    }
    plain = self->mWorlds;
    for (i = 0; i < 50; i++, plain++) {
        if (plain->mEnabled) {
            bodyTrackerStep(&plain->mTracker, time);
        }
    }
}

// draws the debug view: for each active engine, with a copy of the colour
void sPhysicsScene::drawDebug() {
    u8 colour[4];
    colour[0] = kColourByteGreen[0];
    colour[1] = kColourByteGreen[1];
    colour[2] = kColourByteGreen[2];
    colour[3] = kColourByteGreen[3];
    for (int i = 0; i < 2; i++) {
        if (mSlots[i].mActive) {
            physPoolForwardColour(poolOf(mSlots[i].mpEngine), colour);
        }
    }
}

// hands the object to both engines; non-zero when one accepted it
extern "C" bool physicsSceneFindHeightForMatrix(sPhysicsScene* s, void* object, sMatrix* matrix, void* data) {
    bool accepted = false;
    for (int i = 0; i < 2; i++) {
        if (s->mSlots[i].isActive()) {
            accepted = (accepted | heightGridPoolFindForMatrix((sHeightTilePool*)s->mSlots[i].mpEngine->mpHeightTilePool, (u32)object, (const f32*)matrix, (const f32*)data)) != 0;
        }
    }
    return accepted;
}

// hands a 10-unit box around the position to both engines when it lies inside the world; 1 when it does
extern "C" bool physicsSceneEnsureHeightCells(sPhysicsScene* s, cWorld* world, void* object, f32 x, f32 y, f32 z) {   // object: the stamp (gGameFrame, the frame counter)
    f32 box[6];
    box[0] = x - 5.0f;
    box[1] = 5.0f + x;
    box[2] = y - 5.0f;
    box[3] = 5.0f + y;
    box[4] = z - 5.0f;
    box[5] = 5.0f + z;
    if (box[0] > -2048.0f && box[1] < 2048.0f && box[4] > -2048.0f && box[5] < 2048.0f) {
        for (int i = 0; i < 2; i++) {
            if (s->mSlots[i].isActive()) {
                heightGridPoolEnsureCells((sHeightTilePool*)s->mSlots[i].mpEngine->mpHeightTilePool, box, world, (u32)object);
            }
        }
        return true;
    }
    return false;
}

extern "C" void physicsSceneSetAngleCosines(sPhysicsScene* scene, f32 a, f32 b) {
    scene->mCosAngleA = cos(a);
    scene->mCosAngleB = cos(b);
}

// the engine's push scale
extern "C" f32 physicsSceneGetEngineHeadY(int engine) {
    return getScene()->mSlots[engine].mpEngine->mHead.y;
}

// class operator new of the scene: a heap block of 0x34D68 bytes
void* sPhysicsScene::operator new(u32 size) {
    return heapAlloc(size, 1, 10);
}

// class operator delete of the scene: gives the 0x34D68-byte block back
void sPhysicsScene::operator delete(void* block) {
    heapReleaseNoop(block, 0x34D68, 1, 10);
}

// empty
void sPhysicsScene::postStep() {
}

// empty
void sPhysicsScene::preStep() {
}

// empty
void sPhysicsScene::beginStep() {
}
