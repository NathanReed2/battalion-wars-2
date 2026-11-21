// The list of the objects around a point, the frame buffer copies and the render pass
// and the frame driver. cWaypoint is cGameLoop.
#include "game/cObject.h"
#include "game/cArmyAllegiance.h"
#include "game/camera_fade_calls.h"
#include "game/cCameraFade.h"
#include "game/cEffectManager.h"
#include "game/cHUD.h"
#include "game/cLevelSettings.h"
#include "game/cMemTag.h"
#include "game/cRenderParams.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/cDetectMarker.h"
#include "game/cCheatCodeReaderBase.h"
#include "game/cRadarBlipList.h"
#include "game/cWorldRenderer.h"
#include "game/renderPass_calls.h"
#include "game/cViewer.h"
#include "game/cWaypoint.h"
#include "game/cWorld.h"
#include "game/cSkydome.h"
#include "game/cCompoundFileLoader.h"
#include "game/ReflectClass.h"
#include "game/msl_math_calls.h"
#include "game/net/cGame.h"
#include "game/net/placement_new.h"
#include "game/net/sProbe.h"
#include "game/radio_messages.h"
#include "game/texture_layer_calls.h"
#include "game/kuju_ps.h"
#include "game/sHeapArena.h"
#include "game/sVector4.h"
#include "game/gameLoop_calls.h"
#include "game/cUpdateVisitor.h"
#include "game/cDebugConsole.h"
#include "game/cUnitGroupSelector.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/cHUDModalList.h"
#include "game/cHUDPopupBox.h"
#include "game/cAnimatedModel.h"
#include "game/cPhysicsEngine.h"
#include "game/cPhysicsGlobalParamSet.h"
#include "game/cPhysicsGlobalParams.h"
#include "game/cStreamPlayer.h"
#include "game/cSprite.h"
#include "game/aim_math.h"
#include "game/cGrowPoolLists.h"
#include "game/pool_visit.h"
#include "game/net/cGameLoop.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerInput.h"
#include "game/cCamera.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/os_types.h"
#include "game/frame_time.h"
#include "game/cReflectionManager.h"
#include "game/cObjectCreateArgs.h"
#include "game/ReflectObject.h"
#include "game/cGroundProbe.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagValue.h"
#include "game/cFlagsDescriptor.h"
#include "game/cPoolElement.h"
#include "game/tequilaCalls.h"
#include "game/cCharacter.h"
#include "game/cCubicCurve.h"
#include "game/cLog.h"
#include "game/cPlayerSettings.h"
#include "game/cPoolListRegistry.h"
#include "game/cSceneRenderer.h"
#include "game/cShoreGrids.h"
#include "game/cViewControls.h"
#include "game/hudTargetMarker.h"
#include "game/net/cOrderLinkManager.h"
#include "game/sSprite.h"
#include "game/soundEngine.h"
#include "game/terrainParticleCell.h"
#include "game/video.h"
#include "game/sPhysicsScene.h"
#include "game/textureLayer.h"

extern cMemTag gLevelTag;                    // the level's tag

extern cCameraPoolList gCameraPoolList;               // the parts of the world (cPoolListRegistry)
extern sTequilaRenderSettings gTequilaDetailSettings;               // cParticleInterface
extern sPhysicsScene* gPhysicsScene;             // the physics scene (sPhysicsScene)
extern u8 gHomeMenuUp;                         // the game is a single-player mission being paused (homeButton)
extern u8 gMissionComplete;
extern u8 gMissionWon[4];
extern f32 gScreenSize[];
extern s32 gNoObject[2];
extern u8 gVideoIs60Hz;
extern u8 gEuRgb60Mode;
#if BUILD_VERSION >= BW2_EU
extern u8 gProgressiveScanMode;
#endif
extern u8 gSoundGamePaused;
extern const f32 kNearlyOne;
extern cStreamPlayer* gStreamPlayer;             // the stream player
extern const sQuaternion kQuaternionIdentity;
extern f32 gVideoFrameSeconds;
extern cStreamedAudioPlayerBase* gAudioPlayer;

// the music state of the mission
u8 gTargetFps = 60;                           // frames per second of the game (50 or 60)
f32 gMeasuredFps = 60.0f;
f32 gFrameRate = 60.0f;
f32 gSmoothedFps = 60.0f;
f32 gFrameRateScale = 1.0f;
f32 gMeasuredFrameSeconds = 0.01666f;
f32 gFrameTime = 0.01666f;
f32 gGravity = -19.62f;
f32 gMusicVolumeBlend = 1.0f;
f32 gAmbienceVolumeBlend = 1.0f;
s8 gPausedStateHandle = -1;

// the heap's destructor is inline (as in physicsAllocator): the member destruction calls the cNetAllocator one
inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

cRadarBlipList* volatile gRadarBlipList;           // volatile, as cRadarBlipList.h declares it (cHUDRadar::update reads it again after each call)
u8 gRadarBlipListExists;
s64 gLastFrameTicks;
f32 gGravityStep;
f32 gGameTime;
f32 gNoPauseTime;
u32 gGameFrame;
f32 gScreenHeightScale;
s32 gMusicFadeFrames;
f32 gMusicFadeStep;
f32 gMusicFadeTarget;
s32 gAmbienceFadeFrames;
f32 gAmbienceFadeStep;
u8 gPauseEntered;
u8 gGamePaused;
#if BUILD_VERSION >= BW2_EU
s32 gPauseAudioRequest;                         // EU: from driverSetNextMode: 1 pause the sound for a lost controller, 2 resume it
#endif
extern u8 gWaypointDrawFlag;                         // cWaypoint

cRadarBlipList::cRadarBlipList() {
    mGroups[0].mMask = 2;
    mGroups[0].mArmyMask = 2;
    mGroups[0].mColour[0] = 0xFF;
    mGroups[0].mColour[1] = 0;
    mGroups[0].mColour[2] = 0;
    mGroups[0].mColour[3] = 0xFF;
    mGroups[0].mKind = 2;
    mGroups[0].mBlipFlags = 0;
    mGroups[1].mMask = 1;
    mGroups[1].mArmyMask = 1;
    mGroups[1].mColour[0] = 0x40;
    mGroups[1].mColour[1] = 0x40;
    mGroups[1].mColour[2] = 0xFF;
    mGroups[1].mColour[3] = 0xFF;
    mGroups[1].mKind = 1;
    mGroups[1].mBlipFlags = 0;
    new (gLevelTag, 0) cRadarBlip[128];            // the result is dropped
    mCount = 0;
    mRadius = 85.0f;
}

extern "C" void radarListCreate() {
    if (!gRadarBlipListExists) {
        gRadarBlipList = new (gLevelTag, 0) cRadarBlipList;
        gRadarBlipListExists = 1;
    }
}

extern "C" void radarListDelete() {
    delete gRadarBlipList;
    gRadarBlipList = 0;
    gRadarBlipListExists = 0;
}

static inline cArmyAllegiance* allegianceOf(cLevelSettings* settings, int army) {
    if (army >= 0 && army < 7) {
        return settings->mAllegiance[army];
    }
    return 0;
}

extern "C" void radarListSetArmyOfUnit(cRadarBlipList* self, cUnit* unit) {
    cArmyAllegiance* allegiance = allegianceOf(gLevelSettings, unit->mOwnerArmy);
    self->mGroups[0].mMask = allegiance->mMask;
    self->mGroups[0].mArmyMask = allegiance->mMask;
    self->mGroups[1].mMask = armyGetMask(allegiance->mArmy);
    self->mGroups[1].mArmyMask = armyGetMask(allegiance->mArmy);
    self->mQueryMask = 0x21C23;
}

// the sphere is copied pair by pair
extern "C" void radarListQueryAround(cRadarBlipList* self, const sVector4* position) {
    self->mCount = 0;
    if (self->mQueryMask) {
        sVector4 sphere;
        psCopyVec4Pairs(sphere, position);
        sphere.w = self->mRadius;
        worldQuerySphere(gWorld, &sphere, self->mQueryMask, (bool (*)(sVector4*, void*))radarListQueryCallback, self, 3);
    }
}

extern "C" bool radarListQueryCallback(sRadarShapeHit* hit, cRadarBlipList* self, f32 distSq) {
    radarListAddUnit(self, hit, distSq);
    return self->mCount < 0x80;
}

extern "C" void radarListAddUnit(cRadarBlipList* self, sRadarShapeHit* hit, f32 distSq) {
    if (self->mCount < 0x80 && distSq <= self->mRadius * self->mRadius) {
        cUnit* unit = hit->mpUnit;
        if (unit->getInfo()->mNoRadar == 0 && !(unit->mFlags & 0x2000) && (unit->State != 0 || unit->mbKeepOnMap != 0)) {
            unit->getMaterial();
            if (objectIsLive(unit)) {
                if (unit->mFlags & 0x40) {
                    f32 time = gGameTime;
                    f32 phase = fmod((f32)unit->mId / 10000.0f + time, 0.5);
                    if (phase > 0.25f) {
                        return;
                    }
                }
                int group = 0;
                if (hit->mFlags & self->mGroups[0].mMask) {
                    self->mGroups[0].mBlipFlags &= ~2;
                    group = 0;
                }
                if (hit->mFlags & self->mGroups[1].mMask) {
                    self->mGroups[1].mBlipFlags |= 2;
                    group = 1;
                }
                u16 blipKind;
                u16 blipFlags;
                blipFlags = self->mGroups[group].mBlipFlags;
                blipKind = self->mGroups[group].mKind;
                cRadarBlip* entry = &self->mEntries[self->mCount];
                u32 colour = unitGetArmyColour(unit);
                sProbeBody* body = unit->getBody();
                entry->mX = body->mTransform[3][0];
                entry->mZ = body->mTransform[3][2];
                entry->mColour[0] = ((u8*)&colour)[0];
                entry->mColour[1] = ((u8*)&colour)[1];
                entry->mColour[2] = ((u8*)&colour)[2];
                entry->mColour[3] = ((u8*)&colour)[3];
                entry->mKind = blipKind;
                entry->mBlipFlags = blipFlags;
                entry->mIconId = -1;
                entry->mpUnit = unit;
                entry->mFlags = hit->mFlags;
                self->mCount++;
            }
        }
    }
}

cRadarBlip::cRadarBlip() {
}

cRadarBlip::~cRadarBlip() {
}

cWorldRenderer::cWorldRenderer() : mbCameraEffectLastFrame(0) {
    mbDrawWaypoints = 0;
    mbFrameCopyEnabled = 0;
    mFlags = -1;
    mHeapReady = 0;
    frameCopyCreateHeap(this, 0x145000);
}

cWorldRenderer::~cWorldRenderer() {
    frameCopyReleaseSlots(this);
}

extern "C" void worldRendererStartMission(cWorldRenderer* self) {
    worldRendererSetMissionFlag(self, self->mbDrawWaypoints);
    frameCopySetFlags(self, -1);
    unitSetShadowDistance(75.0f);
    characterSetAnimUpdateLod(false);
}

extern "C" void worldRendererEndMission(cWorldRenderer*) {
}

// the pause check, as an inline
static inline bool isNotPaused() {
    return gameIsPaused() == 0;
}

extern "C" void sceneRenderPasses(cWorldRenderer* self) {
    bool b;
    sTequilaRenderSettings params;
    params.mScale = 1.0f;
    params.mBox.mCylinderLowDetailRatio = 30.0f;
    params.mBox.mCylinderMediumDetailRatio = 300.0f;
    params.mBox.mSphereLowDetailRatio = 30.0f;
    params.mBox.mSphereMediumDetailRatio = 300.0f;
    params.mEnabled = 0;
    tequilaSettingsSet(&params);
    u32 flags = self->mFlags;
    switch (gGame.mpGameLoop->mMode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6: {
        worldDrawChunks(gWorld, 0, !(flags & 1));
        u32 shadows = flags & 4;
        if (shadows) {
            sceneCullThird(self);
        }
        u32 sky = flags & 2;
        if (sky) {
            worldDrawPatchNodesAndDecals(gWorld, 0, 0);
        }
        if (shadows) {
            sceneCullFirst(self);
        }
        gEffectManager->sortParticles(1);
        GXSetMisc(GX_MT_XF_FLUSH, GX_XF_FLUSH_SAFE);
        u32 water;
        u32 effects = flags & 8;
        if (effects) {
            gEffectManager->update(1, 0, 1, 0);
        }
        GXSetMisc(GX_MT_XF_FLUSH, GX_XF_FLUSH_NONE);
        water = flags & 0x10;
        if (water) {
            worldDrawTerrainParticles(gWorld, 0, 1);
        }
        if (shadows) {
            sceneDrawQueuedModels(self, 3);
        }
        if (flags & 0x20) {
            if (gWorldInstance->mWaterRender) {
                bool menu = gGame.mpGameLoop->mMode == 3;
                int a = cCheatCodeReaderBase::sInstance->isGameRunning();
                b = a == 0;
                int c = 0;
                int d = 0;
                if (isNotPaused() && !menu) {
                    d = 1;
                }
                if (d && !b) {
                    c = 1;
                }
                sceneUpdateWaterAndShore(self, c);
            }
        }
        if (sky) {
            worldDrawPatchNodesAndDecals(gWorld, 0, 1);
        }
        if (shadows) {
            sceneDrawQueuedModels(self, 2);
        }
        if (water) {
            worldDrawTerrainParticles(gWorld, 0, 0);
        }
        if (shadows) {
            sceneDrawQueuedModels(self, 0);
        }
        GXSetMisc(GX_MT_XF_FLUSH, GX_XF_FLUSH_SAFE);
        if (effects) {
            gEffectManager->update(0, 0, 0, 0);
        }
        if (shadows) {
            sceneDrawQueuedModels(self, 1);
        }
        if (effects) {
            gEffectManager->update(3, 0, 3, 0);
            gEffectManager->update(2, 0, 2, 0);
        }
        if (flags & 0x100) {
            gEffectManager->update(4, 2, 0, 0);
        }
        drawQueueReset();
        gEffectManager->advanceParticles(1);
        GXSetMisc(GX_MT_XF_FLUSH, GX_XF_FLUSH_NONE);
        break;
    }
    case 7:
    case 8:
    case 9:
        return;
    }
}

// the pass gets the scene and the mode as every scene pass does
extern "C" void sceneRunObjectsByDistanceIfFlagged(cWorldRenderer* self) {
    u32 flags = self->mFlags;
    int mode = gGame.mpGameLoop->mMode;
    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
        if (flags & 0x80) {
            sceneRunObjectsByDistance(self, mode);
        }
        break;
    case 7:
    case 8:
    case 9:
        return;
    }
}

extern "C" void sceneScaleFog(cWorldRenderer*, f32 factor) {
    cViewer* view = gCurrentView;
    viewRestoreFogValues(view);
    viewScaleFogValues(view, factor);
    viewUpdateAttachMatrices(view);
}

// a reflection scale of the world, raised to 0.1
static inline f32 clampedScale(cWorld* world, int index) {
    if (world->mReflectionScale[index] < 0.1f) {
        world->mReflectionScale[index] = 0.1f;
    }
    return world->mReflectionScale[index];
}

// Mode 7 has no case.
extern "C" void sceneRenderView(cWorldRenderer* self, u32 pass) {
    u8 dither;
    u8 layerMode;
    bool hold;
    u32 renderFlags;
    u32 flags;
    u32 reflect;
    u32 objects;
    sTequilaRenderSettings params;
    params.mScale = 1.0f;
    params.mBox.mCylinderLowDetailRatio = 30.0f;
    params.mBox.mCylinderMediumDetailRatio = 300.0f;
    params.mBox.mSphereLowDetailRatio = 30.0f;
    params.mBox.mSphereMediumDetailRatio = 300.0f;
    params.mEnabled = 1;
    renderFlags = gRenderFlags;
    hold = false;
    tequilaSettingsSet(&params);
    if (gCurrentView) {
        viewSaveFogValues(gCurrentView);
    }
    if (gEffectManager && isNotPaused() && cCheatCodeReaderBase::sInstance->isGameRunning()) {
        int mode = gGame.mpGameLoop->mMode;
        if (mode == 0 || (mode == 3 && gGame.controllerLost()) || gGame.mbFrontend) {
            hold = true;
        }
    }
    u8 previous = self->mbCameraEffectLastFrame;
    self->mbCameraEffectLastFrame = hold;
    if (gEffectManager) {
        hold = hold | previous;
    }
    if (pass == 1) {
        if (hold) {
            gEffectManager->updateCameraEffect(1);
        }
        return;
    }
    layerMode = gSingleStageMode;
    spriteExchangeSingleStageMode(gRenderParams->mbWaterRefObjectUseSimpleShaders != 0);
    flags = self->mFlags;
    dither = gGraphicsState.mDither;
    int mode = gGame.mpGameLoop->mMode;
    if (dither) {
        GXSetDither(0);
        gGraphicsState.mDither = 0;
    }
    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6: {
        sceneScaleFog(self, clampedScale(gWorldInstance, 0));
        if ((flags & 0x40) && gWorldInstance->mWaterRender) {
            worldDrawChunks(gWorld, 0, 2);
        } else {
            renderFlags &= ~0x8000;
        }
        if (hold) {
            gEffectManager->updateCameraEffect(1);
        }
        reflect = renderFlags & 0x8000;
        if (reflect) {
            sceneScaleFog(self, clampedScale(gWorldInstance, 1));
            sceneCullSecondAndFourth(self);
            if (reflect) {
                if (renderFlags & 4) {
                    gEffectManager->sortParticles(1);
                }
                sceneDrawQueuedModels(self, 2);
                sceneDrawQueuedModels(self, 0);
            }
        }
        GXSetMisc(GX_MT_XF_FLUSH, GX_XF_FLUSH_SAFE);
        if (reflect) {
            objects = renderFlags & 4;
            if (objects) {
                if (gWorldInstance->mReflectionScale[3] > 0.0f) {
                    sceneScaleFog(self, gWorldInstance->mReflectionScale[3]);
                    gEffectManager->update(0, 0, 0, 1);
                }
            }
            sceneScaleFog(self, clampedScale(gWorldInstance, 1));
            sceneDrawQueuedModels(self, 1);
            if (objects) {
                if (gWorldInstance->mReflectionScale[3] > 0.0f) {
                    gEffectManager->update(3, 0, 3, 1);
                    sceneScaleFog(self, gWorldInstance->mReflectionScale[3]);
                    gEffectManager->update(2, 0, 2, 1);
                }
            }
        }
        drawQueueReset();
        if (renderFlags & 4) {
            gEffectManager->advanceParticles(0);
        }
        GXSetMisc(GX_MT_XF_FLUSH, GX_XF_FLUSH_NONE);
        sceneScaleFog(self, 1.0f);
        break;
    }
    case 5:
    case 8:
    case 9:
        break;
    }
    spriteExchangeSingleStageMode(layerMode);
    if (gGraphicsState.mDither != dither) {
        GXSetDither(dither);
        gGraphicsState.mDither = dither;
    }
}

extern "C" void sceneDrawPlayerOverlay(cWorldRenderer*, int player) {
    switch (gGame.mpGameLoop->mMode) {
    case 0:
    case 4:
        cDetectMarker::drawAll();
        radioDrawMarker();
        if (hudGetByPlayerIndex(player)) {
            hudGetByPlayerIndex(player)->render();
        }
        gCameraFade.draw();
        break;
    case 3:
        if (hudGetByPlayerIndex(player)) {
            hudGetByPlayerIndex(player)->render();
        }
        gCameraFade.draw();
        break;
    case 7:
    case 8:
    case 9:
        break;
    }
}

extern "C" void sceneCullFirst(cWorldRenderer*) {
    modelBeginDrawState(0);
    waypointDrawDebug();
    cullListsCullFirst();
    modelEndDrawState();
}

extern "C" void sceneCullSecondAndFourth(cWorldRenderer*) {
    modelBeginDrawState(0);
    cullListsCullSecondAndFourth();
    modelEndDrawState();
}

extern "C" void sceneRunObjectsByDistance(cWorldRenderer*, int) {
    objectsRunByDistance();
}

extern "C" void sceneCullThird(cWorldRenderer*) {
    modelBeginDrawState(0);
    cullListsCullThird();
    modelEndDrawState();
}

extern "C" void sceneDrawQueuedModels(cWorldRenderer*, int layer) {
    modelBeginDrawState(0);
    modelDrawQueued(layer);
    modelEndDrawState();
}

extern "C" void sceneUpdateWaterAndShore(cWorldRenderer*, int enable) {
    worldUpdateWaterLevelAndShore(gWorld, (void*)enable);
    worldDrawShore(gWorld, 0);
}

extern "C" void worldRendererSetMissionFlag(cWorldRenderer* self, u8 value) {
    gWaypointDrawFlag = value;
    self->mbDrawWaypoints = value;
}

// the view at index, 0 past the count
static inline cViewer* viewAt(const s32& index) {
    return (u32)index < gNumLocalViews ? gLocalViews[index] : 0;
}

// the view being drawn
static inline cViewer* getView() {
    return viewAt(gCurrentViewIndex);
}

extern "C" sTexture* frameCopySlotAtViewOffset(cWorldRenderer* self, u32 key, int xOffset, int yOffset, u16 width, u16 height, int halve,
                                 int format, int copyFormat, int tlutFormat, void* tlutData, u16 tlutEntries) {
    cViewer* view = getView();
    s16 corner[2];
    s16 opposite[2];
    viewGetClipRectCorners(view, corner, opposite);
    corner[0] += xOffset;
    corner[1] += yOffset;
    int index = frameCopyFindOrMakeSlot(self, corner[0], corner[1], width, height, halve, format, copyFormat, tlutFormat, tlutData,
                            tlutEntries);
    if (index < 0) {
        return 0;
    }
    cFrameCopySlot* slot = &self->mSlots[index];
    slot->mKey = key;
    return &slot->mTexture;
}

extern "C" sTexture* frameCopySlotForWholeView(cWorldRenderer* self, u32 key, int halve, int format, int copyFormat, int tlutFormat,
                                 void* tlutData, u16 tlutEntries) {
    cViewer* view = getView();
    if (!view) {
        return 0;
    }
    s16 corner[2];
    s16 opposite[2];
    viewGetClipRectCorners(view, corner, opposite);
    int index = frameCopyFindOrMakeSlot(self, corner[0], corner[1], opposite[0] - corner[0], opposite[1] - corner[1], halve, format,
                            copyFormat, tlutFormat, tlutData, tlutEntries);
    if (index < 0) {
        return 0;
    }
    cFrameCopySlot* slot = &self->mSlots[index];
    slot->mKey = key;
    return &slot->mTexture;
}

extern "C" sTexture* frameCopyFindSlotByKey(cWorldRenderer* self, u32 key) {
    for (int i = 0; i < 4; i++) {
        u32 slotKey = self->mSlots[i].mKey;
        if (slotKey == key) {
            return &self->mSlots[i].mTexture;
        }
    }
    return 0;
}

extern "C" int frameCopyFindOrMakeSlot(cWorldRenderer* self, u16 x, u16 y, u16 width, u16 height, int halve, int format, int copyFormat,
                           int tlutFormat, void* tlutData, u16 tlutEntries) {
    u16 w = halve ? width >> 1 : width;
    u16 h = halve ? height >> 1 : height;
    u32 size = textureGetBufferSize(w, h, format, 0, 0);
    int found = -1;
    int unused = -1;
    bool create = true;
    for (int i = 0; i < 4; i++) {
        if (self->mSlots[i].mKey == 0) {
            if (self->mSlots[i].mpBuffer == 0) {
                unused = i;
                break;
            }
            if (self->mSlots[i].mTexture.mHeight == h && self->mSlots[i].mTexture.mWidth == w && self->mSlots[i].mTexture.mFormat == format) {
                found = i;
                create = false;
                break;
            }
            if (self->mSlots[i].mSize >= size) {
                if (found < 0 || self->mSlots[found].mSize >= self->mSlots[i].mSize) {
                    found = i;
                }
            }
        }
    }
    if (found < 0 && unused < 0) {
        return -1;
    }
    if (found < 0) {
        found = unused;
        self->mSlots[found].mpBuffer = self->mHeap.allocAligned(size + 0x20, 0x20);
        if (self->mSlots[found].mpBuffer == 0) {
            return -1;
        }
        self->mSlots[found].mSize = size;
    }
    cFrameCopySlot* slot = &self->mSlots[found];
    if (create) {
        textureClearTexelsSet(&slot->mTexture);
        char name[] = "SharedFrameBufferCopyTexture0";
        name[28] += found;
        void* data = (void*)(((u32)slot->mpBuffer + 0x1F) & ~0x1F);
        textureSetUp(&slot->mTexture, name, w, h, format, 1, data, tlutFormat, tlutData, tlutEntries);
        u32 bytes = textureGetBufferSize(w, h, format, 0, 0);
        memset(data, 0, bytes);
        DCInvalidateRange(data, bytes);
        textureSetWrapModesIfChanged(&slot->mTexture, 0, 0);
    }
    if (copyFormat < 0 || copyFormat == format) {
        slot->mCopy.setCopyTexture(&slot->mTexture);
    } else {
        slot->mCopy.setCopyDestination((void*)(((u32)slot->mpBuffer + 0x1F) & ~0x1F), w, h, copyFormat);
    }
    slot->mCopy.setCopyRect(x, y, width, height);
    slot->mCopy.copyToTexture(0, 1, 1);
    return found;
}

extern "C" void frameCopyReleaseSlot(cWorldRenderer* self, sTexture* texture, int) {
    for (int i = 0; i < 4; i++) {
        if (texture == &self->mSlots[i].mTexture) {
            self->mSlots[i].mKey = 0;
            return;
        }
    }
}

extern "C" void frameCopyReleaseSlots(cWorldRenderer* self) {
    for (u32 i = 0; i < 4; i++) {
        if (self->mSlots[i].mpBuffer) {
            textureClearTexelsSet(&self->mSlots[i].mTexture);
            self->mSlots[i].mpBuffer = 0;
            self->mSlots[i].mSize = 0;
            self->mSlots[i].mKey = 0;
        }
    }
    if (self->mHeapReady) {
        gxWaitForDrawDone();
        self->mHeap.shutdown();
        self->mHeapReady = 0;
    }
}

extern "C" void frameCopyCreateHeap(cWorldRenderer* self, u32 size) {
    heapAlignTop(0x40, gCurrentMemoryFrame, 4);
    void* memory = heapAlloc(size, gCurrentMemoryFrame, 4);
    self->mHeapReady = self->mHeap.initFromBuffer("FrameBuffer Texture Heap", memory, (size + 0x3F) & ~0x3F);
}

extern "C" void frameCopySetFlags(cWorldRenderer* self, u32 flags) {
    self->mFlags = flags;
}

cFrameCopySlot::cFrameCopySlot() {
    mpBuffer = 0;
    mSize = 0;
    mKey = 0;
}

cFrameCopySlot::~cFrameCopySlot() {
    textureClearTexelsSet(&mTexture);
}

extern "C" void tequilaSettingsSet(const sTequilaRenderSettings* params) {
    gTequilaDetailSettings = *params;
}

// the frame driver starts in no mode
cGameLoop::cGameLoop() {
    mRunning = 0;
    mMode = 0;
    mOverride = -1;
    mFrames = 0;
    slotChainClearSlots(mSlots);
    mTickCount = 0;
    driverResetClock(this, 1, 0);
}

cGameLoop::~cGameLoop() {
}

extern "C" void driverStart(cGameLoop* self) {
    self->mCloudAngle[0] = 0.0f;
    self->mCloudAngle[1] = 0.0f;
    self->mCloudAngle[2] = 0.0f;
    self->mCloudAngle[3] = 0.0f;
    self->mCloudAngle[4] = 0.0f;
    self->mCloudAngle[5] = 0.0f;
    self->mCloudAngle[6] = 0.0f;
    self->mCloudAngle[7] = 0.0f;
    driverResetClock(self, 0, 1);
    driverCreateSingletons(self);
    radioReset();
    self->mRunning = 1;
    self->mMode = -1;
    self->mOverride = -1;
    gGameTime = 0.0f;
    gNoPauseTime = 0.0f;
    self->mTickCount = 0;
}

// the scene's engine parameters as builds them (the array constructor of two, each with the defaults)
struct sSceneParams : sEngineParams {
    sSceneParams() : sEngineParams(9.81f, 0.001f, 0.0f) {}
};
struct sSceneParamPair {
    sSceneParams mEngines[2];
};

// the set's engine parameters i
static inline cPhysicsGlobalParams* engineParamsOf(const cPhysicsGlobalParamSet* set, int i) { return set->mpEngineParams[i]; }

extern "C" void driverCreatePhysicsScene(cGameLoop* self, u32 bytes) {
    if (!gGame.mbMenuLevel) {
        sSceneParamPair pair;
        cPhysicsGlobalParamSet* set = gPhysicsGlobalParamSet;
        if (set) {
            cPhysicsGlobalParams* second = engineParamsOf(set, 1);
            cPhysicsGlobalParams* first = engineParamsOf(set, 0);
            if (second) {
                second->fillSceneTable(&pair.mEngines[1].mGravity);
            }
            if (first) {
                first->fillSceneTable(&pair.mEngines[0].mGravity);
            }
        }
        physicsSceneCreate(&pair, gGame.mpMissionInfo->mPhysEngine, bytes);
        physicsSceneSetAngleCosines(gPhysicsScene, 0.43633232f, 0.61086524f);     // 25 and 35 degrees
    }
    cEffectManager::create();
}

extern "C" void driverDestroyPhysicsSceneAndEffects(cGameLoop* self) {
    physicsSceneDestroy();
    cEffectManager::destroy();
}

extern "C" int driverRunFrame(cGameLoop* self) {
    OSGetTime();   // the time read is dropped
    if (self->mOverride != -1) {
        driverLeaveMode(self, self->mMode);
        driverEnterMode(self, self->mOverride);
        self->mMode = self->mOverride;
        self->mOverride = -1;
        self->mFrames = 0;
    }
    switch (self->mMode) {
    case 0:
        driverRunNormalMode(self);
        break;
    case 3:
        driverRunPausedFrame(self);
        break;
    case 4:
        driverRunPausingMode(self);
        break;
    case 1:
    case 2:
    case 6:
        driverRunCameraOnlyMode(self);
        break;
    case 5:
    case 7:
    case 8:
    case 9:
        break;
    }
    self->mFrames++;
    driverUpdateFrameTime();
    return 0;
}

// returns the frame rate
extern "C" f32 driverUpdateFrameTime() {
    OSTime now = OSGetTime();
    f32 seconds = (f32)OSTicksToMicroseconds(now - gLastFrameTicks) / 1000000.0f;
    gLastFrameTicks = now;
    gMeasuredFps = 0.0f;
    gMeasuredFrameSeconds = seconds;
    if (seconds) {
        gMeasuredFps = 1.0f / seconds;
    }
    f32 blend = 0.05f * gMeasuredFps;
    gSmoothedFps = kNearlyOne * gSmoothedFps + blend;
    return gMeasuredFps;
}

extern "C" void driverRunNormalFrame(cGameLoop* self) {
    if (!((gGame.mIsNetworkGame || !gHomeMenuUp) && cCheatCodeReaderBase::sInstance->isGameRunning())) {
        cUpdateVisitor visitor;
        visitAll(gCameraPoolList, &visitor);
        cCheatCodeReaderBase::sInstance->updateFreeCamera();
    } else {
        if (!gGame.mbFrontend) {
            for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
                if (gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]) {
                    reinterpret_cast<cUnitGroupSelector*>(gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]->mpCursorState)->update();
                }
            }
        }
        driverUpdateHudAndCameraFade(self);
        cCheatCodeReaderBase::sInstance->updateFreeCamera();
        int normal = 1;
        if (hudIsAnyMenuOpen()) {
            if (!gGame.controllerLost()) {
                normal = 0;
            }
        }
        if (!normal) {
            cUpdateVisitor visitor;
            visitAll(gCameraPoolList, &visitor);
        } else {
            if (!gGame.mbMenuLevel) {
                if (gEffectManager) {
                    gEffectManager->updateCameraEffect(0);
                }
                driverTurnCloudLayers(self);
                slotChainHandOutSteps(self->mSlots);
            }
            if (!gGame.mbFrontend) {
                for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
                    cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
                    if (player) {
                        controllerReadAxes(player);
                    }
                }
            }
            driverStepPhysicsScene(self);
            controllersUpdateFreeLookAndRespawn(gPlayerControllers);
            decayFade();
            if (hudGetByPlayerIndex(0)) {
                pathfindingUpdate(gGame.mpPathWorld);
            }
            if (gGame.mpOrderLinkManager) {
                orderLinksUpdate(gGame.mpOrderLinkManager);
            }
            particleParamsUpdateGlobal();
            cSprite::animateAll(gFrameTime);
            f32 frame = gFrameTime;
            gGameTime = gGameTime + frame;
            gGameFrame++;
        }
        viewUpdateRumble(gPlayerViews[0], gNoPauseTime);
        f32 frame = gFrameTime;
        gNoPauseTime = gNoPauseTime + frame;
    }
}

// mode 0
extern "C" void driverRunNormalMode(cGameLoop* self) {
    if (gPauseEntered) {
        if (gAudioPlayer) {
            gAudioPlayer->removePausedState(gPausedStateHandle);
            gPausedStateHandle = -1;
        }
        gPauseEntered = 0;
    }
    if (gGame.mbFrontend) {
        gMusicVolumeBlend = 1.0f;
    }
    driverRunNormalFrame(self);
    driverFadeVolumes(self, 1.0f, 1.0f);
}

extern "C" void driverRunPausedFrame(cGameLoop* self) {
    cPlayerControllerView* first = gPlayerControllers->mpPlayer[0];
    if (first && !gGame.controllerLost()) {
        controllerReadAxes(first);
    }
#if BUILD_VERSION >= BW2_EU
    if (gPauseAudioRequest == 1) {
        gAudioPlayer->removePausedState(gPausedStateHandle);
        gPausedStateHandle = gAudioPlayer->pushPauseMonoAndStereoA();
        gPauseEntered = 1;
        gPauseAudioRequest = 0;
    }
    if (gPauseAudioRequest == 2) {
        gAudioPlayer->removePausedState(gPausedStateHandle);
        gPauseAudioRequest = 0;
        gPauseEntered = 0;
        gPausedStateHandle = -1;
    }
#endif
    if (!gPauseEntered) {
        if (gAudioPlayer && gPausedStateHandle == -1) {
            if (hudGetByPlayerIndex(0) && hudGetByPlayerIndex(0)->mpMenu && hudGetByPlayerIndex(0)->mpMenu->mbTutorialPause) {
                gPausedStateHandle = gAudioPlayer->pushPauseStereoA();
            } else if (gLevelSettings->mLevelType < 2) {
                gPausedStateHandle = gAudioPlayer->pushPauseMonoAndStereoA();
            }
        }
        gPauseEntered = 1;
    }
    if (gGame.controllerLost()) {
        for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
            if (gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]) {
                gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]->mFreezeFlags |= 0x10;
            }
        }
        driverRunNormalFrame(self);
        for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
            if (gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]) {
                gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]->mFreezeFlags &= ~0x10;
            }
        }
    } else {
        pausedUpdateHandlesUpdateAll();
        for (u32 i = 0; i < gNumLocalViews; i++) {
            if (hudGetByPlayerIndex(i)) {
                hudGetByPlayerIndex(i)->update();
            }
        }
        cSprite::animateAll(gFrameTime);
        viewUpdateRumble(gPlayerViews[0], gNoPauseTime);
        f32 frame = gFrameTime;
        gNoPauseTime = gNoPauseTime + frame;
    }
    u8 flag;
    int any = 0;
    u32 i;
    for (i = 0; i < gNumLocalViews; i++) {
        if (hudGetByPlayerIndex(i)) {
            if (any == 0 && hudGetByPlayerIndex(i)) {
                any = hudIsPauseFrameActive(hudGetByPlayerIndex(i));
            }
            flag = hudGetByPlayerIndex(i)->mpModalList->mbActive;
            cHUD* hud = hudGetByPlayerIndex(i);
            any = (any | (flag | hud->mpPopupBox->mbActive)) != 0;
        }
    }
    if (cControllerWatcher::get().mPaused) {
        any = 1;
    }
    if (any == 0) {
        driverSetNextMode(self, 0);
    }
    driverFadeVolumes(self, 0.0f, 0.0f);
}

// mode 4
extern "C" void driverRunPausingMode(cGameLoop* self) {
    driverSetNextMode(self, 3);
    driverUpdateHudAndCameraFade(self);
    driverFadeVolumes(self, 1.0f, 1.0f);
    viewUpdateRumble(gPlayerViews[0], gNoPauseTime);
    f32 frame = gFrameTime;
    gNoPauseTime = gNoPauseTime + frame;
}

extern "C" void driverRunCameraOnlyMode(cGameLoop* self) {
    driverFadeVolumes(self, 1.0f, 1.0f);
    controlsStopRumble(gPlayerViews[0], 0xFF);
    controlsStopRumble(gPlayerViews[1], 0xFF);
    cUpdateVisitor visitor;
    visitAll(gCameraPoolList, &visitor);
}

extern "C" void driverEnd(cGameLoop* self) {
    driverDestroyPhysicsSceneAndEffects(self);
    if (cDebugConsole::sInstance) {
        delete cDebugConsole::sInstance;
        cDebugConsole::sInstance = 0;
    }
    if (cProfileDisplay::sInstance) {
        delete cProfileDisplay::sInstance;
        cProfileDisplay::sInstance = 0;
    }
    poolsDeleteAll();
    cDetectMarker::shutdown();
    cSprite::shutdown();
    gCurrentCameraIds[0].mValue = gNoObject[0];
    gCurrentCameraIds[1].mValue = gNoObject[0];
    releaseResourceBank();
    self->mRunning = 0;
    driverLeaveMode(self, self->mMode);
    self->mMode = -1;
    self->mOverride = -1;
}

extern "C" void driverResetClock(cGameLoop* self, int apply, int reset) {
    if (reset) {
        randomTableFill(0x400);
    }
#if BUILD_VERSION >= BW2_EU
    if (gVideoIs60Hz || gProgressiveScanMode) {          // EU: progressive scan runs at 60 too
#else
    if (gVideoIs60Hz) {
#endif
        gTargetFps = 60;
    } else {
        gTargetFps = gEuRgb60Mode ? 60 : 50;
    }
    if (apply) {
        driverSetFrameRate((f32)gTargetFps);
    }
    gGameTime = 0.0f;
    gNoPauseTime = 0.0f;
    gGameFrame = 0;
    gScreenHeightScale = gScreenSize[1] / 448.0f;
    gMissionComplete = 0;
    gGravityStep = gGravity * gFrameTime;
    gMissionWon[0] = 0;
    gMissionWon[1] = 0;
    gMissionWon[2] = 0;
    gMissionWon[3] = 0;
}

extern "C" void driverCreateSingletons(cGameLoop*) {
    cProfileDisplay::sInstance = new cProfileDisplay;
    cDebugConsole::sInstance = new cDebugConsole;
}

extern "C" void driverStepPhysicsScene(cGameLoop* self) {
    if (gPhysicsScene) {
        gPhysicsScene->mWaterLevel = gWorld->mWaterLevel;
    }
    poolGroup3UpdateAll();
    if (!gGame.mbMenuLevel) {
        f32 time = gGameTime;
        f32 step = gFrameTime;
        physicsSceneStep(gPhysicsScene, step, time, gWorld, gGameFrame);
    }
    unitPoolPostPhysicsUpdateAll();
}

extern "C" void driverUpdateHudAndCameraFade(cGameLoop* self) {
    hudUpdateLocalViews();
    cDetectMarker::update();
    gCameraFade.update();
}

extern "C" void driverFadeVolumes(cGameLoop* self, f32 music, f32 ambience) {
    radioUpdate();
    if (gStreamPlayer && self->mMode != 3) {
        gMusicVolumeBlend = gMusicVolumeBlend + 0.1f * (music - gMusicVolumeBlend);
        if (gMusicFadeFrames) {
            f32 base = gStreamPlayer->mField18;
            f32 volume = gMusicFadeStep + base;
            streamPlayerSetStereoBVolume(gStreamPlayer, volume * gMusicVolumeBlend);
            gMusicFadeFrames--;
        }
        gAmbienceVolumeBlend = gAmbienceVolumeBlend + 0.1f * (ambience - gAmbienceVolumeBlend);
        if (gAmbienceFadeFrames) {
            f32 ambienceBase = gStreamPlayer->mAmbienceVolume;
            f32 ambienceVolume = gAmbienceFadeStep + ambienceBase;
            streamPlayerSetStereoAVolume(gStreamPlayer, ambienceVolume * gAmbienceVolumeBlend);
            gAmbienceFadeFrames--;
        }
    }
}

// the larger of two floats, taken by reference
static inline f32 maxOfRef(const f32& a, const f32& b) {
    f32 d = a - b;
    return d >= 0.0f ? a : b;
}

extern "C" void streamPlayerStartVolumeFade(f32 volume, f32 seconds) {
    f32 current = 0.0f;
    if (gStreamPlayer) {
        current = gStreamPlayer->mField18;
    }
    f32 diff = volume - current;
    f32 time = maxOfRef(gFrameTime, seconds);
    gMusicFadeStep = diff * gFrameTime / time;
    gMusicFadeFrames = (u32)(time / gFrameTime);
    gMusicFadeTarget = volume;
}

// the rotation turned about the y axis by the angle (a product with (0, sin, 0, cos) of the half angle)
static inline void rotateY(sQuaternion* rotation, f32 angle) {
    sQuaternion q = *rotation;
    f32 c = (f32)cos(angle / 2.0f);
    f32 s = (f32)sin(angle / 2.0f);
    rotation->x = q.x * c - q.z * s;
    rotation->y = q.w * s + q.y * c;
    rotation->z = q.z * c + q.x * s;
    rotation->w = q.w * c - q.y * s;
}

extern "C" void driverTurnCloudLayers(cGameLoop* self) {
    cModelInstance* model = 0;
    if (gWorld->mpModel) {
        model = gWorld->mpModel->mpModel;
    }
    if (model) {
        u32 i;
        cModelNode* node = model->mpNode->mpChild;
        bool changed = false;
        for (i = 0; i < 8; i++) {
            // the eight rotate speeds are contiguous in cLevelSettings (0x40-0x5C)
            f32 speed = (&gLevelSettings->mCloudLayer1RotateSpeed)[(int)i];
            f32 scale = gFrameTime;
            f32 step = speed * scale;
            if (!node) {
                break;
            }
            if (step) {
                self->mCloudAngle[i] = wrapAngle(step + self->mCloudAngle[i]);
                node->mRotation = kQuaternionIdentity;
                rotateY(&node->mRotation, self->mCloudAngle[i]);
                changed = true;
            }
            node = node->mpNext;
        }
        if (changed) {
            model->placeJoints();
        }
    }
}

#if BUILD_VERSION >= BW2_EU
extern "C" void driverSetNextMode(cGameLoop* self, int mode, int pauseAudio) {
    self->mOverride = mode;
    gPauseAudioRequest = pauseAudio;
}
#else
extern "C" void driverSetNextMode(cGameLoop* self, int mode) {
    self->mOverride = mode;
}
#endif

extern "C" void driverLeaveMode(cGameLoop* self, int mode) {
    driverSetFrameRate((f32)gTargetFps);
    switch (mode) {
    case 3:
    case 4:
        soundResume();
        break;
    case 1:
    case 2:
    case 6:
    case 8:
    case 9:
        break;
    }
}

extern "C" void driverEnterMode(cGameLoop* self, int mode) {
    if (gGame.mbFrontend) {
        driverSetFrameRate((f32)gTargetFps);
    } else {
        driverSetFrameRate(0.5f * (f32)gTargetFps);
    }
    switch (mode) {
    case 0:
        gSoundGamePaused = 0;
        break;
    case 3:
    case 4:
        controlsStopRumble(gPlayerViews[0], 0xFF);
        soundPause();
        gSoundGamePaused = 1;
        break;
    case 1:
    case 2:
    case 6:
        for (u32 i = 0; i < gNumLocalViews; i++) {
            if (gLocalCameras[i]) {
                cameraSetTypeIfAllowed(gLocalCameras[i], 4);
            }
        }
        break;
    case 8:
    case 9:
        self->mRunning = 1;
        break;
    }
}

extern "C" void driverSetFrameRate(f32 rate) {
    f32 frame;
    f32 fps;
    f32 unit;
    f32 retraces;
    gFrameRate = rate;
    fps = gFrameRate;
    frame = 1.0f / fps;
    gFrameTime = frame;
    gFrameRateScale = fps / 60.0f;
    gGravityStep = gGravity * frame;
    unit = gVideoFrameSeconds;
    retraces = frame / unit;
    videoSetRetracesPerFrame((int)(f32)ceil(retraces));
}

extern "C" int gameIsPaused() {
    int paused = 0;
    if (gGamePaused || (!gGame.mIsNetworkGame && gHomeMenuUp)) {
        paused = 1;
    }
    return paused;
}

// (vtable slot 5 of cCheatCodeReaderBase)
void cCheatCodeReaderBase::updateFreeCamera() {
}
