// The particle system of the effect engine: instances, their free list, the update step.
#include "game/tequila.h"
#include "game/tequilaCalls.h"
#include "game/cParticleInterface.h"
#include "game/cHandleBase.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cEffectHandle.h"
#include "game/sTequilaAxes.h"
#include "game/cTequilaSimpleSprite.h"
#include "game/cTequilaParticleSystem.h"

extern "C" {
void __destroy_new_array3(void* array, void (*destructor)(void*, int), void (*deleteArray)(void*), int);
typedef void* ctor_dtor_ptr;            // NMWException.h's type, which the game cannot include
typedef unsigned long size_t;
void* __construct_new_array(void*, ctor_dtor_ptr, ctor_dtor_ptr, size_t, size_t);
void __ct__16sTequilaParticleFv(sTequilaParticle*);
}

extern sVector4 sZeroVec4Frame;           // zero (defined below)
extern sTequilaAxes gTequilaIdentityAxes;       // the identity (tequilaMatrix)
extern int gTequilaFlaggedNodesOnly;

cParticleInterface* gParticleInterface;             // the particle interface
f32 gTequilaFogStart;                       // the effects' fog start and end (tequilaDrawState sets them, tequilaTables reads them)
f32 gTequilaFogEnd;
// never addressed; exported so the linker keeps it
__declspec(export) int gTequilaParticleSystemUnused;

int gTequilaDrawMode = -1;                  // the draw mode as a shift (the particle lists drawn together)
int gTequilaModeFilterCompare = 2;                   // how the definitions' modes are compared with gTequilaModeFilterMode (tequilaSetModeFilter): 0 equal, 2 at least, else more
int gTequilaAxesFrame = -1;                  // the frame the sprites' axes were made for (tequilaDraw)

int gTequilaBudgetUsePermille;                       // the share of the particle budget in use, in thousandths
sTequilaFrame* gTequilaListedEffects;           // the effects that own engine memory (through mpNextListed)
cHandleBase* gTequilaHandleList;
u32 gTequilaBlocksAlive;                       // blocks alive
int gTequilaParticlesAddedThisUpdate;
int gTequilaParticleRequestCount;                       // particles asked for
extern sTequilaNodeList* gTequilaNodeSetList;       // the sets, newest first (tequilaParticleSet)
extern cTequilaParticleSystem gTequilaParticleSystem;       // the particle system

extern "C" {

void tequilaParticleFreeResources(sTequilaParticle* self) {
    if (self->mpUserData) {
        if (!self->mpOwner || self->mpOwner->releaseUserData(self)) {
            gParticleInterface->freeDynamic(self->mpUserData);
        }
    }
    if (self->mpParent) {
        self->mpParent->mBirthTime = self->mpParent->mBirthTime - 1.0f;
    }
    if (self->mpChildList) {
        tequilaListClear(self->mpChildList);
        delete self->mpChildList;
        self->mpChildList = 0;
    }
    if (self->mpOwner) {
        if (self->mpPrev && self->mpNext) {
            self->mpPrev->mpNext = self->mpNext;
            self->mpNext->mpPrev = self->mpPrev;
        } else {
            tequilaNodeRemoveParticle(self->mpOwner, self);
        }
    }
}

void tequilaParticleMoveToNode(sTequilaParticle* self, cTequilaNode* definition) {
    if (self->mpOwner) {
        tequilaNodeRemoveParticle(self->mpOwner, self);
    }
    self->mpOwner = definition;
    if (definition) {
        tequilaNodeAppendParticle(definition, self);
    }
}

int tequilaParticleResolveDrawFlags(sTequilaParticle* self) {
    cTequilaNode* definition = self->mpOwner;
    if (definition) {
        u32 mask = definition->mDrawFlags;
        if (mask) {
            return mask;
        }
        if (!(definition->mFlags & 2)) {
            definition->mFlags |= 2;
        }
        return 1;
    }
    return 1;
}

bool tequilaParticleAllocBuffer(sTequilaParticle* self, u32 size) {
    if (self->mpUserData) {
        if (!self->mpOwner || self->mpOwner->releaseUserData(self)) {
            gParticleInterface->freeDynamic(self->mpUserData);
        }
    }
    self->mpUserData = gParticleInterface->allocDynamic(size);
    return self->mpUserData != 0;
}

// Reads a particle's frame again
static inline sTequilaFrame* frameOf(const sTequilaParticle* p) { return p->mpFrame; }

void tequilaParticleComputeWorldPosition(sTequilaParticle* self, sVector4* out) {
    const sTequilaFrame* parent = self->mpFrame;
    if (parent) {
        psDotRows3At16Store(out, parent, &self->mPosition);
        sumVec3(out, out, &frameOf(self)->mTranslation);
    } else {
        psCopyVec4(out, &self->mPosition);
    }
}

void tequilaParticleEnsureLinkList(sTequilaParticle* self, int) {   // the second argument is not read
    if (!self->mpChildList) {
        self->mpChildList = new cTequilaParticleList;
    }
}

void tequilaFramePushOnList(sTequilaFrame* self) {
    self->mpNextListed = gTequilaListedEffects;
    gTequilaListedEffects = self;
}

void tequilaResetFrameUsers() {
    for (sTequilaFrame* p = gTequilaListedEffects; p; p = p->mpNextListed) {
        p->mUsers = 0;
        p->mpChild = 0;
    }
}

// Moves a frame's stop request one step on (1 -> 2, 2 -> 3)
static inline void advanceStop(sTequilaFrame* frame) {
    if (frame->mStopRequest == 1) {
        frame->mStopRequest = 2;
    } else if (frame->mStopRequest == 2) {
        frame->mStopRequest = 3;
    }
}

// Gives a frame's segments and the frame back to the engine
static inline void deleteFrame(sTequilaFrame* frame) {
    if (frame) {
        if (frame->mpSegments) {
            gParticleInterface->freeDynamic(frame->mpSegments);
        }
        tequilaDynamicFree(frame);
    }
}

void tequilaFreeUnusedFrames() {
    sTequilaFrame* next;
    sTequilaFrame* frame = gTequilaListedEffects;
    while (frame) {
        advanceStop(frame);
        if (frame->mUsers) {
            break;
        }
        gTequilaListedEffects = frame->mpNextListed;
        deleteFrame(frame);
        frame = gTequilaListedEffects;
    }
    if (frame) {
        while (frame->mpNextListed) {
            advanceStop(frame->mpNextListed);
            next = frame->mpNextListed;
            if (!next->mUsers) {
                frame->mpNextListed = next->mpNextListed;
                deleteFrame(next);
            } else {
                frame = next;
            }
        }
    }
}

// tequila's sub / scale / add
void tequilaFrameInterpolateRenderPosition(sTequilaFrame* self) {
    f32* previous = self->mMotion.mPrevious;
    f32* render = self->mMotion.mRender;
    if (previous[2] != 10000.0f) {
        f32 alpha = gParticleInterface->getInterpolationAlpha();
        if (alpha == 1.0f) {
            psCopyVec4((sVector4*)render, &self->mTranslation);
        } else {
            sVector4 step;
            psSubVec3(&step, &self->mTranslation, previous);
            psScaleVec3ZFirst(&step, &step, alpha);
            psAddVec3(render, previous, &step);
        }
    } else {
        psCopyVec4((sVector4*)render, (sVector4*)previous);
    }
}

void effectHandlePushOnList(cHandleBase* link) {
    link->mpNext = gTequilaHandleList;
    gTequilaHandleList = link;
}

void effectHandleInterpolateRenderPosition(cHandleBase* link) {
    if (link->mpEffect) {
        tequilaFrameInterpolateRenderPosition(link->mpEffect);
    }
}

void effectHandleRemoveFromList(cHandleBase* link) {
    cHandleBase* p = gTequilaHandleList;
    if (p == link) {
        gTequilaHandleList = link->mpNext;
        return;
    }
    if (!p) {
        return;
    }
    for (; p; p = p->mpNext) {
        if (p->mpNext == link) {
            p->mpNext = link->mpNext;
            return;
        }
    }
}

void effectHandleClearUnusedFrames() {
    for (cHandleBase* p = gTequilaHandleList; p; p = p->mpNext) {
        if (p->mpEffect && !p->mpEffect->mUsers) {
            p->mpEffect = 0;
        }
    }
}

void effectHandleInterpolateAll() {
    for (cHandleBase* p = gTequilaHandleList; p; p = p->mpNext) {
        if (p->mpEffect) {
            tequilaFrameInterpolateRenderPosition(p->mpEffect);
        }
    }
}

}

void cHandleBase::stop(int immediate) {
    sTequilaFrame* effect = (sTequilaFrame*)mpEffect;
    if (effect) {
        switch (immediate) {
        case 1:
            effect->mStopRequest = 1;
            break;
        default:
            effect->mStopRequest = 2;
            break;
        }
        sTequilaParticle* owner = ((sTequilaFrame*)mpEffect)->mpChild;
        if (owner && owner->mpOwner && owner->mpOwner->getType() == 8) {
            mpEffect = 0;
        }
    }
}

extern "C" {

// the count of particles comes from the engine's slot 49
sTequilaBlock* __ct__13sTequilaBlockFv(sTequilaBlock* self) {
    self->mpInstances = 0;
    self->mpNext = 0;
    int count = gParticleInterface->getParticlesPerBlock();
    void* memory = tequilaAllocArray(count * sizeof(sTequilaParticle) + 0x10);
    self->mpInstances = (sTequilaParticle*)__construct_new_array(memory, (void*)__ct__16sTequilaParticleFv, (void*)__dt__16sTequilaParticleFv, sizeof(sTequilaParticle), count);
    for (int i = 0; i < count; i++) {
        self->mpInstances[i].mpNextActive = gTequilaParticleSystem.mpFree;
        gTequilaParticleSystem.mpFree = &self->mpInstances[i];
    }
    self->mpNext = gTequilaParticleSystem.mpBlocks;
    gTequilaParticleSystem.mpBlocks = self;
    gTequilaBlocksAlive++;
    return self;
}

void __ct__16sTequilaParticleFv(sTequilaParticle* self) {
    self->mpChildList = 0;
}

sTequilaParticle* __dt__16sTequilaParticleFv(sTequilaParticle* self, int flag) {
    if (self) {
        if (self->mpChildList) {
            delete self->mpChildList;
            self->mpChildList = 0;
        }
        if (flag > 0) {
            tequilaFree(self);
        }
    }
    return self;
}

sTequilaBlock* tequilaBlockFree(sTequilaBlock* block, int flag) {
    if (block) {
        if (block->mpInstances) {
            __destroy_new_array3(block->mpInstances, (void (*)(void*, int))__dt__16sTequilaParticleFv, tequilaFreeArray, 0);
        }
        if (block->mpNext) {
            tequilaBlockFree(block->mpNext, 1);
        }
        gTequilaBlocksAlive--;
        if (flag > 0) {
            tequilaFree(block);
        }
    }
    return block;
}

}

cTequilaParticleSystem::cTequilaParticleSystem()
    : mpFree(0), mpBlocks(0), mBlockCount(0), mAllocatedCount(0), mStep(0.0f), mFlag(1), mTime(0.0f), mLive(0),
      mViewRight(0.0f, 0.0f, 0.0f, 0.0f), mViewUp(0.0f, 0.0f, 0.0f, 0.0f),
      mCapacity(0x80) {}

extern "C" {

int tequilaUpdateSystem(cTequilaParticleSystem* self, f32 step, int flag) {
    step = (1.0f - step) >= 0.0f ? step : 1.0f;
    gTequilaParticlesAddedThisUpdate = 0;
    step = step >= 0.0f ? step : 0.0f;
    self->mFlag = flag;
    self->mStep = step;
    self->mTime = self->mTime + step;
    tequilaResetFrameUsers();
    tequilaStepParticles(self, self->mpActive);
    tequilaUpdateSetNodes(self);
    int running = tequilaRecycleFinishedParticles(self);
    effectHandleClearUnusedFrames();
    tequilaFreeUnusedFrames();
    return running;
}

void tequilaSystemInterpolateHandles(cTequilaParticleSystem*) {
    effectHandleInterpolateAll();
}

void tequilaUpdateSetNodes(cTequilaParticleSystem*) {
    for (sTequilaNodeList* set = gTequilaNodeSetList; set; set = set->mpNext) {
        set->mpIter = set->mpFirst;
        for (cTequilaNode* node = set->mpFirst; node; node = node->mpSetNext) {
            node->mpIterNext = node->mpSetNext;
            node->mpUpdateTail = node->mpTail;
        }
    }
    for (sTequilaNodeList* set = gTequilaNodeSetList; set; set = set->mpNext) {
        for (cTequilaNode* node = set->mpIter; node; node = node->mpIterNext) {
            node->updateParticles();
        }
    }
}

u32 tequilaAdvanceParticle(cTequilaParticleSystem*, sTequilaParticle* instance) {
    if (instance->mTimeLeft > -1.0f) {
        instance->mTimeLeft = instance->mTimeLeft - gTequilaParticleSystem.mStep;
    }
    f32 step = gTequilaParticleSystem.mStep;
    psMaddsXy(&instance->mPosition, &instance->mVelocityX, step);
    instance->mPosition.z = instance->mVelocityZ * step + instance->mPosition.z;
    if (instance->mpFrame) {
        instance->mpFrame->mUsers = 1;
        instance->mpFrame->mpChild = instance;
    }
    u32 result = 0;
    if (gTequilaParticleSystem.mFlag && instance->mTimeLeft > -2.0f && instance->mTimeLeft <= 0.0f) {
        result = 1;
    }
    return result;
}

// A new frame: at rest at the origin, the identity rotation
static inline sTequilaFrame* newFrame() {
    sTequilaFrame* frame = (sTequilaFrame*)tequilaDynamicAlloc(sizeof(sTequilaFrame));
    if (frame) {
        psCopyVec4HiFirst(&frame->mTranslation, &sZeroVec4Frame);
        psCopyVec4HiFirst(frame->mMotion.mPrevious, &sZeroVec4Frame);
        frame->mMotion.mPrevious[2] = 10000.0f;
        psCopyVec4(frame->mMotion.mRender, frame->mMotion.mPrevious);
        psCopyVec4HiFirst(frame->mPosition, &sZeroVec4Frame);
        {
            // the identity's rows read by both copies
            const f32 (*s)[4] = gTequilaIdentityAxes.m;
            const f32* s0 = s[0];
            const f32* s1 = s[1];
            const f32* s2 = s[2];
            const f32* s1zw = s1 + 2;
            sVector4* d = frame->mRow;
            psCopyVec4HiSplit(d++, s0);
            psCopyPairs(&d->z, &d->x, s1zw, s1);
            d++;
            psCutPad(frame);
            psCopyVec4HiSplit(d++, s2);
            f32 (*e)[4] = frame->mMotion.mRows;
            psCopyVec4HiSplit(e++, s0);
            psCopyVec4HiSplit(e++, s1);
            psCopyVec4HiSplit(e++, s2);
        }
        frame->mpRotationSet = 0;
        frame->mUsers = 0;
        frame->mpChild = 0;
        frame->mTimeStamp = -1.0f;
        frame->mStopRequest = 0;
        frame->mFlags = 0;
        frame->mpNextListed = 0;
        frame->mpSegments = 0;
        frame->mCount = 0;
        for (int channel = 0; channel < 4; channel++) {
            frame->mIntensity[channel] = 1.0f;
        }
    }
    return frame;
}

// a particle's own frame
static inline sTequilaFrame* particleFrame() {
    return newFrame();
}

// the frame's start time: 0 for a particle started at time zero, else -1
static inline void setStartTime(sTequilaFrame* frame, int zeroTime) {
    frame->mTimeStamp = zeroTime ? 0.0f : -1.0f;
}

// with a handle the particle gets a frame the handle follows, without one slot 17 of the definition sets it up; 0 when none could be made (the handle is let go)
sTequilaParticle* tequilaStartParticle(cTequilaParticleSystem* self, cTequilaNode* definition, cEffectHandle* handle, const sVector4* position, int zeroTime, int force, sTequilaParticle* parent) {
    if (gParticleInterface->isSpawnBlocked()) {
        return 0;
    }
    sTequilaParticle* p = tequilaAcquireParticle(self, definition, force, parent);
    if (p) {
        psCopyVec4(&p->mPosition, position);
        if (handle) {
            p->mpFrame = particleFrame();
            if (!p->mpFrame) {
                tequilaRecycleParticle(self, p);
                return 0;
            }
            effectHandleSetFrame(handle, p->mpFrame);
            tequilaFramePushOnList(p->mpFrame);
            p->mpFrame->mUsers = 1;
            p->mpFrame->mpChild = p;
            setStartTime(p->mpFrame, zeroTime);
            if (force) {
                p->mpFrame->mFlags |= 1;
            }
        } else {
            p->mpOwner->cullParticle(p);
        }
    } else if (handle) {
        effectHandleClearFrame(handle);
    }
    return p;
}

static inline void setRow(sVector4* row, f32 x, f32 y, f32 z, f32 w) {
    row->x = x;
    row->y = y;
    row->z = z;
    row->w = w;
}

// v = 0 in all four lanes
static inline void zeroVec4(sVector4* v) {
    psSplatVec4(v, 0.0f);
}

// the four lanes zeroed
static inline void zeroLanes(f32* v) {
    psSplatVec4(v, 0.0f);
}

// A particle as it is born
static inline void resetParticle(sTequilaParticle* p) {
    zeroVec4(&p->mPosition);
    zeroLanes(&p->mVelocityX);
    setRow(&p->mRow[0], 1.0f, 0.0f, 0.0f, 0.0f);
    setRow(&p->mRow[1], 0.0f, 1.0f, 0.0f, 0.0f);
    setRow(&p->mRow[2], 0.0f, 0.0f, 1.0f, 0.0f);
    p->mpFrame = 0;
    p->mStep = 0;
    p->mCount = 0;
    p->mTimeLeft = 100.0f;
    p->mRadius = 1.0f;
    p->mAnimFrame = 0.0f;
    p->mHeadIndex = 0;
    p->mRandom = 0.0f;
    p->mParentPhase = 0.0f;
    p->mpOwner = 0;
    p->mpParent = 0;
    p->mpUserData = 0;
    p->mpLinked = 0;
    p->mbFinished = 0;
    p->mpNext = 0;
    p->mpPrev = 0;
    p->mSortChildren = 0;
    p->mpChildList = 0;
    p->mpListHolder = 0;
}

// The effect code's random number in (-range, range) (tequilaRandomInRange, inline here)
static inline f32 randomSigned(f32 range) {
    gTequilaRandomSeed = gTequilaRandomSeed * 1664525 + 1013904223;
    f32 unit = 3.7252903e-9f * (f32)(gTequilaRandomSeed >> 4);
    return 2.0f * (range * unit) - range;
}

// 0 when none is left, or when the budget is crowded and force is 0; parent: the particle whose list gets this one
sTequilaParticle* tequilaAcquireParticle(cTequilaParticleSystem* self, cTequilaNode* definition, int force, sTequilaParticle* parent) {
    if (!definition) {
        return 0;
    }
    if (!self->mpFree) {
        if (gTequilaBlocksAlive < gParticleInterface->getBlockCount()) {
            void* block = sTequilaAllocated::operator new(sizeof(sTequilaBlock));
            if (block) {
                __ct__13sTequilaBlockFv((sTequilaBlock*)block);
            }
        } else if (force) {
            if (!tequilaEvictSpriteParticle(self)) {
                return 0;
            }
            if (!self->mpFree) {
                return 0;
            }
        } else {
            return 0;
        }
    }
    int blocks = gParticleInterface->getBlockCount();
    int perBlock = gParticleInterface->getParticlesPerBlock();
    gTequilaBudgetUsePermille = (self->mLive + gTequilaParticlesAddedThisUpdate) * 1000 / (blocks * perBlock);
    gTequilaParticleRequestCount++;
    if (!force) {
        bool skip = false;
        switch (definition->getType()) {
        case 1:
        case 11:
            if (gTequilaBudgetUsePermille > 700) {
                skip = true;
            } else if (gTequilaBudgetUsePermille > 400) {
                if (gTequilaParticleRequestCount % 300 < gTequilaBudgetUsePermille - 400) {
                    skip = true;
                }
            }
            break;
        case 8:
        case 13:
            if (gTequilaBudgetUsePermille > 800) {
                skip = true;
            } else if (gTequilaBudgetUsePermille > 600) {
                if (gTequilaParticleRequestCount % 200 < gTequilaBudgetUsePermille - 600) {
                    skip = true;
                }
            }
            break;
        case 2:
            if (gTequilaBudgetUsePermille > 900) {
                skip = true;
            } else if (gTequilaBudgetUsePermille > 800) {
                if (gTequilaParticleRequestCount % 100 < gTequilaBudgetUsePermille - 800) {
                    skip = true;
                }
            }
            break;
        case 14:
            break;
        }
        if (skip) {
            return 0;
        }
    }
    sTequilaParticle* p = self->mpFree;
    self->mpFree = p->mpNextActive;
    resetParticle(p);
    if (p) {
        p->mpNextActive = self->mpActive;
        self->mpActive = p;
        if (p->mpNextActive) {
            p->mpNextActive->mpPrevActive = p;
        }
        p->mpPrevActive = 0;
        tequilaParticleMoveToNode(p, definition);
        p->mRandom = 0.5f + randomSigned(0.5f);
        definition->startParticle(p);
    }
    p->mSortChildren = definition->mSorted & 1;
    if (parent) {
        if (definition->mSorted & 2) {
            while (parent->mpListHolder) {
                parent = parent->mpListHolder;
            }
        }
        tequilaParticleEnsureLinkList(parent, 0x200);
        if (!parent->mpChildList) {
            tequilaRecycleParticle(self, p);
            return 0;
        }
        if (tequilaListAddParticle(parent->mpChildList, p)) {
            p->mpListHolder = parent;
        }
    } else {
        u32 mask = definition->mDrawFlags;
        if (!mask) {
            mask = definition->getDrawFlags();
            if (!mask) {
                if (!(definition->mFlags & 1)) {
                    definition->mFlags |= 1;
                }
                mask = 1;
            }
        }
        for (u32 i = 0; i < 5; i++) {
            if (mask & (1 << i)) {
                tequilaListAddParticle(&self->mLists[i], p);
            }
        }
    }
    gTequilaParticlesAddedThisUpdate++;
    return p;
}

void tequilaStepParticle(cTequilaParticleSystem* self, sTequilaParticle* instance) {
    instance->mbFinished = instance->mbFinished | tequilaAdvanceParticle(self, instance);
    instance->mpOwner->updateParticle(instance);
    if (instance->mbFinished) {
        tequilaRecycleParticle(self, instance);
    }
}

// 0 when it still has particles in its own list (it stays), else 1
int tequilaRecycleParticle(cTequilaParticleSystem* self, sTequilaParticle* p) {
    if (p->mpChildList && p->mpChildList->mCount) {
        return 0;
    }
    if (!p->mpPrevActive) {
        self->mpActive = p->mpNextActive;
    } else {
        p->mpPrevActive->mpNextActive = p->mpNextActive;
    }
    if (p->mpNextActive) {
        p->mpNextActive->mpPrevActive = p->mpPrevActive;
    }
    if (!p->mpListHolder) {
        u32 mask = tequilaParticleResolveDrawFlags(p);
        for (u32 i = 0; i < 5; i++) {
            if ((1 << i) & mask) {
                tequilaListRemoveParticle(&self->mLists[i], p);
            }
        }
    }
    if (p->mpListHolder) {
        tequilaListRemoveParticle(p->mpListHolder->mpChildList, p);
        p->mpListHolder = 0;
    }
    tequilaParticleFreeResources(p);
    p->mpNextActive = self->mpFree;
    self->mpFree = p;
    return 1;
}

int tequilaEvictSpriteParticle(cTequilaParticleSystem* self) {
    for (sTequilaParticle* instance = self->mpActive; instance; instance = instance->mpNextActive) {
        sTequilaParticle* current = instance;
        if (instance->mpOwner) {
            switch (instance->mpOwner->getType()) {
            case 1:
                if (!instance->mpFrame) {
                    tequilaRecycleParticle(self, instance);
                    return 1;
                }
                break;
            case 0:
                current = instance;
                break;
            case 2:
                current = instance;
                break;
            case 3:
                current = instance;
                break;
            case 4:
                current = instance;
                break;
            case 5:
                current = instance;
                break;
            case 6:
                current = instance;
                break;
            case 7:
                current = instance;
                break;
            case 8:
                current = instance;
                break;
            case 9:
                current = instance;
                break;
            case 10:
                current = instance;
                break;
            case 11:
                current = instance;
                break;
            case 12:
                current = instance;
                break;
            case 13:
                current = instance;
                break;
            }
        }
        instance = current;
    }
    return 0;
}

int tequilaClampPointToTerrain(cTequilaParticleSystem*, f32 margin, const sVector4* point, sVector4* out) {
    sVector4 query(point->x, point->y, point->z, 0.0f);
    f32 ground = gParticleInterface->getTerrainHeight(&query);
    if (point->z + margin > ground) {
        psCopyVec4(out, point);
        out->z = ground - margin;
        return 1;
    }
    return 0;
}

// True when a definition's mode passes the compare (gTequilaModeFilterCompare) against the current one (gTequilaModeFilterMode)
static inline bool modeMatches(int own, int wanted, int compare) {
    bool result;
    if (compare == 0) {
        result = own == wanted;
    } else if (compare == 2) {
        result = own >= wanted;
    } else {
        result = own > wanted;
    }
    return result;
}

void tequilaRunMeshNodeParticles(cTequilaParticleSystem*) {   // the system is passed and not read
    sTequilaNodeList* set = gTequilaDefaultNodeSet;
    if (set) {
        int compareModes = gParticleInterface->mbDrawParticleLists;
        u32 mask = 1 << gTequilaDrawMode;
        int flaggedOnly = gTequilaFlaggedNodesOnly;
        int wanted = gTequilaModeFilterMode;
        int compare = gTequilaModeFilterCompare;
        for (cTequilaNode* node = set->mpFirst; node; node = node->mpSetNext) {
            if (node->getType() == 11) {
                int selected = flaggedOnly ? (node->mMarkFlags & 8) : 1;
                if (selected) {
                    if ((compareModes && !modeMatches(node->mMode, wanted, compare)) || !(mask & node->mDrawFlags)) {
                        selected = 0;
                    }
                    if (selected) {
                        node->drawParticles(0);
                    }
                }
            }
        }
    }
}

// A particle one step on: the frame it follows is marked used, a kind 1 definition with a spread ages it by the random share it was
// born with, the position moves by the velocity
static inline void stepParticle(sTequilaParticle* p, f32 step, f32 stepXy) {
    sTequilaFrame* frame = p->mpFrame;
    if (frame) {
        if (frame->mStopRequest == 2) {
            p->mpOwner->stopParticle(p);
        }
        frame->mUsers = 1;
        frame->mpChild = p;
    }
    if (p->mTimeLeft > -1.0f) {
        cTequilaSimpleSprite* sprite = static_cast<cTequilaSimpleSprite*>(p->mpOwner);
        if (p->mpOwner->getType() == 1 && sprite->mfLifePct > 0.01f && sprite->mfLifePct < (f32)sprite->mLife) {
            p->mTimeLeft = p->mTimeLeft - step * ((f32)sprite->mLife / ((1.0f - 2.0f * p->mRandom) * sprite->mfLifePct + (f32)sprite->mLife));
            if (p->mTimeLeft < -1.0f) {
                p->mTimeLeft = -1.0f;
            }
        } else {
            p->mTimeLeft = p->mTimeLeft - step;
        }
    }
    f32 pos = psLoadPair(&p->mPosition);
    psStorePair(&p->mPosition, psMadds0Pair(psLoadPair(&p->mVelocityX), stepXy, pos));
    p->mPosition.z = p->mVelocityZ * step + p->mPosition.z;
}

void tequilaStepParticles(cTequilaParticleSystem*, sTequilaParticle* p) {
    if (gTequilaParticleSystem.mFlag) {
        f32 step = gTequilaParticleSystem.mStep;
        f32 stepXy = psMerge00Pairs(step, step);
        for (; p; p = p->mpNextActive) {
            stepParticle(p, step, stepXy);
            p->mbFinished |= (p->mTimeLeft > -2.0f && p->mTimeLeft <= 0.0f);
        }
    } else {
        f32 step = gTequilaParticleSystem.mStep;
        f32 stepXy = psMerge00Pairs(step, step);
        for (; p; p = p->mpNextActive) {
            stepParticle(p, step, stepXy);
        }
    }
}

int tequilaRecycleFinishedParticles(cTequilaParticleSystem* self) {
    self->mLive = 0;
    int alive = 0;
    sTequilaParticle* instance = self->mpActive;
    while (instance) {
        u32 flags = instance->mbFinished;
        sTequilaParticle* next = instance->mpNextActive;
        if (flags) {
            tequilaRecycleParticle(self, instance);
            instance = next;
        } else {
            instance = next;
            alive = 1;
            self->mLive = self->mLive + 1;
        }
    }
    return alive;
}

void tequilaRunNonMeshNodeParticles(cTequilaParticleSystem* self) {
    tequilaComputeViewAxes(self);
    for (sTequilaNodeList* set = gTequilaNodeSetList; set; set = set->mpNext) {
        int dirty = 0;
        for (cTequilaNode* node = set->mpFirst; node; node = node->mpSetNext) {
            if (node->getType() != 0xB) {
                node->drawParticles(1);
                dirty = 1;
            }
        }
        if (dirty) {
            tequilaFlushSet(set);
        }
    }
    tequilaFlushAllSets();
}

// x*x + y*y + z*z
static inline f32 lengthSqOf(const sVector4& v) {
    return psLengthSq3(&v);
}

// Scales the vector to length 1; a vector of no length stays as it is.
static inline void normalise(sVector4& v) {
    f32 lengthSq, length, three, half;
    lengthSq = lengthSqOf(v);
    half = 0.5f;
    three = 3.0f;
    if (lengthSq <= 1.24726e-37f) {
        length = 0.0f;
    } else {
        f32 estimate = rsqrtEstimate(lengthSq);
        f32 square = estimate * estimate;
        square = three - square * lengthSq;
        estimate = square * (estimate * half);
        f32 inverse = estimate >= 0.0f ? estimate : lengthSq;
        length = lengthSq * inverse;
    }
    if (length != 0.0f) {
        f32 scale = 1.0f / length;
        psScaleVec3InPlaceKeep(&v, scale);
    }
}

// out = a x b, the components into locals first, then stored
static inline void crossInto(sVector4& out, const sVector4& a, const sVector4& b) {
    f32 x = a.y * b.z - a.z * b.y;
    f32 y = a.z * b.x - a.x * b.z;
    f32 z = a.x * b.y - a.y * b.x;
    out.x = x;
    out.y = y;
    out.z = z;
}

// Forward, then up, each turned by the axes' rows;
// the rows stay loaded, so up's turn reuses them
// the sideways vector (forward x up) at 0x28 and up at 0x38
void tequilaComputeViewAxes(cTequilaParticleSystem* self) {
    const sTequilaAxes* axes = gParticleInterface->getCameraAxesByColumn();
    sVector4 worldForward;
    sVector4 worldUp;
    sVector4 forward(0.0f, 0.0f, 1.0f, 0.0f);
    psDotRows3XyAsmKeep(&worldForward, axes->m, &forward);
    sVector4 up(0.0f, 1.0f, 0.0f, 0.0f);
    psDotRows3XyAsmKeep(&worldUp, axes->m, &up);
    crossInto(self->mViewRight, worldForward, worldUp);
    normalise(self->mViewRight);
    psCopyVec4(&self->mViewUp, &worldUp);
    normalise(self->mViewUp);
}

// the engine's slot 28 for a point
f32 tequilaGetPointDistanceSquared(void*, const sVector4* point) {
    return gParticleInterface->getNearestViewDistanceSq(point);
}

void tequilaSortParticleLists(cTequilaParticleSystem* self) {
    for (cTequilaParticleList* list = self->mLists; list != self->mLists + 5; list++) {
        tequilaSortParticleList(list);
    }
}

void tequilaClearSystem(cTequilaParticleSystem* self) {
    while (self->mpActive) {
        sTequilaParticle* next = self->mpActive->mpNextActive;
        u32 mask = tequilaParticleResolveDrawFlags(self->mpActive);
        tequilaParticleFreeResources(self->mpActive);
        for (u32 i = 0; i < 5; i++) {
            if ((1 << i) & mask) {
                tequilaListRemoveParticle(&self->mLists[i], self->mpActive);
            }
        }
        self->mpActive->mpNextActive = self->mpFree;
        self->mpFree = self->mpActive;
        self->mpActive = next;
    }
    sTequilaFrame* effect = gTequilaListedEffects;
    while (effect) {
        gTequilaListedEffects = effect->mpNextListed;
        if (effect) {
            if (effect->mpSegments) {
                gParticleInterface->freeDynamic(effect->mpSegments);
            }
            tequilaDynamicFree(effect);
        }
        effect = gTequilaListedEffects;
    }
    gTequilaListedEffects = 0;
    gTequilaHandleList = 0;
}

}

void cTequilaParticleSystem::drawParticles() {
    cTequilaNode* node;
    cTequilaParticleList* list = &mLists[gTequilaDrawMode];
    sTequilaLink* link = list->mEnd.mpNext;
    sTequilaParticle* p;
    tequilaBeginDrawCall(gTequilaDefaultNodeSet, 0, 4);
    int flaggedOnly = gTequilaFlaggedNodesOnly;
    int wanted = gTequilaModeFilterMode;
    int compare = gTequilaModeFilterCompare;
    if (link) {
        while (link != &list->mEnd) {
            p = link->mpParticle;
            node = p->mpOwner;
            if (node) {
                if (node->getType() != 11) {
                    int selected = flaggedOnly ? (node->mMarkFlags & 8) : 1;
                    if (selected) {
                        if (modeMatches(node->mMode, wanted, compare) || (tequilaNodeIsEmitterTimelineOrFrame(node) && tequilaNodeIsDrawnInCurrentMode(node))) {
                            node->drawParticle(p);
                        }
                    }
                }
            }
            link = link->mpNext;
        }
    }
    tequilaEndDrawCall();
}

__declspec(weak) sVector4 sZeroVec4Frame(0.0f, 0.0f, 0.0f, 0.0f);
cTequilaParticleSystem gTequilaParticleSystem;

inline cTequilaParticleSystem::~cTequilaParticleSystem() {
    tequilaClearSystem(this);
    tequilaBlockFree(mpBlocks, 1);
}
