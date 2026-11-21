// The player HUD: cHUD (the reflected class, its components and their message queue entry points) and the base of the HUD
// components (cHUDComponent), with the static initialiser that registers the class.
#include "game/net/cHUDComponent.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSizeClassPool.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/cHUDCursor.h"
#include "game/cHUDPopupBox.h"
#include "game/cHUDCapturePointList.h"
#include "game/cHUDVoiceMessageBox.h"
#include "game/cHUDSkipPrompt.h"
#include "game/cHUDModalList.h"
#include "game/cHUDPauseMenu.h"
#include "game/cHUDRadar.h"
#include "game/cHUDUnitMarkerManager.h"
#include "game/cHUDTimer.h"
#include "game/net/cHUDInteractionPrompt.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cGame.h"
#include "game/cWorldRenderer.h"
#include "game/cCheatCodeReaderBase.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/cLevelSettings.h"
#include "game/cHUDVariables.h"
#include "game/cHUDSoundBlock.h"
#include "game/cHUDTutorial.h"
#include "game/cPanelSprites.h"
#include "game/cCamera.h"
#include "game/findObject.h"
#include "game/sU8Color.h"
#include "game/cStartupScreen.h"
#include "game/msl_math_calls.h"
#include "game/startup_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cPlayerAim.h"
#include "game/hudTargetMarker.h"
#include "game/cShoreGrids.h"
#include "game/cHUDUnitMarkerGroup.h"
#include "game/engineConstants.h"

class cViewer;

extern "C" {
cHUDPauseMenu* __ct__13cHUDPauseMenuFP4cHUDi(void* self, cHUD* hud, cHUDVariables* variables);   // constructor of cHUDPauseMenu
cHUDRadar* __ct__9cHUDRadarFP4cHUDP13cHUDVariables(void* self, cHUD* hud, cHUDVariables* variables);   // constructor of cHUDRadar
void* __ct__12cHUDReticuleFP4cHUD(void* self, cHUD* hud);                       // constructor of the component of mpReticule
cHUDCapturePointList* __ct__20cHUDCapturePointListFP4cHUDP13cHUDVariables(void* self, cHUD* hud, cHUDVariables* variables);   // constructor of cHUDCapturePointList
cHUDPopupBox* __ct__12cHUDPopupBoxFP4cHUDi(void* self, cHUD* hud, sHUDMenu* menu);   // constructor of cHUDPopupBox
void drawLine__12cHUDReticuleFv(void* object);
void setTarget__12cHUDReticuleFP10cOrderUnitl(void* object);
void setLockTarget__12cHUDReticuleFP10cOrderUnitl(void* object);
void reticuleSetStateOverride(void* object);
void setHidden__12cHUDReticuleFi(void* object);
void capturePanelOnPointEvent(cHUDCapturePointList* object);
}

extern cMemTag gLevelTag;
extern cObjectId gCurrentCameraIds;
extern const sVec2 kVec2Zero;
extern f32 gFrameTime;
extern f32 gGameTime;
extern u32 gNumLocalViews;
extern cViewer* gLocalViews[];
extern cStreamedAudioPlayerBase* gAudioPlayer;
extern cSizeClassPool gHUDPool;

// the four players' HUDs, by cHUD::mHUDNumber
extern cHUD* gHUDByPlayer[4];

// cMath helpers (difference form, as in cCameraFade): ClampInl takes the upper bound first, then the lower
static inline f32 clampf(f32 x, f32 lo, f32 hi) {
    if (hi - x < 0.0f) x = hi;
    if (x - lo < 0.0f) x = lo;
    return x;
}

static inline f32 Max(f32 a, f32 b) {
    return (a - b) >= 0.0f ? a : b;
}

// The player objects behind are the controllers cPlayerController
static inline cPlayerController* controllerOf(int index) {
    return reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayer[index]);
}

// cHUD::mpMenu is the partial view sHUDMenu of the menu component
static inline cHUDPauseMenu* menuOf(cHUD* hud) {
    return reinterpret_cast<cHUDPauseMenu*>(hud->mpMenu);
}

static inline void* operator new(unsigned long size, cSizeClassPool& pool) {
    return pool.alloc(size);
}

REFLECT_REGISTER_PROPERTY(cHUD)

REFLECT_SAVE(cHUD)

REFLECT_CREATE(cHUD)

REFLECT_ISKINDOF(cHUD, cEntity)

// resolve before getClass / getClassName
REFLECT_RESOLVE(cHUD, cEntity)

REFLECT_GET_CLASS(cHUD)

REFLECT_PROPERTIES(cHUD, cEntity)

extern "C" void hudTableClear() {
    gHUDByPlayer[0] = 0;
    gHUDByPlayer[1] = 0;
    gHUDByPlayer[2] = 0;
    gHUDByPlayer[3] = 0;
}

cHUD::cHUD() {
    mpPanel = 0;
    mpEntity = 0;
    mpCursor = 0;
    mpMenu = 0;
    mpMessageBox = 0;
    mpMapView = 0;
    mpReticule = 0;
    mPanelSprites = 0;
    mVariables = 0;
    mSoundBlock = 0;
    mpTutorial = 0;
    mpTimer = 0;
    mpController = 0;
    mpSkipPrompt = 0;
    mpTargetPrompt = 0;
    mpOwnUnit = 0;
    mbComponentsVisible = 1;
    mHUDNumber = 0;
    mbPlayerAttached = 0;
    mMultiplePlayerArmies = 0;
    mRenderOptional = 0;
    mNotSpeechVolumeModifier = 1.0f;
    mVOMusicDuckerControl = 0.75f;
    hudClearMissileLaunchFlash(this);
    hudClearMissileGoneFlash(this);
    hudClearGuidedHitFlash(this);
    clearComponents();
}

cHUD::~cHUD() {
    gHUDPool.deleteAll();
    cHUDUnitMarkerManager::destroy();
    delete mVariables;
    mpPanel = 0;
    mpEntity = 0;
    mpCursor = 0;
    mpMenu = 0;
    mpMessageBox = 0;
    mpMapView = 0;
    mpReticule = 0;
    mPanelSprites = 0;
    mVariables = 0;
    mSoundBlock = 0;
    mpTutorial = 0;
    mpTimer = 0;
    mpTargetPrompt = 0;
    mpOwnUnit = 0;
    for (int i = 0; i < 4; i++) {
        if (gHUDByPlayer[i] == this) {
            gHUDByPlayer[i] = 0;
        }
    }
    releaseComponents();
    clearComponents();
}

void cHUD::clearComponents() {
    for (int i = 0; i < 13; i++) {
        mpComponents[i] = 0;
    }
}

void cHUD::releaseComponents() {
    for (u32 i = 0; i < 13; i++) {
        if (mpComponents[i]) {
            mpComponents[i]->releaseTargets();
        }
    }
}

void cHUDComponent::releaseTargets() {
}

int cHUD::getPool() {
    return 1;
}

void cHUD::endCreate() {
}

// when the level settings hold this HUD, makes its components (a HUD they do not hold is deleted)
void cHUD::onLevelLoaded() {
    bool registered = false;
    if (gLevelSettings->gameHUDs[0] == this) {
        registered = true;
    } else if (gLevelSettings->gameHUDs[1] == this) {
        registered = true;
    } else if (gLevelSettings->gameHUDs[2] == this) {
        registered = true;
    } else if (gLevelSettings->gameHUDs[3] == this) {
        registered = true;
    }
    if (registered) {
        if (mVariables == 0) {
            mVariables = new (gLevelTag, 1) cHUDVariables;
        }
        cHUDUnitMarkerManager::create();
        mVariables->mpHud = this;
        hudVariablesShiftPositionsX(mVariables);

        mpPanel = new (gHUDPool) cHUDMessageBox(this, mVariables);
        mpComponents[2] = mpPanel;

        mpEntity = new (gHUDPool) cHUDUnitSelector(this, mVariables);
        mpComponents[6] = mpEntity;

        mpCursor = new (gHUDPool) cHUDCursor(this, mVariables);
        mpComponents[4] = mpCursor;

        cHUDPauseMenu* menu = static_cast<cHUDPauseMenu*>(operator new(0xC8, gHUDPool));
        if (menu) {
            menu = __ct__13cHUDPauseMenuFP4cHUDi(menu, this, mVariables);
        }
        mpMenu = reinterpret_cast<sHUDMenu*>(menu);
        mpComponents[1] = menu;

        mpMessageBox = new (gHUDPool) cHUDVoiceMessageBox(this);
        mpComponents[7] = mpMessageBox;

        cHUDRadar* map = static_cast<cHUDRadar*>(operator new(0x204, gHUDPool));
        if (map) {
            map = __ct__9cHUDRadarFP4cHUDP13cHUDVariables(map, this, mVariables);
        }
        mpMapView = map;
        mpComponents[5] = map;

        void* object5C = operator new(0x1FC, gHUDPool);
        if (object5C) {
            object5C = __ct__12cHUDReticuleFP4cHUD(object5C, this);
        }
        mpReticule = object5C;
        mpComponents[12] = static_cast<cHUDComponent*>(object5C);

        mpTimer = new (gHUDPool) cHUDTimer(this, mVariables);
        mpComponents[3] = mpTimer;

        cHUDCapturePointList* object70 = static_cast<cHUDCapturePointList*>(operator new(0x1F4, gHUDPool));
        if (object70) {
            object70 = __ct__20cHUDCapturePointListFP4cHUDP13cHUDVariables(object70, this, mVariables);
        }
        mpCapturePointList = object70;
        mpComponents[8] = object70;

        cHUDPopupBox* object74 = static_cast<cHUDPopupBox*>(operator new(0x80, gHUDPool));
        if (object74) {
            object74 = __ct__12cHUDPopupBoxFP4cHUDi(object74, this, mpMenu);
        }
        mpPopupBox = object74;
        mpComponents[9] = object74;

        mpModalList = new (gHUDPool) cHUDModalList(this, (int)mpMenu);
        mpComponents[10] = mpModalList;

        mpSkipPrompt = new (gHUDPool) cHUDSkipPrompt(this, mVariables);
        mpComponents[0] = mpSkipPrompt;

        mpTargetPrompt = new (gHUDPool) cHUDInteractionPrompt(this, mVariables);
        mpComponents[11] = mpTargetPrompt;

        radarListCreate();
        hudSetMapPageSprite(this, gLevelSettings->mpMapSpriteTL, 0, 0);
        hudSetMapPageSprite(this, gLevelSettings->mpMapSpriteTR, 0, 1);
        hudSetMapPageSprite(this, gLevelSettings->mpMapSpriteTR, 1, 0);
        hudSetMapPageSprite(this, gLevelSettings->mpMapSpriteBL, 1, 1);
        gHUDByPlayer[mHUDNumber] = this;
        attachPlayer();
        gAudioPlayer->setVolume(mNotSpeechVolumeModifier);
    } else {
        delete this;
    }
}

// cStreamedAudioPlayerBase::setVolume
extern "C" void setVolume__24cStreamedAudioPlayerBaseFf() {
}

extern "C" void hudOnLevelStart() {
}

// takes the controller of this HUD's player
void cHUD::attachPlayer() {
    if (mHUDNumber < gPlayerControllers->mCount) {
        cPlayerController* controller = controllerOf(gGame.mIsNetworkGame ? 0 : mHUDNumber);
        if (controller) {
            controllerAttachHUD(controller, this);
            mpController = controller;
            mbPlayerAttached = 1;
        }
    }
}

// runs the components of the player's view
void cHUD::update() {
    if (mbPlayerAttached) {
        mpOwnUnit = controllerOf(gGame.mIsNetworkGame ? 0 : mHUDNumber)->mpOwnUnit;
        cViewer* view = (u32)mHUDNumber < gNumLocalViews ? gLocalViews[mHUDNumber] : 0;
        if (view) {
            viewUpdateMatrices(view);
        }
        for (u32 i = 0; i < 13; i++) {
            cHUDComponent* component = mpComponents[i];
            if (component) {
                if ((component->mbRequiresOwnUnit && mpOwnUnit) || !component->mbRequiresOwnUnit) {
                    component->step();
                }
            }
        }
        if (mpTutorial) {
            tutorialUpdate(mpTutorial);
        }
        mpCapturePointList->mShown = 1;
        guiUpdatePointer();
        markerBlinkUpdate();
    }
}

// draws the components
void cHUD::render() {
    if (mbPlayerAttached) {
        if (cCheatCodeReaderBase::sInstance->isHudHidden() == 0) {
            if (mbComponentsVisible) {
                drawLine__12cHUDReticuleFv(mpReticule);
            } else if (gLevelSettings->mLevelType == eMultiplayerCoop) {
                bool ready = true;
                if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
                    ready = false;
                }
                if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
                    ready = false;
                }
                if (!ready && menuOf(this)->mFrameState == 0) {
                    hudDrawPlayerPanel();
                }
            }
            for (u32 i = 0; i < 13; i++) {
                cHUDComponent* component = mpComponents[i];
                if (component && component->mbRenderEnabled) {
                    if ((component->mbRequiresOwnUnit && mpOwnUnit) || !component->mbRequiresOwnUnit) {
                        component->render();
                    }
                }
            }
            if (mpTutorial) {
                cHUDPauseMenu* menu = menuOf(this);
                if (menu->mFrameState == 0 || menu->mBlank) {
                    tutorialRender(mpTutorial);
                }
            }
            if (mpPanel && mpTargetPrompt && menuOf(this)->mBlank) {
                mpPanel->render();
                mpTargetPrompt->render();
            }
        } else if (mpComponents[1]) {
            mpComponents[1]->render();
        }
    }
}

extern "C" void hudUpdateLocalViews() {
    for (u32 i = 0; i < 4; i++) {
        if ((i < gNumLocalViews ? gLocalViews[i] : 0) && gHUDByPlayer[i]) {
            gHUDByPlayer[i]->update();
        }
    }
}

extern "C" void hudPostPhoneMessage(cHUD* hud, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter,
                            bool b, int c) {
    if (hud->mpPanel) {
        hudMessageBoxPostTimedMessage(hud->mpPanel, text, text2, subject, style, a, tenths, emitter, b, c);
    }
}

extern "C" void hudMenuForwardMessagePage(cHUD* hud, u16 text, u32 style, void* emitter, int a) {
    if (hud->mpMenu) {
        menuForwardToMessagePage(menuOf(hud), text, style, emitter, a);
    }
}

extern "C" void hudPostPauseMessage(cHUD* hud, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, int b) {
    if (hud->mpPanel) {
        hudMessageBoxPostPauseMessage(hud->mpPanel, text, text2, subject, style, a, tenths, b, 0);
    }
}

extern "C" void hudPostTriggerMessage(cHUD* hud, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter) {
    if (hud->mpPanel) {
        hudMessageBoxPostMessage(hud->mpPanel, text, text2, subject, style, a, tenths, emitter, 0);
    }
}

extern "C" void hudAddRadarEdgeObject(cHUD* hud, cObjectId object, const sU8Color& colour, int a) {
    if (hud->mpMapView) {
        hudSetObjectColour(hud->mpMapView, &object, &colour, a);
    }
}

extern "C" void hudRemoveRadarEdgeObject(cHUD* hud, cObjectId object) {
    if (hud->mpMapView) {
        cObjectId copy = object;                        // the callee takes the id by value
        hudRemoveObjectColour(hud->mpMapView, &copy);
    }
}

extern "C" void hudClearMessageQueue(cHUD* hud) {
    if (hud->mpPanel) {
        hudMessageBoxForgetQueued(hud->mpPanel);
    }
}

extern "C" bool hudIsMapMenuOpen(cHUD* hud) {
    cHUDPauseMenu* menu = menuOf(hud);
    if (menu) {
        bool open = false;
        if (menu->mFrameState && menu->mbOpenedOnMap) {
            open = true;
        }
        return open;
    }
    return false;
}

extern "C" bool hudIsPauseFrameActive(cHUD* hud) {
    cHUDPauseMenu* menu = menuOf(hud);
    if (menu) {
        return menu->mFrameState != 0;
    }
    return false;
}

extern "C" u8 hudIsListComponentActive(cHUD* hud) {
    if (hud->mpPopupBox) {
        return hud->mpPopupBox->mbActive;
    }
    return 0;
}

extern "C" void hudReticuleSetTarget(cHUD* hud) {
    if (hud->mpReticule) {
        setTarget__12cHUDReticuleFP10cOrderUnitl(hud->mpReticule);
    }
}

extern "C" void hudReticuleSetLockTarget(cHUD* hud) {
    if (hud->mpReticule) {
        setLockTarget__12cHUDReticuleFP10cOrderUnitl(hud->mpReticule);
    }
}

extern "C" void hudReticuleSetStateOverride(cHUD* hud) {
    if (hud->mpReticule) {
        reticuleSetStateOverride(hud->mpReticule);
    }
}

extern "C" void hudSetMissileWarningFraction(cHUD* hud, f32 value) {
    hud->mMissileWarningFraction = value;
}

extern "C" void hudStartMissileLaunchFlash(cHUD* hud, u8 a, u8 b) {
    hud->mMissileLaunchKind = a;
    hud->mMissileLaunchDodge = b;
    hud->mMissileLaunchFlashTime = gGameTime;
}

extern "C" void hudStartMissileGoneFlash(cHUD* hud, u8 a, f32 value) {
    if (hud->mMissileGoneFlashTime == 0.0f) {
        hud->mbMissileGoneLocked = a;
        hud->mMissileGoneWarningFraction = value;
        hud->mMissileGoneFlashTime = gGameTime;
    }
}

extern "C" void hudStartGuidedHitFlash(cHUD* hud, u8 a) {
    if (hud->mGuidedHitFlashTime == 0.0f) {
        hud->mbGuidedHitTorpedo = a;
        hud->mGuidedHitFlashTime = gGameTime;
    }
}

extern "C" f32 hudGetMissileWarningFraction(cHUD* hud) {
    return hud->mMissileWarningFraction;
}

extern "C" f32 hudGetMissileLaunchFlash(cHUD* hud, u8* a, u8* b) {
    *a = hud->mMissileLaunchKind;
    *b = hud->mMissileLaunchDodge;
    return hud->mMissileLaunchFlashTime;
}

extern "C" f32 hudGetMissileGoneFlash(cHUD* hud, u8* a, f32* b) {
    *a = hud->mbMissileGoneLocked;
    *b = hud->mMissileGoneWarningFraction;
    return hud->mMissileGoneFlashTime;
}

extern "C" f32 hudGetGuidedHitFlash(cHUD* hud, u8* a) {
    *a = hud->mbGuidedHitTorpedo;
    return hud->mGuidedHitFlashTime;
}

extern "C" void hudClearMissileLaunchFlash(cHUD* hud) {
    hud->mMissileLaunchDodge = 0;
    hud->mMissileLaunchFlashTime = 0.0f;
    hud->mMissileLaunchKind = 0;
}

extern "C" void hudClearMissileGoneFlash(cHUD* hud) {
    hud->mbMissileGoneLocked = 0;
    hud->mMissileGoneFlashTime = 0.0f;
    hud->mMissileGoneWarningFraction = 2.0f;
}

extern "C" void hudClearGuidedHitFlash(cHUD* hud) {
    hud->mbGuidedHitTorpedo = 0;
    hud->mGuidedHitFlashTime = 0.0f;
}

extern "C" void hudReticuleSetLocked() {
}

extern "C" void hudReticuleHide(cHUD* hud) {
    if (hud->mpReticule) {
        setHidden__12cHUDReticuleFi(hud->mpReticule);
    }
}

cSprite* cHUD::getWidget(int id) {
    int mapped = remapWidgetId(id);
    if (mPanelSprites) {
        return mPanelSprites->spriteOrDefault(mapped);
    }
    return 0;
}

// the widgets of the army's variant follow the base ids
int cHUD::remapWidgetId(int id) {
    if (id == 3 || id == 0x42 || id == 0x4D || id == 0x54 || id == 0xC0) {
        if (mpOwnUnit) {
            int army = mpOwnUnit->mArmy;
            if (army == 6) {
                army = army - 1;
            }
            id = id + army + 1;
        }
    }
    return id;
}

extern "C" u8 hudGetMessageBoxFlag(int player) {
    cHUD* hud = gHUDByPlayer[player];
    if (hud && hud->mpPanel) {
        return hud->mpPanel->mbMessageActive;
    }
    return 0;
}

extern "C" bool hudIsMessageBoxActive(int player) {
    cHUD* hud = gHUDByPlayer[player];
    if (hud && hud->mpPanel) {
        return hud->mpPanel->mState != 0;
    }
    return false;
}

// the HUD of a player, 0 past the end
extern "C" cHUD* hudGetByPlayerIndex(int player) {
    if (player >= 4) {
        return 0;
    }
    return gHUDByPlayer[player];
}

extern "C" u8 hudGetMessageBoxEntryCount(cHUD* hud) {
    if (hud->mpPanel) {
        return hud->mpPanel->mEntryCount;
    }
    return 0;
}

extern "C" void hudSetMapPageSprite(cHUD* hud, cSprite* sprite, int a, int b) {
    if (hud->mpMenu) {
        menuForwardToMapPage(menuOf(hud), (int)sprite, a, b);
    }
}

extern "C" void hudSetMapZoom(cHUD* hud, f32 zoom) {
    if (hud->mpMenu) {
        pauseMenuSetMapZoomFromLevel(menuOf(hud));
    }
}

cHUDUnitSelector* cHUD::getUnitSelector() {
    return mpEntity;
}

extern "C" cHUDRadar* hudGetMapView(cHUD* hud) {
    return hud->mpMapView;
}

extern "C" cHUDCursor* hudGetCursor(cHUD* hud) {
    return hud->mpCursor;
}

extern "C" void hudSetComponentsRenderEnabled(cHUD* hud, int visible, int only) {
    hud->mbComponentsVisible = visible;
    hudSetValueOfAllComponents(hud, visible);
    if (only > -1) {
        hudSetComponentRenderEnabled(hud, only, true);
        if (only == 2) {
            hudSetComponentRenderEnabled(hud, 0, true);
        }
    }
}

extern "C" void hudSetTutorial(cHUD* hud, cHUDTutorial* tutorial) {
    hud->mpTutorial = tutorial;
    tutorial->mVariables = hud->mVariables;
}

extern "C" void hudSetTutorialItemSolid(cHUD* hud, int item, bool solid) {
    if (item >= 0x22) {
        return;
    }
    if (item < 0x11) {
        return;
    }
    if (hud->mpTutorial) {
        tutorialSetItemSolid(hud->mpTutorial, item, solid);
    }
}

extern "C" void hudSetItemState(cHUD* hud, int item, int state, f32 value, f32 x, f32 y, f32 scale) {
    switch (item) {
    case 3:
        hud->mpComponents[4]->startFade(state, value, 0);
        break;
    case 4:
        hud->mpComponents[5]->startFade(state, value, 0);
        break;
    case 5:
        hud->mpComponents[6]->startFade(state, value, 0);
        break;
    case 12:
        hud->mpComponents[12]->startFade(state, value, 0);
        break;
    case 14:
        hud->mpComponents[12]->startFade(state, value, 0);
        break;
    case 16:
        hudEntitySetList3Mode(hud->mpEntity, value, state, 0);
        break;
    case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29:
    case 30: case 31: case 32: case 33:
        if (hud->mpTutorial) {
            tutorialSetItemState(hud->mpTutorial, item, state, value, x, y, scale);
        }
        break;
    }
}

extern "C" int hudGetItemState(cHUD* hud, int item) {
    switch (item) {
    case 3:
        return hud->mpComponents[4]->mMode;
    case 4:
        return hud->mpComponents[5]->mMode;
    case 5:
        return hud->mpComponents[6]->mMode;
    case 12:
        return hud->mpComponents[12]->mMode;
    case 14:
        return hud->mpComponents[12]->mMode;
    case 16:
        return hudEntityGetList3Mode(hud->mpEntity);
    case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29:
    case 30: case 31: case 32: case 33:
        if (hud->mpTutorial) {
            return tutorialGetItemState(hud->mpTutorial, item);
        }
        break;
    }
    return 1;
}

cHUDComponent::cHUDComponent() : mbRequiresOwnUnit(1), mpHUD(0), mPosA(kVec2Zero) {
    mAlphaScale = 1.0f;
    mTimeLeft = 0.0f;
    mDuration = 0.0f;
    mMode = 0;
    mbPulseSine = 0;
    mbPulseForever = 0;
    mbRenderEnabled = 1;
    mPosB.y = 0.0f;
    mPosB.x = 0.0f;
}

void cHUDComponent::advanceTime() {
    f32 frame = gFrameTime;
    mTimeLeft -= frame;
    if (mbPulseForever) {
        mTimeLeft = 0.5f;
    } else {
        mTimeLeft = maxByDifference(mTimeLeft, 0.0f);
    }
}

void cHUDComponent::step() {
    advanceTime();
    switch (mMode) {
    case 0:
        fadeIn();
        break;
    case 1:
        fadeOut();
        break;
    case 2:
        pulse();
        break;
    default:
        fadeIn();
        break;
    }
    update();
}

// the item's fade rises from 0 to 1 (it scales the item's alpha)
void cHUDComponent::fadeIn() {
    f32 fraction;
    if (mDuration == 0.0f) {
        fraction = 1.0f;
    } else {
        fraction = 1.0f - mTimeLeft / mDuration;
    }
    setAlphaScale(clampByOd(fraction, 0.0f, 1.0f));
}

void cHUDComponent::setAlphaScale(f32 value) {
    mAlphaScale = value;
}

// the item's fade falls from 1 to 0
void cHUDComponent::fadeOut() {
    f32 fraction;
    if (mDuration == 0.0f) {
        fraction = 0.0f;
    } else {
        fraction = mTimeLeft / mDuration;
    }
    setAlphaScale(clampByOd(fraction, 0.0f, 1.0f));
}

void cHUDComponent::pulse() {
    f32 phase = mTimeLeft / 0.5f;
    f32 fraction = phase - (f32)(int)phase;
    if (mbPulseSine) {
        setAlphaScale((f32)sin(3.1415927f * fraction));
    } else {
        setAlphaScale((f32)cos(3.1415927f * fraction));
    }
}

void cHUDComponent::startFade(int mode, f32 time, u8 reset) {
    int previous = mMode;
    if (mode == previous) {
        return;
    }
    mMode = mode;
    mDuration = time;
    if (mode == 0) {
        mTimeLeft = time;
    } else if (mode == 1) {
        mTimeLeft = time;
    } else if (mode == 2) {
        if (time <= 0.0f) {
            mTimeLeft = 0.5f;
            mbPulseForever = mbPulseForever == 0;
        } else {
            mTimeLeft = time;
            mbPulseForever = 0;
        }
        if (previous == 1) {
            mbPulseSine = 1;
        } else if (previous == 0) {
            mbPulseSine = 0;
        }
    } else {
        mTimeLeft = 0.0f;
    }
    if (reset) {
        mTimeLeft = 0.0f;
        mDuration = 0.0f;
    }
}

extern "C" int hudPlaySoundAtCamera(cHUD* hud, int id, int a, int b) {
    cHUDSoundBlock* block = hud->mSoundBlock;
    if (block) {
        cObjectId cameraId = gCurrentCameraIds;
        cWorldObject* camera = static_cast<cWorldObject*>(findObject(cameraId));
        if (camera) {
            return soundBlockPlaySound(block, id, &camera->mPosition, a, b);
        }
    }
    return 0;
}

extern "C" void hudSetStateOfMultiCountWidgets(cHUD* hud, cUnit* unit) {
    if (unit) {
        if (hud->mpEntity) {
            hudEntitySetStateOfMultiCountWidgets(hud->mpEntity, unit);
        }
        hudPlaySoundAtCamera(controllerOf(0)->mpHUD, 0x25, 0, 0);
    }
}

extern "C" void hudSetStateOfWidgetsOfUnitGroup(cHUD* hud, cUnit* unit) {
    if (hud->mpEntity) {
        if (unit) {
            hudEntitySetStateOfWidgetsOfUnitGroup(hud->mpEntity, unit);
        }
    }
}

extern "C" int hudIsAnyMenuOpen() {
    for (int i = 0; i < 4; i++) {
        if (gHUDByPlayer[i] && gHUDByPlayer[i]->mpMenu->mOpen) {
            return 1;
        }
    }
    return 0;
}

extern "C" void hudCapturePanelOnPointEvent(cHUD* hud) {
    if (hud->mpCapturePointList) {
        capturePanelOnPointEvent(hud->mpCapturePointList);
    }
}

extern "C" u8 hudIsSelectionActive(cHUD* hud) {
    return hud->mpEntity->mActive;
}

extern "C" void hudActivateSelection(cHUD* hud) {
    hudSetSelectionActive(hud->mpEntity, 1);
}

extern "C" void hudDeactivateSelection(cHUD* hud) {
    hudSetSelectionActive(hud->mpEntity, 0);
}

extern "C" void hudResetSelectionTimer(cHUD* hud) {
    hudEntityResetTimerFromConfig(hud->mpEntity);
}

extern "C" void hudSetCommandIssued(cHUD* hud) {
    hud->mpEntity->mbCommandIssued = 1;
}

extern "C" void hudSkipPromptSetShowSkip(cHUD* hud, u32 value) {
    cHUDSkipPrompt* prompt = hud->mpSkipPrompt;
    if (prompt->mShowSkip != value) {
        prompt->mShowSkip = value;
        prompt->mFade = 0.0f;
    }
}

extern "C" void hudSkipPromptSetShowSent(cHUD* hud, u32 value) {
    cHUDSkipPrompt* prompt = hud->mpSkipPrompt;
    if (prompt->mShowSent != value) {
        prompt->mShowSent = value;
        prompt->mFade = 0.0f;
    }
}

extern "C" void hudSkipPromptSetShowCursor(cHUD* hud, u32 value) {
    cHUDSkipPrompt* prompt = hud->mpSkipPrompt;
    if (prompt->mShowCursor != value) {
        prompt->mShowCursor = value;
        prompt->mFade = 0.0f;
    }
}

extern "C" int hudSkipPromptGetShowCursor(cHUD* hud) {
    return hud->mpSkipPrompt->mShowCursor;
}

extern "C" u8 hudIsListComponentActiveNoCheck(cHUD* hud) {
    return hud->mpPopupBox->mbActive;
}

extern "C" void hudRenderMapToTarget(cHUD* hud) {
    if (!hudIsAnyMenuOpen()) {
        hud->mpMapView->renderToTarget();
    } else {
        pauseMenuRenderMapToTarget(menuOf(hud));
    }
}

extern "C" void hudSetTargetPromptEnabled(cHUD* hud, u8 on) {
    hud->mpTargetPrompt->setEnabled(on);
}

extern "C" void hudSetTargetPromptMode(cHUD* hud, u32 action) {
    hud->mpTargetPrompt->mMode = action;
}

extern "C" void hudSetTargetPromptState(cHUD* hud, u32 state) {
    hud->mpTargetPrompt->mState = state;
}

extern "C" void hudSetTargetPromptPosition(cHUD* hud, f32 x, f32 y) {
    cHUDInteractionPrompt* prompt = hud->mpTargetPrompt;
    prompt->mPosX = x;
    prompt->mPosY = y;
}

extern "C" u32 hudGetMessageBoxEntryCountWithActive(cHUD* hud) {
    cHUDMessageBox* panel = hud->mpPanel;
    if (panel) {
        u32 count = panel->mEntryCount;
        if (panel->mState != 0) {
            count++;
        }
        return count;
    }
    return 0;
}

extern "C" void hudSetComponentRenderEnabled(cHUD* hud, int component, bool on) {
    hud->mpComponents[component]->mbRenderEnabled = on;
}

extern "C" void hudSetValueOfAllComponents(cHUD* hud, int value) {
    for (int i = 0; i < 13; i++) {
        hud->mpComponents[i]->mbRenderEnabled = value;
    }
}

extern "C" void hudSetTutorialBButtonState(cHUD* hud, bool on, sVec2 position) {
    cHUDTutorial* tutorial = hud->mpTutorial;
    if (tutorial) {
        sVec2 copy = position;
        tutorial->mBButtonPos.x = copy.x;
        tutorial->mBButtonPos.y = copy.y;
        tutorial->mbBButtonShown = on;
    }
}

extern "C" void hudActivateTutorialWarning(cHUD* hud, bool on) {
    if (hud->mpTutorial) {
        tutorialActivateWarning(hud->mpTutorial, on);
    }
}

extern "C" void hudSetupPauseTutorialStack(cHUD* hud, bool a, int b, bool c, const cObjectId* object) {
    cHUDTutorial* tutorial = hud->mpTutorial;
    if (tutorial) {
        tutorial->mbPauseStackShown = a;
        tutorial->mbShowUnitName = c;
        tutorial->mStackUnitId = *object;
        tutorial->mStackMode = b;
    }
}

extern "C" void hudRepositionSkirmishScoreBoxes(cHUD* hud, bool on) {
    if (hud->mpPanel) {
        hud->mpPanel->mbRepositionScoreBoxes = on;
    }
}

f32 cHUDComponent::getAlphaScale() {
    return mAlphaScale;
}

const sVec2* cHUDComponent::getShownPosition() {
    return &mPosB;
}

const sVec2* cHUDComponent::getTargetPosition() {
    return &mPosA;
}

// the static initialiser
// the enum of the HUD numbers (its values are the property mHUDNumber's)
// the same value as cHUDVoiceMessageBox's colour
static sScreenColour sHUDVoiceBoxColour(255, 255, 255, 128);
static cEnumDescriptor sHUDs("eHUDs",
    cEnumValue("PLAYER_ONE_HUD", 0) | cEnumValue("PLAYER_TWO_HUD", 1) | cEnumValue("PLAYER_THREE_HUD", 2)
    | cEnumValue("PLAYER_FOUR_HUD", 3));

REFLECT_STATICS(cHUD, cEntity, cHUD::create,
                cTypeLink("cPanelSprites") | cTypeLink("cUnit") | cTypeLink("cHUDVariables") | cTypeLink("cLevelSettings"))

REFLECT_REGISTRAR(cHUDRegistrar, sHUDRegistrar)

inline cHUDRegistrar::cHUDRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cHUD, "eHUDs", mHUDNumber, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUD, "cPanelSprites", mPanelSprites, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUD, "cHUDSoundBlock", mSoundBlock, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUD, "cHUDVariables", mVariables, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cHUD, "sFloat", mNotSpeechVolumeModifier, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cHUD, "sFloat", mVOMusicDuckerControl, 1, 4);
}

cHUD* gHUDByPlayer[4];
cSizeClassPool gHUDPool(&gLevelTag, 1);
