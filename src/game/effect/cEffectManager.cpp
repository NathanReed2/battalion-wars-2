// The effect manager: it makes the effect engine (cEffectPlatform, which answers the engine's questions about the game's views
// and files), loads the effect definitions by name, starts effects on handles and drives the camera effect's fade.
#include "game/sScriptManagerHolder.h"
#include "game/cAnimationTriggeredEffectManager.h"
#include "game/cEffectManager.h"
#include "game/cEffectDefList.h"
#include "game/cEffectPlatform.h"
#include "game/cPoolSort.h"
#include "game/cMemTag.h"
#include "game/cAttachPoint.h"
#include "game/cRenderParams.h"
#include "game/cSceneRenderer.h"
#include "game/cViewer.h"
#include "game/drawState.h"
#include "game/net/cGame.h"
#include "game/net/game_globals.h"
#include "game/cLevelSettings.h"
#include "game/cWorld.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/sHeapArena.h"
#include "game/cWorldObject.h"
#include "game/cHandleBase.h"
#include "game/cParticleInterface.h"

extern "C" {
char* strcpy(char* dst, const char* src);
int stricmp(const char* a, const char* b);
void tequilaSetDefinitionMode(cEffectPlatform* engine, int index);
}

extern sVector4 gEffectDefaultStartPoint;                       // the point effects start at when the caller gives none
extern s32 gCurrentViewIndex;                            // current view, 0-based
extern u32 gGameFrame;

void** gEffectCameraSlot;                                // &mpCamera of the engine (cGUITequilaWidget sets the camera through it)
cEffectManager* gEffectManager;

// the word kept in step with gGameFrame (the second word is not read here)
struct sSyncWord {
    u32 mValue;
    u32 pad_04;
};
sSyncWord sLastErrorReportFrame = { 0xFFFFFFFF, 0 };

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the static initialiser at the end of the unit

// The definition list: its constructor and destructor store the same empty state (the manager's inline expansions)
inline void cEffectDefList::reset(cMemTag* tag) {
    mRing.mUsed.mpOwner = 0;
    mRing.mUsed.mSize = 0;
    mRing.mFree.mpOwner = 0;
    mRing.mFree.mSize = 0;
    mTotal = 0;
    mCount = 0;
    mpTag = tag;
    mHeapId = 0;
    mRing.mFree.mpNext = &mRing.mFree;
    mRing.mFree.mpPrev = &mRing.mFree;
    mRing.mUsed.mpNext = &mRing.mUsed;
    mRing.mUsed.mpPrev = &mRing.mUsed;
    mRing.mpBegin = &mRing.mFree;
    mRing.mpEnd = &mRing.mFree;
}

inline cEffectDefList::cEffectDefList() {
    reset(&gResourceTag);
}

inline cEffectDefList::cEffectDefList(cMemTag* tag) {
    reset(tag);
}

// A new definition comes from the list the placement names; delete gives it back to the list that owns it.
inline void* cEffectDef::operator new(unsigned long, cGrowPoolListBase& list) {
    return list.alloc(sizeof(cEffectDef));
}

inline void cEffectDef::operator delete(void* element) {
    cGrowPoolListBase::giveBack(element);
}

// the destructor of cAnimationTriggeredEffectManager
cAnimationTriggeredEffectManager::~cAnimationTriggeredEffectManager() {
}

cEffectDef::cEffectDef() {
    mIndex = 0;
    mType = 0;
    mScale = 1.0f;
    mName[0] = 0;
    mEffectName[0] = 0;
}

// defined inline here
inline cEffectDef::~cEffectDef() {
}

// The list is a plain member (no destructor anywhere in its hierarchy, so the manager's destructor has nothing
// to run for it); its constructor runs in member order without a null test
cEffectManager::cEffectManager()
    : mpEngine(0), mDefCount(0), mpCameraEffect(0) {
    mCameraEffectIntensity = 1.0f;
    mCameraEffectFade = 0;
    mCameraEffectFadeElapsed = 1.0f;
    mCameraEffectFadeTime = 1.0f;
    psCopyVec4(&mCameraPosition, &gOrigin);
    mFlushing = 0;
    mpEngine = new cEffectPlatform;
    mpEngine->init();
    setDrawParticleLists(1);
    mpEngine->mbSortParticles = 0;
    mpEngine->mbAdvanceFrame = 0;
    gEffectManager = this;
}

// The list is torn down by building it again in place with its own tag, null-tested as every new-expression.
cEffectManager::~cEffectManager() {
    mCameraHandle.stop(0);
    handleBaseRemoveFromList(&mCameraHandle);
    mpCameraEffect = 0;
    if (mpEngine) {
        mpEngine->shutdown();
        delete mpEngine;
        mpEngine = 0;
    }
    mDefCount = 0;
    mDefs.deleteAll();
    new (&mDefs) cEffectDefList(mDefs.mpTag);
}

cEffectPlatform::~cEffectPlatform() {
}

void cEffectManager::create() {
    gEffectManager = new cEffectManager;
}

void cEffectManager::destroy() {
    if (gEffectManager) {
        delete gEffectManager;
        gEffectManager = 0;
    }
}

// the world's water level through its accessor
void cEffectManager::update(int mode, int arg1, int arg2, int arg3) {
    gxResetToDefaultDrawState();
    renderApplySunAmbient();
    cRenderParams* params = gSceneRenderer.getRenderParams();
    drawSetModeFilter(arg1, arg2);
    drawSetMode(mode);
    drawSetFlaggedNodesOnly(arg3);
    f32 size5C;
    f32 size58;
    if (mode == 3) {
        size5C = renderParamsScaledFarClip(params);
        size58 = renderParamsScaledAlphaDistance(params);
    } else {
        size5C = params->FarClipPlaneFX;
        size58 = params->alphaDistanceFX;
    }
    setFog((const sU8Color*)&params->fogColor, size58, size5C);
    f32 value60;
    f32 value64;
    f32 worldValue;
    value60 = params->mfVerticalDepthAlphaFogStartFX;
    worldValue = gWorldInstance->getWaterLevel();
    value64 = params->mfVerticalDepthAlphaFogEndFX;
    if (*gEffectCameraSlot) {
        worldValue = -500.0f;
    }
    setClipRange(value60 + worldValue, value64 + worldValue);
    if (mCameraEffectFade) {
        mCameraEffectFadeElapsed += 0.033f;
        if (mCameraEffectFadeElapsed > mCameraEffectFadeTime) {
            mCameraEffectFadeElapsed = mCameraEffectFadeTime;
        }
        if (mCameraEffectFade == -1) {
            mCameraEffectIntensity = 1.0f - mCameraEffectFadeElapsed / mCameraEffectFadeTime;
        } else {
            mCameraEffectIntensity = mCameraEffectFadeElapsed / mCameraEffectFadeTime;
        }
        if (mCameraEffectFadeElapsed == mCameraEffectFadeTime) {
            mCameraEffectFade = 0;
        }
    }
    if (mpEngine) {
        mpEngine->render();
    }
}

void cEffectManager::sortParticles(int enable) {
    if (mpEngine && enable) {
        mpEngine->sortParticles();
    }
}

void cEffectManager::advanceParticles(int enable) {
    if (mpEngine && enable) {
        mpEngine->advanceFrame();
    }
}

static inline sVector4 scaledPairs(const sVector4& v, f32 s) {
    return psScale4PairsZwOwn(v, s);
}

static inline sVector4 stepAlong(const sVector4& forward, f32 distance) {
    return scaledPairs(forward, distance);
}

static inline sVector4 pointAlong(const sVector4& origin, const sVector4& forward, f32 distance) {
    return psAdd3(origin, stepAlong(forward, distance));
}

static inline sVector4 pointAhead(const sVector4& origin, const sVector4& forward, f32 distance) {
    return pointAlong(origin, forward, distance);
}

void cEffectManager::updateCameraEffect(int enable) {
    if (enable) {
        if (mpEngine) {
            cViewer* view = gCurrentView;
            if (mpCameraEffect) {
                mCameraHandle.setIntensity(0, mCameraEffectIntensity);
                int type = mpCameraEffect->mType;
                if (type == 1 || type == 2) {
                    cAttachPoint* attach = &view->mAttach;
                    if (type == 2) {
                        mCameraHandle.setAttachPoint(attach);
                    } else {
                        f32 scale = tequilaGetDefinitionLength(mpEngine, mpCameraEffect->mIndex);
                        sVector4 target = pointAhead(attach->mPosition, attach->mForward, scale);
                        effectHandleSetPositionXyz(&mCameraHandle, &target);
                    }
                }
            }
        }
        flush();
    }
}

void cEffectManager::flush() {
    mFlushing = 1;
    if (mpEngine) {
        mpEngine->update(1.0f, 1);
        tequilaInterpolateEffects(mpEngine);
    }
    mFlushing = 0;
}

cEffectDef* cEffectManager::createDef() {
    return new (mDefs) cEffectDef;
}

void cEffectManager::addDef(const char* name, const char* effectFile, int type) {
    cEffectDef* def = createDef();
    def->mType = type;
    strcpy(def->mName, name);
    int index;
    if (effectFile && *effectFile) {
        index = tequilaFindDefinition(mpEngine, effectFile);
        if (index == 0) {
            index = tequilaGetFirstDefinition(mpEngine);
        }
    } else {
        index = tequilaGetFirstDefinition(mpEngine);
    }
    strcpy(def->mEffectName, tequilaGetDefinitionName(mpEngine, index));
    def->mIndex = index;
    mDefCount++;
}

int cEffectManager::loadEffect(int file, int size, const char* name, int type) {
    int result = mpEngine->loadParticleFile(file, size);
    addDef(name, name, type);
    return result;
}

void cEffectManager::start(const cEffectDef* effect, cEffectHandle* handle, const sVector3* position, int a, int b) {
    if (effect) {
        sVector4 point;
        if (position) {
            point.x = position->x;
            point.y = position->y;
            point.z = position->z;
            point.w = 0.0f;
        } else {
            point = gEffectDefaultStartPoint;
        }
        if (handle) {
            handle->stop(0);
        }
        tequilaStartEffect(mpEngine, effect->mIndex, handle, &point, a, b);
    }
}

void cEffectManager::stopEffect(const cEffectDef* effect) {
    tequilaSetDefinitionMode(mpEngine, effect->mIndex);
}

cEffectDef* cEffectManager::find(const char* name) const {
    const cEffectDefList& list = mDefs;
    cEffectDef* end = (cEffectDef*)list.mRing.mpEnd;
    for (cEffectDef* def = (cEffectDef*)list.mRing.mpBegin; def != end; def = (cEffectDef*)(sPoolRing::nodeOf(def)->mpNext + 1)) {
        if (stricmp(def->mEffectName, name) == 0) {
            return def;
        }
    }
    return 0;
}

void cEffectManager::setDrawParticleLists(u8 value) {
    mpEngine->mbDrawParticleLists = value;
}

void* cEffectManager::operator new(unsigned long size) {
    return heapAlloc(size, 1, 10);
}

void cEffectManager::operator delete(void* block) {
    heapReleaseNoop(block, sizeof(cEffectManager), 1, 10);
}

int cEffectPlatform::getBlockCount() {
    return gGame.mbMenuLevel ? 1 : 3;
}

int cEffectPlatform::getParticlesPerBlock() {
    return gGame.mbMenuLevel ? 8 : 0x200;
}

int cEffectPlatform::getHeapSize() {
    return gLevelSettings->mTequilaMemoryHeap << 10;
}

void cEffectPlatform::stopAllCommands() {
}

f32 cEffectPlatform::getWaterLevel() {
    return gWorldInstance->mWaterLevel;
}

int cEffectPlatform::getViewIndex() {
    return mpCamera ? 0 : gCurrentViewIndex;
}

void* cEffectPlatform::getViewPosition(u32 index) {
    cViewer* view;
    if (mpCamera) {
        view = (cViewer*)mpCamera;
    } else {
        view = index < gNumLocalViews ? gLocalViews[index] : 0;
    }
    return &view->mAttach.mPosition;
}

u32 cEffectPlatform::getViewCount() {
    return gNumLocalViews;
}

void cEffectPlatform::logMessage(const char*) {
}

void cEffectPlatform::reportError(const char*) {
    if (sLastErrorReportFrame.mValue != gGameFrame) {
        sLastErrorReportFrame.mValue = gGameFrame;
    }
}

inline const char* getEffectDirectory() {
    return "data/effects/";
}

const char* cEffectPlatform::getParticleDirectory() {
    return getEffectDirectory();
}

void cEffectPlatform::stopCommand(int) {
}

int cEffectPlatform::findCommand(const char*) {
    return -1;
}

int cEffectPlatform::executeNamedCommand(void* arg0, void* __restrict arg1) {
    psCopyVec4(&gEffectManager->mCameraPosition, &((cAttachPoint*)arg1)->mPosition);
    gScriptManager.mManager.callFunction((const char*)arg0);
    return 0;
}

int cEffectPlatform::executeCommand(void*, void*) {
    return 0;
}

int cEffectPlatform::getDrawBufferSize() {
    return gGame.mbMenuLevel ? 0x400 : 15000;
}

template void cGrowPoolList<cEffectDef>::deleteAll();
template class cGrowPoolList<cEffectDef>;

void cEffectDefList::sort() {
    SORT_BY_KEY(cEffectDef, this);
}
