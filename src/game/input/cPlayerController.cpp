// The player's controller (cPlayerController) and its look areas (cRevConScrollRegionBase), with the static
// initialiser.
#include "game/version.h"
#include "game/net/cPlayerControllerBase.h"             // completed before cRevConScrollRegionBase
#include "game/cRevConScrollRegionBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSFloatPropertyDef.h"
#include "game/net/cPlayerController.h"
#include "game/cPlayerAim.h"
#include "game/cUnitGroupSelector.h"
#include "game/net/cSaveData.h"
#include "game/cProbeHit.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cHUDMap.h"
#include "game/camera_fade_calls.h"
#include "game/sprite_calls.h"
#include "game/cHUD.h"
#include "game/cSprite.h"
#include "game/sSpriteBasetype.h"
#include "game/net/cPlayerInput.h"
#include "game/net/relation_calls.h"
#include "game/sControlSlot.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/net/cCoopMarkers.h"
#include "game/cCutsceneSkip.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObject.h"
#include "game/cAirVehicle.h"
#include "game/cBuildingImp.h"
#include "game/net/cOrderUnit.h"
#include "game/sPlayerSettingsValues.h"
#include "game/fastSqrt.h"
#include "game/cSurfaceVehicle.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/kuju_ps.h"
#include "game/cObjectIdRef.h"
#include "game/cCamera.h"
#include "game/cProjectile.h"
#include "game/sProjectileBase.h"
#include "game/cMapZone.h"
#include "game/cCameraManager.h"
#include "game/cCharacterMovementController.h"
#include "game/cHUDUnitMarkerGroup.h"
#include "revolution/OS/OSTime.h"
#include "game/cAnimatedModel.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/findObject.h"
#include "game/cInteractionState.h"
#include "game/cUnit.h"
#include "game/cCharacter.h"
#include "game/cWorldObject.h"
#include "game/msl_math_calls.h"
#include "game/net/sVec2.h"
#include "game/sControllerStateSet.h"
#include "game/cLevelSettings.h"
#include "game/cSKUSpecificData.h"
#include "game/cUnitCarrier.h"
#include "game/cCapturePoint.h"
#include "game/cWaterVehicle.h"
#include "game/cObject.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cViewer.h"
#include "game/frame_time.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/cHardwarePad.h"
#include "game/cViewControls.h"
#include "game/cInputHelpers.h"
#include "game/cWeapon.h"
#include "game/cHUDPauseMenu.h"
#include "game/soundEngine.h"
#include "game/engineConstants.h"
#include "game/cSceneRenderer.h"
#include "game/cShoreGrids.h"

extern "C" s64 OSGetTime();

// a short string that only another file's data table uses
char gBindingHighWideRangeTo[] = "Bp";

// static initialiser
REFLECT_STATICS(cRevConScrollRegionBase, cBase, cRevConScrollRegionBase::create, cTypeLink(0))

#define SCROLL_REGION_PROPERTY(Member) \
    REFLECT_PROPERTY(cSFloatPropertyDef, cRevConScrollRegionBase, "sFloat", Member, 1, 4)

REFLECT_REGISTRAR(cRevConScrollRegionBaseRegistrar, sRevConScrollRegionBaseRegistrar)

inline cRevConScrollRegionBaseRegistrar::cRevConScrollRegionBaseRegistrar() {
    SCROLL_REGION_PROPERTY(mLookAreaUpperTop);
    SCROLL_REGION_PROPERTY(mLookAreaLowerTop);
    SCROLL_REGION_PROPERTY(mLookAreaLowerBottom);
    SCROLL_REGION_PROPERTY(mLookAreaUpperBottom);
    SCROLL_REGION_PROPERTY(mLookAreaUpperLeft);
    SCROLL_REGION_PROPERTY(mLookAreaLowerLeft);
    SCROLL_REGION_PROPERTY(mLookAreaLowerRight);
    SCROLL_REGION_PROPERTY(mLookAreaUpperRight);
}

REFLECT_REGISTER_PROPERTY(cRevConScrollRegionBase)

REFLECT_SAVE(cRevConScrollRegionBase)

REFLECT_CREATE(cRevConScrollRegionBase)

REFLECT_ISKINDOF(cRevConScrollRegionBase, cBase)

REFLECT_RESOLVE(cRevConScrollRegionBase, cBase)

REFLECT_GET_CLASS(cRevConScrollRegionBase)

REFLECT_PROPERTIES(cRevConScrollRegionBase, cBase)

cRevConScrollRegionBase::cRevConScrollRegionBase() {
    mLookAreaUpperTop = 0.2f;
    mLookAreaLowerTop = 0.35f;
    mLookAreaLowerBottom = 0.65f;
    mLookAreaUpperBottom = 0.8f;
    mLookAreaUpperLeft = 0.2f;
    mLookAreaLowerLeft = 0.4f;
    mLookAreaLowerRight = 0.6f;
    mLookAreaUpperRight = 0.8f;
}

int cRevConScrollRegionBase::getPool() {
    return 0;
}

void cRevConScrollRegionBase::endCreate() {
}

void cRevConScrollRegionBase::onLevelLoaded() {
}

extern "C" void lookAreaFromRegion(sLookArea* area, const cRevConScrollRegionBase* region) {
    area->mUpperTop = region->mLookAreaUpperTop;
    area->mUpperBottom = region->mLookAreaUpperBottom;
    area->mUpperLeft = region->mLookAreaUpperLeft;
    area->mUpperRight = region->mLookAreaUpperRight;
    area->mLowerLeft = region->mLookAreaLowerLeft;
    area->mLowerRight = region->mLookAreaLowerRight;
    area->mLowerTop = region->mLookAreaLowerTop;
    area->mLowerBottom = region->mLookAreaLowerBottom;
}

// the aim part of a controller
static inline cPlayerAim* aimOf(cPlayerController* controller) {
    return controller->aim();
}

extern u8 gHomeMenuUp;                 // game_globals.h (its gDrawLayerCount clashes with sprite_calls.h's)
extern const f32 kNearlyOne;          // 0.95
extern u32 gFrameCounter;                // the frame counter
extern f32 kCameraSlideThreshold;                // the camera's mCameraSlide above it keeps the level pitch (cPadControlOrder)
extern u32 gGameFrame;                // cGameLoop's counter
struct sScriptPlayerController;
struct sHUDMenu;
extern u8 gMissionComplete;                 // the mission has ended
extern f32 gMotionButtonMinAccSpeed;
class cWeapon;

extern f32 gNoPauseTime;                                // the rumble start time (game_globals.h)

extern "C" {
// functions defined later in this file
void controllerSetOwnUnit(cPlayerController* self, cWorldObject* object);
void controllerSuppressFire(cPlayerController* self);
int OSDisableInterrupts();
int OSRestoreInterrupts(int enabled);
// other units'
s8 interactionHandleGroupSend(sInteraction* self);   // cInteractionState defines it with int (the callers test the low byte)
s8 interactionHandleGroupCall(sInteraction* self);   // the same
int canHover__21cAirVehicleControllerFv(sAirMovementControl* controller);   // cAirVehicleController::isGroundState
f32 unitGetSlopeAhead(cOrderUnit* unit);
void aimSetLocked(cPlayerAim* self, int lock);
void aimUpdateDecalAndReticule(cPlayerAim* self, int value);
void aimSelectLockTarget(cPlayerAim* self, cOrderUnit* object, tAimScore score);
int unitCanFireSelectedWeapon(cOrderUnit* unit);
void controllerDeselect(cPlayerController* self);
void hudStartMissileLaunchFlash(cHUD* hud, bool a, u8 b);       // cHUD types a as u8 (this caller passes the compare unmasked)
void hudStartMissileGoneFlash(cHUD* hud, BOOL a, f32 value);       // a word here: the lock is passed unmasked (the body only stores its low byte)
f32 gameGetTime();
int unitTransferPlayerById(cOrderUnit* unit, const cObjectId* id, int a, int b, int c);
void cameraStartStep(cCamera* camera, f32 scale, cWorldObject* target, int restart);
cOrderUnit* unitFindNearestTransferable(const sVector4* position, int army);
int hudIsSelectionActive(cHUD* hud);   // cHUD defines it with u8 (this caller tests the whole word)
   // cInteractionState types the flag as cOrderUnit*
int unitIsAimableByPlayer(cOrderUnit* unit, cPlayerController* controller, int flag);
}

// the cursor state reset() makes
static inline cUnitGroupSelector* cursorOf(cPlayerController* controller) {
    return reinterpret_cast<cUnitGroupSelector*>(controller->mpCursorState);
}

// the camera
static inline cCamera* cameraOf2(cPlayerController* controller) {
    return reinterpret_cast<cCamera*>(controller->mpCamera);
}

// the input of the controller at index (the float of the axis, 0 while its flag byte is set; unit_inlines.h)
static inline f32 inputOf(const cPlayerController* controller, int index) {
    if (controller->mAxisDisabled[index]) {
        return 0.0f;
    }
    return controller->mAxes[index].mValue;
}

// the camera, as a world object
static inline cOrderUnit* cameraOf(cPlayerController* controller) {
    return reinterpret_cast<cOrderUnit*>(controller->mpCamera);
}

// the item states ReadControllerState reads: a disabled item reads false (scriptBindings's itemState1 to 3)
static inline bool itemState1(const cPlayerController* controller, int item) {
    return controller->mItemDisabled[item] ? false : controller->mItemStates[item].mState1;
}

static inline bool itemState2(const cPlayerController* controller, int item) {
    return controller->mItemDisabled[item] ? false : controller->mItemStates[item].mState2;
}

static inline bool itemState3(const cPlayerController* controller, int item) {
    return controller->mItemDisabled[item] ? false : controller->mItemStates[item].mState3;
}

static inline bool itemState4(const cPlayerController* controller, int item) {
    return controller->mItemDisabled[item] ? false : controller->mItemStates[item].mState4;
}

static inline f32 maxDifference(f32 x, f32 lo) {
    return (x - lo) >= 0.0f ? x : lo;
}

// the base parts (the aim part, the interaction and the two after it) are built first, then the members
cPlayerController::cPlayerController(int player)
    : mpScreen(0),
      mbSideDodgeReady(1),
      mbTransferred(1),
      mAimPosition(gOrigin),
      mLastTransferTime(0.0f),
      mInvulnerableUntil(0.0f),
      mpCamera(0),
      mpOwnUnit(0),
      mbNoTransferPoint(0),
      mArmy(-1),
      mpCursorState(0),
      mIgnoreScript(true),
      mpReturnUnit(0),
      mMissileWarningTime(0.0f),
      mIncomingDistanceSq(1000000.0f),
      mIncomingId(gNoObject[0]) {
    mFlags178C = 0;
    mControlFlags = 0;
    mAxisCapState = 0;
    mHeldStickState = 0;
    mPlayerIndex = player;
    aimInitForPlayer(aimOf(this), this, player);
    interactionSetController(&interaction(), this);
    self200().mpController = this;
    controllerPortSetController(&port(), this);
    mAirVehicleInput.init(this);
    mpCursorState = 0;
    controllerSetOwnUnit(this, 0);
    mpCamera = 0;
    mpTransferPoint = 0;
    mTransferState = 0;
    mTransferDelay = 0.0f;
    mpHUD = 0;
    mbItem2DDoublePressed = 0;
    mCommandRepeatTimer = 0.2f;
    mTargetCommandRepeatTimer = 0.2f;
    mCursorCommandTimer = 0.2f;
    mTargetLostTime = 0.0f;
    mOutOfBoundsTime = 0.0f;
    mOutOfBoundsState = 0;
    mIncomingId = gNoObject[0];
    mbLookModifierHeld = 0;
    mbLookModifierPressed = 0;
    mbForceLookModifier = 0;
    mLookArea194C.mLookAreaUpperLeft = 0.2f;
    mLookArea194C.mLookAreaLowerLeft = 0.4f;
    mLookArea194C.mLookAreaLowerRight = 0.6f;
    mLookArea194C.mLookAreaUpperRight = 0.8f;
    mLookArea18E4.mLookAreaUpperLeft = 0.2f;
    mLookArea18E4.mLookAreaLowerLeft = 0.4f;
    mLookArea18E4.mLookAreaLowerRight = 0.6f;
    mLookArea18E4.mLookAreaUpperRight = 0.8f;
    mLookArea1918.mLookAreaUpperLeft = 0.2f;
    mLookArea1918.mLookAreaLowerLeft = 0.4f;
    mLookArea1918.mLookAreaLowerRight = 0.6f;
    mLookArea1918.mLookAreaUpperRight = 0.8f;
    mLookArea194C.mLookAreaUpperTop = 0.2f;
    mLookArea194C.mLookAreaLowerTop = 0.35f;
    mLookArea194C.mLookAreaLowerBottom = 0.65f;
    mLookArea194C.mLookAreaUpperBottom = 0.8f;
    mLookArea18E4.mLookAreaUpperTop = 0.0f;
    mLookArea18E4.mLookAreaLowerTop = 0.001f;
    mLookArea18E4.mLookAreaLowerBottom = 0.07f;
    mLookArea18E4.mLookAreaUpperBottom = 0.25f;
    mLookArea1918.mLookAreaUpperTop = 0.75f;
    mLookArea1918.mLookAreaLowerTop = 0.87f;
    mLookArea1918.mLookAreaLowerBottom = 0.9f;
    mLookArea1918.mLookAreaUpperBottom = 0.91f;
    mGateUpperTop = 0.0f;
    mGateLowerTop = 0.1f;
    mGateLowerBottom = 1.0f;
    mGateUpperBottom = 1.1f;
    mGateUpperLeft = 0.0f;
    mGateLowerLeft = 0.1f;
    mGateLowerRight = 0.9f;
    mGateUpperRight = 1.0f;
    mLookArea1980.mLookAreaUpperLeft = 0.2f;
    mLookArea1980.mLookAreaLowerLeft = 0.4f;
    mLookArea1980.mLookAreaLowerRight = 0.6f;
    mLookArea1980.mLookAreaUpperRight = 0.8f;
    mLookArea1980.mLookAreaUpperTop = 0.0f;
    mLookArea1980.mLookAreaLowerTop = 0.15f;
    mLookArea1980.mLookAreaLowerBottom = 0.85f;
    mLookArea1980.mLookAreaUpperBottom = 1.0f;
    lookAreaFromRegion(&mLookArea, &mLookArea194C);
    mbSelectionActive = 0;
    mActive = 0;
    mLookIdleTime = 0;
    mTransferHoldTime = 0.0f;
    mbTransferHoldPassed = 0;
    mpVoice1A0C = 0;
    mRumble = gSaveData.mOptions.mRumble;
    mbRumbleOn = 0;
    mVoiceVolume = 0.5f;
    mVoiceTime = 0.0f;
    mbVoicePlaying = 0;
    mCameraSlideTarget = 0.0f;
    mBoardPressTime = gGameTime;
}

// the base parts are destroyed after the body, last part first (flag 0: base subobjects)
cPlayerController::~cPlayerController() {
    if (mpCursorState) {
        reinterpret_cast<cUnitGroupSelector*>(mpCursorState)->shutdown();
        delete reinterpret_cast<cUnitGroupSelector*>(mpCursorState);
    }
}

extern "C" void controllerReset(cPlayerController* self) {
    aimReset(aimOf(self));
    interactionReset(&self->interaction());
    self->mFlags178C = 0;
    self->mbSideDodgeReady = 1;
    self->mControlFlags = 0;
    self->mAxisCapState = 0;
    self->mHeldStickState = 0;
    self->mPitchFollower.mSpeed = 0.0f;
    self->mPitchFollower.mLimit = 0.017453292f;
    self->mPitchFollower.mStepFraction = 0.1f;
    self->mPitchFollower.mWrapAngle = 0;
    self->mTurnFollower.mSpeed = 0.0f;
    self->mTurnFollower.mLimit = 0.017453292f;
    self->mTurnFollower.mStepFraction = 0.1f;
    self->mTurnFollower.mWrapAngle = 0;
    self->mAutoLevelState = 0;
    self->mAutoLevelDelay = 0;
    self->mLevelPitchFollower.mSpeed = 0.0f;
    self->mLevelPitchFollower.mLimit = 0.034906585f;
    self->mLevelPitchFollower.mStepFraction = 0.1f;
    self->mLevelPitchFollower.mWrapAngle = 1;
    controllerSuppressFire(self);
    self->mbBallisticWeapon = 0;
    self->mAimRangeScale = 1.1f;
    self->mpCursorState = reinterpret_cast<sCursorState*>(new (gResourceTag, 0) cUnitGroupSelector(self));
    self->mTransferUnitId = 0;
    self->mTransferSeat = 0;
    self->mbTargetInReach = 0;
    self->mbLookModifierOnly = 0;
    self->mbAimLocked = 0;
    self->mAimLockMode = 0;
    self->mbAimUnlockRequested = 0;
    self->mTransferMode = -1;
    int i;
    for (i = 0; i < CONTROLLER_ITEM_COUNT; i++) {
        self->mItemStateBits[i] = 0;
        self->mItemDoublePressTimer[i] = 0.0f;
        self->mItemHeldTime[i] = 0.0f;
        self->mItemLastHeldTime[i] = 0.0f;
        self->mbItemEverPressed[i] = 0;
        self->mItemDisabled[i] = 0;
    }
    for (i = 0; i < CONTROLLER_AXIS_COUNT; i++) {
        self->mAxes[i].mValue = 0.0f;
    }
    self->mpSprite1878 = 0;
    self->mOwnsSprite1878 = 0;
    self->mpSprite1880 = 0;
    self->mOwnsSprite1880 = 0;
    self->mTurnRamp = 1.0f;
    self->mLastPointer = kVec2Zero;
    s64 now = OSGetTime();
    self->mPointerInAreaTime = now;
    self->mPointerMoveTime = now;
    self->mPointerFrozenTime = now;
    self->mTransferHoldTime = 0.0f;
    self->mbTransferHoldPassed = 0;
    self->mbTransferred = 1;
}

// the sprite of the HUD widget's texture (a new one when there is none; returns whether it made one)
extern "C" int controllerMakeWidgetSprite(cPlayerController* self, int id, sSprite** out, s16* index) {
    cTexture* texture;
    int created = 0;
    sSprite* sprite = 0;
    s16 spriteIndex = -1;
    cSprite* widget = self->mpHUD->getWidget(id);
    if (widget) {
        texture = widget->mBase->texture;
        if (texture && !(sprite = static_cast<sSprite*>(spriteFindByTexture(texture)))) {
            void* memory = spriteFreelistTake(0x4C);
            if (memory) {
                memory = spriteConstructFromTexture(memory, texture);
            }
            sprite = static_cast<sSprite*>(memory);
            created = sprite != 0;
        }
        if (sprite) {
            spriteIndex = spriteToIndex(sprite);
            spriteSetKind(sprite, 0, 2);
            spriteSetKind(sprite, 1, 2);
            spriteSetLayerWrap(sprite, 0, 5);
            spriteSetLayerWrap(sprite, 1, 5);
        }
    }
    *out = sprite;
    *index = spriteIndex;
    return created;
}

extern "C" void controllerInitWidgetSprites(cPlayerController* self) {
    s16 first;
    s16 second;
    self->mpSprite1878 = 0;
    self->mOwnsSprite1878 = 0;
    first = -1;
    self->mpSprite1880 = 0;
    self->mOwnsSprite1880 = 0;
    second = -1;
    if (self->mpHUD) {
        self->mOwnsSprite1878 = controllerMakeWidgetSprite(self, 0x99, &self->mpSprite1878, &first);
        self->mOwnsSprite1880 = controllerMakeWidgetSprite(self, 0x9C, &self->mpSprite1880, &second);
    }
    aimOf(self)->mDecalSprite = first;
    aimOf(self)->mSecondDecalSprite = second;
}

extern "C" void controllerResetForMission(cPlayerController* self) {
    aimResetDecalScale(aimOf(self));
    if (self->mpScreen && self->mpScreen->mpHandle && !padIsDevType3(self->mpScreen->mpHandle)) {
        gMotionButtonMinAccSpeed = 0.04f;
    }
}

extern "C" void controllerFreeWidgetSprites(cPlayerController* self) {
    if (self->mOwnsSprite1878 && self->mpSprite1878) {
        spriteDestruct(self->mpSprite1878, 1);
        self->mpSprite1878 = 0;
    }
    if (self->mOwnsSprite1880 && self->mpSprite1880) {
        spriteDestruct(self->mpSprite1880, 1);
        self->mpSprite1880 = 0;
    }
}

extern "C" void controllerUpdate(cPlayerController* self) {
    interactionUpdateCanUseCursor(&self->interaction());
    controllerPreUpdate(self);
    cViewer* view = self->mPlayerIndex < gNumLocalViews ? gLocalViews[self->mPlayerIndex] : 0;
    if (view) {
        controllerUpdateOutOfBounds(self);
        if (self->mpHUD->mbComponentsVisible) {
            controllerUpdateAim(self);
            controllerUpdateAirVehicleInput(self);
            if (!interactionHandleGroupCall(&self->interaction()) && !interactionHandleUnitCall(&self->interaction()) &&
                !interactionHandleGroupSend(&self->interaction())) {
                interactionHandleUnitSend(&self->interaction());
            }
            controllerUpdateHoldTimer(self);
            controllerCheckInteractionReach(self);
            controllerUpdateAimFlash(self);
            controllerHandleSelectItem(self);
            controllerPlaySelectSounds(self);
        }
    }
}

extern "C" void controllerReadAxes(cPlayerController* self) {
    int i;
    sControlSlot* slots;
    int paused = gGame.mpGameLoop->mMode == 3;
    slots = reinterpret_cast<sControlSlot*>(self->mpScreen->mControls);
    for (i = 0; i < CONTROLLER_ITEM_COUNT; i++) {
        self->mAxes[i].mValue = slots[i].mOutput;
        self->mAxes[i].mFlags = slots[i].mFlags;
        self->mAxes[i].mHoldTime = slots[i].mHeldTime;
    }
    if (gHomeMenuUp) {
        paused = 0;
        self->mFlags178C |= 2;
    } else {
        self->mFlags178C &= ~2;
    }
    if (self->mFlags178C && !paused) {
        for (i = 0; i < CONTROLLER_AXIS_COUNT; i++) {
            self->mAxes[i].mValue = 0.0f;
        }
    }
    controllerReadLookModifier(self);
    if (self->mControlFlags & 1) {
        if (paused) {
            controllerUpdateItemsPaused(self);
        } else {
            controllerUpdateItemsInPlay(self);
        }
    }
    for (i = 0; i < CONTROLLER_ITEM_COUNT; i++) {
        slots[i].mOutput = self->mAxes[i].mValue;
        slots[i].mFlags = self->mAxes[i].mFlags;
        slots[i].mHeldTime = self->mAxes[i].mHoldTime;
    }
    controllerUpdateLook(self);
    controllerSendCursorCommands(self);
}

extern "C" void controllerUpdateItemsPaused(cPlayerController* self) {
    controllerUpdateItem(self, 0x60);
    controllerUpdateItem(self, 0x76);
    controllerUpdateItem(self, 0x69);
    controllerUpdateItem(self, 0x6A);
    controllerUpdateItem(self, 0x65);
    controllerUpdateItem(self, 0x66);
    controllerUpdateItem(self, 0x67);
    controllerUpdateItem(self, 0x68);
    controllerUpdateItem(self, 0x6C);
    controllerUpdateItem(self, 0x63);
    controllerUpdateItem(self, 0x64);
    controllerUpdateItem(self, 0x61);
    controllerUpdateItem(self, 0x74);
    controllerUpdateItem(self, 0x75);
    if (self->mpHUD && hudIsMapMenuOpen(self->mpHUD)) {
        controllerUpdateItem(self, 0x21);
        controllerUpdateItem(self, 0x1F);
        controllerUpdateItem(self, 0x20);
        controllerUpdateItem(self, 0x27);
        controllerUpdateItem(self, 0x26);
        controllerUpdateItem(self, 0x2E);
        controllerUpdateItem(self, 0x2D);
        controllerUpdateItem(self, 0x1D);
        controllerUpdateItem(self, 0x30);
    } else {
        controllerClearItem(self, 0x21);
        controllerClearItem(self, 0x1F);
        controllerClearItem(self, 0x20);
        controllerClearItem(self, 0x27);
        controllerClearItem(self, 0x26);
        controllerClearItem(self, 0x2E);
        controllerClearItem(self, 0x2D);
        controllerClearItem(self, 0x1D);
        controllerClearItem(self, 0x30);
    }
    controllerUpdateItem(self, 0x40);
    if (gCoopMarkers.mMarker[0]) {
        controllerUpdateItem(self, 0x87);
        controllerUpdateItem(self, 0x88);
        controllerUpdateCoopMarker(self);
    }
}

// The controller's camera record, read again for a store
static inline sControllerCameraView* recordOf(const cPlayerController* controller) { return controller->mpCamera; }

// the 0x85 step as a local; the level is read before the step is set
extern "C" void controllerUpdateCameraSlide(cPlayerController* self) {
    if (!self->mpCamera) {
        return;
    }
    if (self->interaction().mbCanUseCursor) {
        self->mCameraSlide = self->mpCamera->mCameraSlide;
        if (itemState1(self, 0x40)) {
            self->mCameraSlideTarget += 0.5f;
            if (self->mCameraSlideTarget > 1.0f) {
                self->mCameraSlideTarget = 0.0f;
            }
        }
        self->mCameraSlideTarget = clampBySelects(self->mCameraSlideTarget, 0.0f, 1.0f);
        f32 step = 0.1f * (self->mCameraSlideTarget - self->mCameraSlide);
        self->mCameraSlide += step;
        self->mpCamera->mCameraSlide = clampInPlace(self->mCameraSlide, 0.0f, 1.0f);
        return;
    }
    if (itemState2(self, 0x85)) {
        f32 step;
        f32 level = self->mpCamera->mCameraSlide;
        step = 0.05f;
        self->mpCamera->mCameraSlide = clampByOd(level + step, 0.0f, 1.0f);
    }
    if (itemState2(self, 0x86)) {
        f32 step = -0.05f;
        f32 level = self->mpCamera->mCameraSlide;
        self->mpCamera->mCameraSlide = clampByOd(level + step, 0.0f, 1.0f);
    }
}

extern "C" void controllerUpdateItemStates(cPlayerController* self) {
    controllerUpdateItem(self, 0x32);
    controllerUpdateItem(self, 0x33);
    controllerUpdateItem(self, 0x34);
    controllerUpdateItem(self, 0x3B);
    controllerUpdateItem(self, 0x3C);
    controllerUpdateItem(self, 0x3D);
    controllerUpdateItem(self, 0x0B);
    controllerUpdateItem(self, 0x0C);
    controllerUpdateItem(self, 0x0D);
    controllerUpdateItem(self, 0x10);
    controllerUpdateItem(self, 0x11);
    controllerUpdateItem(self, 0x0F);
    controllerUpdateItem(self, 0x0E);
    controllerUpdateItem(self, 0x41);
    controllerUpdateItem(self, 0x42);
    controllerUpdateItem(self, 0x2D);
    controllerItemDoublePress(self, 0x2D);
    controllerUpdateCallDoublePress(self, 0x2D);
    controllerUpdateItem(self, 0x2E);
    controllerItemDoublePress(self, 0x2E);
    controllerUpdateItem(self, 0x30);
    controllerUpdateItem(self, 0x27);
    controllerUpdateItem(self, 0x26);
    controllerUpdateItem(self, 0x21);
    controllerUpdateItem(self, 0x1F);
    controllerUpdateItem(self, 0x20);
    controllerUpdateItem(self, 0x23);
    controllerUpdateItem(self, 0x22);
    controllerUpdateItem(self, 0x25);
    controllerUpdateItem(self, 0x24);
    controllerUpdateItem(self, 0x1D);
    controllerUpdateItem(self, 0x1E);
    controllerUpdateItem(self, 0x28);
    controllerUpdateItem(self, 0x29);
    controllerUpdateItem(self, 0x2A);
    controllerUpdateItem(self, 0x2F);
    controllerUpdateItem(self, 0x31);
    controllerUpdateItem(self, 0x2B);
    controllerUpdateItem(self, 0x2C);
    controllerUpdateItem(self, 0x35);
    controllerUpdateItem(self, 0x36);
    controllerUpdateItem(self, 0x1A);
    controllerItemDoublePress(self, 0x1A);
    controllerUpdateItem(self, 0x3E);
    controllerUpdateItem(self, 0x3F);
    controllerUpdateItem(self, 0x8B);
    controllerUpdateItem(self, 0x8C);
    controllerUpdateItem(self, 0x87);
    controllerUpdateItem(self, 0x88);
    controllerUpdateItem(self, 0x60);
    controllerUpdateItem(self, 0x76);
    controllerUpdateItem(self, 0x37);
    controllerUpdateItem(self, 0x38);
    controllerUpdateItem(self, 0x39);
    controllerUpdateItem(self, 0x3A);
    controllerUpdateItem(self, 0x12);
    controllerUpdateItem(self, 0x13);
    controllerUpdateItem(self, 0x14);
    controllerUpdateItem(self, 0x15);
    controllerUpdateItem(self, 0x16);
    controllerUpdateItem(self, 0x17);
    controllerUpdateItem(self, 0x1B);
    controllerUpdateItem(self, 0x1C);
    controllerUpdateItem(self, 0x40);
    controllerUpdateItem(self, 0x85);
    controllerUpdateItem(self, 0x86);
}

// the skip items 0x8B / 0x8C ask the cutscene skip vote for the local player
extern "C" void controllerRequestCutsceneSkip(cPlayerController* self) {
    if (gCutsceneSkip.mState) {
        if (itemState1(self, 0x8B) || itemState1(self, 0x8C)) {
            gCutsceneSkip.requestSkip(gGame.mIsNetworkGame ? gGame.mpSession->getLocalPlayer() : self->mPlayerIndex);
        }
    }
}

// the co-op marker items 0x87 (place / clear) and 0x88 (answer yes)
extern "C" void controllerUpdateCoopMarker(cPlayerController* self) {
    if (gCoopMarkers.mArmy[0] == -1) {
        gCoopMarkers.initArmies();
    }
    if (gCutsceneSkip.mState) {
        return;
    }
    if (!self->mpCamera || (self->mpCamera->mFlags2B0 & 8)) {
        return;
    }
    int player = cCoopMarkers::getLocalPlayer();
    if (itemState1(self, 0x87)) {
        cOrderUnit* target = self->mTimer.mpTarget;
        bool active = false;
        if (target && self->mActive) {
            active = true;
        }
        target = active ? target : 0;
        if (target) {
            gCoopMarkers.place(player, static_cast<cNetObject*>(static_cast<cReflect*>(target)));
        } else if (self->mActive) {
            gCoopMarkers.placeAt(player, &self->mAimPosition.x);
        } else if (gCoopMarkers.isShown(player)) {
            gCoopMarkers.clear(player);
        } else {
            gCoopMarkers.placeSelected(player);
        }
    }
    if (itemState1(self, 0x88)) {
        gCoopMarkers.answer(player, 1);
    }
}

extern "C" void controllerUpdateExtraInput(cPlayerController* self) {
}

extern "C" void controllerApplyAxisSwapOptions(cPlayerController* self) {
    if (self->mControlFlags & 0x10) {
        controllerSwapAxes(self, 4, 5);
    }
    bool air = false;
    if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
        air = true;
    }
    if (air) {
        sAirMovementControl* flight = self->mpOwnUnit->getAirController();
        if (flight && canHover__21cAirVehicleControllerFv(flight)) {
            if (self->mControlFlags & 8) {
                controllerSwapAxes(self, 9, 10);
            }
        } else if (self->mControlFlags & 4) {
            controllerSwapAxes(self, 9, 10);
        }
    }
    if (self->mControlFlags & 2) {
        controllerSwapAxes(self, 0x18, 0x19);
        controllerSwapAxes(self, 0x43, 0x44);
    }
}

static inline f32 capAt(f32 x, f32 hi) {
    return minSelectByReturn(x, hi);
}

// what is left of 1.0 above m, taken as a double
static inline f32 complementOf(double m) {
    f32 full = 1.0f;
    return full - (f32)m;
}

extern "C" void controllerUpdateAxisCap(cPlayerController* self) {
    bool air = false;
    if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
        air = true;
    }
    if (air) {
        return;
    }
    if ((self->mbLookModifierPressed && !itemState2(self, 0x3C)) || (self->mbLookModifierHeld && itemState3(self, 0x3C))) {
        self->mAxisCapState = 1;
    }
    switch (self->mAxisCapState) {
    case 0:
        break;
    case 1: {
        self->mAxisCapState = 2;
        self->mAxisCapLimit = complementOf(maxSelectByReturn(self->mAxes[18].mValue, self->mAxes[19].mValue));
    }
    case 2: {
        self->mAxisCapLimit += gPlayerSettings->ADD_LIMIT_PER_FRAME_LRUD;
        if (self->mAxisCapLimit >= 1.0f) {
            self->mAxisCapState = 0;
        } else {
            self->mAxes[20].mValue = capAt(self->mAxes[20].mValue, self->mAxisCapLimit);
            self->mAxes[21].mValue = capAt(self->mAxes[21].mValue, self->mAxisCapLimit);
            self->mAxes[24].mValue = capAt(self->mAxes[24].mValue, self->mAxisCapLimit);
            self->mAxes[25].mValue = capAt(self->mAxes[25].mValue, self->mAxisCapLimit);
            self->mAxes[6].mValue = capAt(self->mAxes[6].mValue, self->mAxisCapLimit);
            self->mAxes[7].mValue = capAt(self->mAxes[7].mValue, self->mAxisCapLimit);
            self->mAxes[4].mValue = capAt(self->mAxes[4].mValue, self->mAxisCapLimit);
            self->mAxes[5].mValue = capAt(self->mAxes[5].mValue, self->mAxisCapLimit);
        }
        break;
    }
    }
}

extern "C" void controllerSaveLookAxes(cPlayerController* self) {
    if (!self->interaction().mbCanUseCursor) {
        self->mSavedAxes[20].mValue = self->mAxes[20].mValue;
        self->mSavedAxes[20].mFlags = self->mAxes[20].mFlags;
        self->mSavedAxes[20].mHoldTime = self->mAxes[20].mHoldTime;
        self->mSavedAxes[21].mValue = self->mAxes[21].mValue;
        self->mSavedAxes[21].mFlags = self->mAxes[21].mFlags;
        self->mSavedAxes[21].mHoldTime = self->mAxes[21].mHoldTime;
        self->mSavedAxes[18].mValue = self->mAxes[18].mValue;
        self->mSavedAxes[18].mFlags = self->mAxes[18].mFlags;
        self->mSavedAxes[18].mHoldTime = self->mAxes[18].mHoldTime;
        self->mSavedAxes[19].mValue = self->mAxes[19].mValue;
        self->mSavedAxes[19].mFlags = self->mAxes[19].mFlags;
        self->mSavedAxes[19].mHoldTime = self->mAxes[19].mHoldTime;
        self->mSavedAxes[24].mValue = self->mAxes[24].mValue;
        self->mSavedAxes[24].mFlags = self->mAxes[24].mFlags;
        self->mSavedAxes[24].mHoldTime = self->mAxes[24].mHoldTime;
        self->mSavedAxes[25].mValue = self->mAxes[25].mValue;
        self->mSavedAxes[25].mFlags = self->mAxes[25].mFlags;
        self->mSavedAxes[25].mHoldTime = self->mAxes[25].mHoldTime;
        self->mSavedAxes[22].mValue = self->mAxes[22].mValue;
        self->mSavedAxes[22].mFlags = self->mAxes[22].mFlags;
        self->mSavedAxes[22].mHoldTime = self->mAxes[22].mHoldTime;
        self->mSavedAxes[23].mValue = self->mAxes[23].mValue;
        self->mSavedAxes[23].mFlags = self->mAxes[23].mFlags;
        self->mSavedAxes[23].mHoldTime = self->mAxes[23].mHoldTime;
        self->mSavedAxes[6].mValue = self->mAxes[6].mValue;
        self->mSavedAxes[6].mFlags = self->mAxes[6].mFlags;
        self->mSavedAxes[6].mHoldTime = self->mAxes[6].mHoldTime;
        self->mSavedAxes[7].mValue = self->mAxes[7].mValue;
        self->mSavedAxes[7].mFlags = self->mAxes[7].mFlags;
        self->mSavedAxes[7].mHoldTime = self->mAxes[7].mHoldTime;
        self->mSavedAxes[0].mValue = self->mAxes[0].mValue;
        self->mSavedAxes[0].mFlags = self->mAxes[0].mFlags;
        self->mSavedAxes[0].mHoldTime = self->mAxes[0].mHoldTime;
        self->mSavedAxes[1].mValue = self->mAxes[1].mValue;
        self->mSavedAxes[1].mFlags = self->mAxes[1].mFlags;
        self->mSavedAxes[1].mHoldTime = self->mAxes[1].mHoldTime;
        self->mSavedAxes[4].mValue = self->mAxes[4].mValue;
        self->mSavedAxes[4].mFlags = self->mAxes[4].mFlags;
        self->mSavedAxes[4].mHoldTime = self->mAxes[4].mHoldTime;
        self->mSavedAxes[5].mValue = self->mAxes[5].mValue;
        self->mSavedAxes[5].mFlags = self->mAxes[5].mFlags;
        self->mSavedAxes[5].mHoldTime = self->mAxes[5].mHoldTime;
        self->mSavedAxes[67].mValue = self->mAxes[67].mValue;
        self->mSavedAxes[67].mFlags = self->mAxes[67].mFlags;
        self->mSavedAxes[67].mHoldTime = self->mAxes[67].mHoldTime;
        self->mSavedAxes[68].mValue = self->mAxes[68].mValue;
        self->mSavedAxes[68].mFlags = self->mAxes[68].mFlags;
        self->mSavedAxes[68].mHoldTime = self->mAxes[68].mHoldTime;
        self->mSavedAxes[69].mValue = self->mAxes[69].mValue;
        self->mSavedAxes[69].mFlags = self->mAxes[69].mFlags;
        self->mSavedAxes[69].mHoldTime = self->mAxes[69].mHoldTime;
        self->mSavedAxes[70].mValue = self->mAxes[70].mValue;
        self->mSavedAxes[70].mFlags = self->mAxes[70].mFlags;
        self->mSavedAxes[70].mHoldTime = self->mAxes[70].mHoldTime;
        controllerShapeStickPair(self, 0x14, 0x15, 0x12, 0x13);
        controllerShapeStickPair(self, 0x18, 0x19, 0x14, 0x15);
        controllerShapeStickPair(self, 6, 7, 0, 1);
        controllerShapeStickPair(self, 4, 5, 6, 7);
        controllerShapeStickPair(self, 0x16, 0x17, 0x12, 0x13);
        controllerShapeStickPair(self, 0x45, 0x46, 0x43, 0x44);
        controllerShapeStickPair(self, 0x43, 0x44, 0x45, 0x46);
    }
}

// the held stick pair written to the stick axes 18 / 19 and the move axes 0 / 1
static inline void copyHeldStickToAxes(cPlayerController* self) {
    f32 x = self->mHeldStickX;
    f32 y = self->mHeldStickY;
    self->mAxes[18].mValue = x;
    self->mAxes[19].mValue = y;
    self->mAxes[0].mValue = x;
    self->mAxes[1].mValue = y;
}

static inline void holdStick(cPlayerController* self) {
    copyHeldStickToAxes(self);
}

// the held pair copied out, then drifted towards zero by its step
static inline void holdAndDriftStick(cPlayerController* self) {
    holdStick(self);
    self->mHeldStickX = maxSelectByReturn(self->mHeldStickX + self->mHeldStickStepX, 0.0f);
    self->mHeldStickY = maxSelectByReturn(self->mHeldStickY + self->mHeldStickStepY, 0.0f);
}

extern "C" void controllerUpdateHeldStick(cPlayerController* self) {
    if ((self->mbLookModifierPressed && !itemState2(self, 0x3C)) || (self->mbLookModifierHeld && itemState3(self, 0x3C))) {
        self->mHeldStickX = self->mAxes[18].mValue;
        self->mHeldStickY = self->mAxes[19].mValue;
        if (self->mAxes[18].mValue < gPlayerSettings->CRUISE_MIN && self->mAxes[19].mValue < gPlayerSettings->CRUISE_MIN) {
            self->mHeldStickX = 0.0f;
            self->mHeldStickY = 0.0f;
        }
        self->mHeldStickState = 1;
    }
    bool left = itemState2(self, 0x3B);
    bool right = itemState2(self, 0x3C);
    self->mbLookModifierOnly = left && !right;
    if (!self->interaction().mbCanUseCursor) {
        if (left && !right) {
            self->mAxes[18].mValue = 0.0f;
            self->mAxes[19].mValue = 0.0f;
            self->mAxes[0].mValue = 0.0f;
            self->mAxes[1].mValue = 0.0f;
        }
        if (!left || right) {
            bool air = false;
            if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
                air = true;
            }
            if (!air) {
                bool building = false;
                if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cBuildingImp::sClass)) {
                    building = true;
                }
                if (!building) {
                    self->mAxes[24].mValue = 0.0f;
                    self->mAxes[25].mValue = 0.0f;
                    self->mAxes[4].mValue = 0.0f;
                    self->mAxes[5].mValue = 0.0f;
                }
            }
        }
        if (right) {
            self->mAxes[20].mValue = 0.0f;
            self->mAxes[21].mValue = 0.0f;
        } else {
            self->mAxes[22].mValue = 0.0f;
            self->mAxes[23].mValue = 0.0f;
        }
    }
    switch (self->mHeldStickState) {
    case 0:
        break;
    case 1:
        self->mHeldStickStepX = -(self->mHeldStickX / gPlayerSettings->NUM_CRUISE_DRIFT_SECONDS);
        self->mHeldStickStepY = -(self->mHeldStickY / gPlayerSettings->NUM_CRUISE_DRIFT_SECONDS);
        self->mHeldStickState = 2;
    case 2:
        holdAndDriftStick(self);
        if (self->mbLookModifierHeld || itemState1(self, 0x3C)) {
            self->mHeldStickState = 0;
        }
        break;
    }
}

extern "C" void controllerUpdateItemsInPlay(cPlayerController* self) {
    f32 input = self->mAxisDisabled[0x3A] ? 0.0f : self->mAxes[0x3A].mValue;
    if (input > 0.05f && input < kNearlyOne) {
        self->mbSideDodgeReady = 1;
    }
    controllerUpdateCameraSlide(self);
    controllerUpdateItemStates(self);
    controllerRequestCutsceneSkip(self);
    if (gCoopMarkers.mMarker[0]) {
        controllerUpdateCoopMarker(self);
    }
    controllerUpdateExtraInput(self);
    controllerApplyAxisSwapOptions(self);
    controllerUpdateAxisCap(self);
    controllerSaveLookAxes(self);
    controllerUpdateHeldStick(self);
    controllerSilenceVoiceOnTransferRelease(self);
}

extern "C" void controllerPlaySelectSounds(cPlayerController* self) {
    if (!gGame.mbFrontend && !hudIsAnyMenuOpen() && self->interaction().mbCanUseCursor) {
        if (itemState1(self, 0x1D) && self->mTimer.mpTarget && !self->mTimer.mpTarget->mEnemyTargetableOnly) {
            hudPlayEventSound(&self->self200(), 0xF);
        }
        if (itemState3(self, 0x1D) && self->mTimer.mpTarget && !self->mTimer.mpTarget->mEnemyTargetableOnly) {
            hudPlayEventSound(&self->self200(), 0x10);
        }
    }
}

extern "C" void controllerShapeStickPair(cPlayerController* self, int a, int b, int c, int d) {
    f32 x = self->mSavedAxes[a].mValue > self->mSavedAxes[b].mValue ? self->mSavedAxes[a].mValue : self->mSavedAxes[b].mValue;
    f32 y = self->mSavedAxes[c].mValue > self->mSavedAxes[d].mValue ? self->mSavedAxes[c].mValue : self->mSavedAxes[d].mValue;
    f32 length = psSqrtNewton(x * x + y * y);
    f32 share = length * length;
    f32 rest = 1.0f - share;
    f32 va = self->mSavedAxes[a].mValue;
    f32 vb = self->mSavedAxes[b].mValue;
    self->mAxes[a].mValue = share * va + va * (rest * va);
    self->mAxes[b].mValue = share * vb + vb * (rest * vb);
}

extern "C" void controllerSwapAxes(cPlayerController* self, int first, int second) {
    f32 value = self->mAxes[first].mValue;
    self->mAxes[first].mValue = self->mAxes[second].mValue;
    self->mAxes[second].mValue = value;
}

extern "C" void controllerUpdateItem(cPlayerController* self, int item) {
    int wasDown;
    u8 down = self->mAxes[item].mValue > 0.0f;
    wasDown = self->mItemStateBits[item] & 1;
    u8 pressed = (down & !wasDown) << 1;
    u8 released = (!down & wasDown) << 2;
    self->mItemStateBits[item] = down | pressed | released;
    if (pressed) {
        self->mItemHeldTime[item] = 0.0f;
        self->mItemLastHeldTime[item] = 0.0f;
        self->mbItemEverPressed[item] = 1;
    } else if (down) {
        self->mItemHeldTime[item] += frameTime();
        self->mItemLastHeldTime[item] += frameTime();
    } else {
        self->mItemHeldTime[item] = 0.0f;
    }
}

extern "C" void controllerClearItem(cPlayerController* self, int item) {
    self->mItemStateBits[item] = 0;
    self->mItemHeldTime[item] = 0.0f;
}

// a second press while the item's timer runs sets state bit 3
extern "C" void controllerItemDoublePress(cPlayerController* self, int item) {
    bool again = false;
    if (itemState1(self, item)) {
        if (self->mItemDoublePressTimer[item] > 0.0f) {
            again = true;
        }
        self->mItemDoublePressTimer[item] = gPlayerSettings->DOUBLE_TAP_MAX_TIME;
    }
    self->mItemDoublePressTimer[item] = maxByDifference(self->mItemDoublePressTimer[item] - frameTime(), 0.0f);
    if (again) {
        self->mItemStates[item].mState4 = 1;
    } else {
        self->mItemStates[item].mState4 = 0;
    }
}

extern "C" void controllerUpdateCallDoublePress(cPlayerController* self, int item) {
    if (itemState4(self, item)) {
        self->mbItem2DDoublePressed = 1;
    } else if (!itemState2(self, item)) {
        self->mbItem2DDoublePressed = 0;
    }
}

extern "C" void controllerUpdateAirVehicleInput(cPlayerController* self) {
    bool air = false;
    if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
        air = true;
    }
    if (air) {
        self->mAirVehicleInput.update();
    }
}

extern "C" void controllerSuppressFire(cPlayerController* self) {
    self->mbSuppressFire = 1;
}

// whether the controller item is usable with what the player is next to
extern "C" int controllerIsItemUsable(cPlayerController* self, int item) {
    if (controllerStateSetGetCurrent()->itemGate()->isOpen(self)) {
        return 1;
    }
    if ((u32)item == 0x32) {
        return 1;
    }
    cOrderUnit* target = self->mTimer.mpTarget;
    if (self->mActive) {
        if (target) {
            if (interactionCanTargetUnit(&self->interaction(), target, 1)) {
                int result = 0;
                if ((u32)item == 0x2E || (u32)item == 0x30) {
                    result = 1;
                }
                return result;
            }
            if (unitArmiesAreEqualOrArmy5(target, self->mpOwnUnit, 0)) {
                if (target->getGroupType() == 0x19 && target->isKindOf(&cUnitCarrier::sClass)) {
                    if (target->getPassengerCount() == target->getSeatCount() && target->getCount()) {
                        bool is2B = (u32)item == 0x2B;
                        bool is2D = (u32)item == 0x2D;
                        if (target->isKindOf(&cCapturePoint::sClass)) {
                            return is2B;
                        }
                        int result = 0;
                        if (is2B || is2D) {
                            result = 1;
                        }
                        return result;
                    }
                    return (u32)item == 0x2E;
                }
                return (u32)item == 0x2B;
            }
            return (u32)item == 0x2E;
        }
        if (gLevelSettings->mpSkuSpecificData->mbUseKWRevconsetup) {
            return (u32)item == 0x2E;
        }
        return (u32)item == 0x2D;
    }
    return (u32)item == 0x2D;
}

extern "C" sAirVehicleInput* controllerGetAirVehicleInput(cPlayerController* self) {
    return &self->mAirVehicleInput;
}

extern "C" int controllerIsFiring(cPlayerController* self) {
    int result = 0;
    if (self->mbSuppressFire) {
        self->mbSuppressFire = 0;
        return 0;
    }
    if (itemState2(self, 0x32) && controllerIsItemUsable(self, 0x32)) {
        result = 1;
    }
    return result;
}

// whether the target has stayed hard to keep for two seconds (none or dead: at once)
extern "C" int controllerIsTargetLost(cPlayerController* self, cOrderUnit* target) {
    if (!target) {
        return 1;
    }
    if (!objectIsLive(reinterpret_cast<cObject*>(target))) {
        return 1;
    }
    bool flying;
    bool high;
    high = false;
    flying = false;
    if (target->getGroupType() == 8 && self->mpOwnUnit->getGroupType() != 7 && self->mpOwnUnit->getGroupType() != 8) {
        flying = true;
    }
    if (flying && reinterpret_cast<cWaterVehicle*>(target)->mSubmerged > 0.9f) {
        high = true;
    }
    if (controllerIsAimPointOffScreen(self, target) || high || !unitIsAimableByPlayer(target, self, 0)) {
        self->mTargetLostTime += frameTime();
    } else {
        self->mTargetLostTime = 0.0f;
    }
    if (self->mTargetLostTime >= 2.0f) {
        self->mTargetLostTime = 0.0f;
        return 1;
    }
    return 0;
}

// whether the target's aim point projects off the player's view
extern "C" int controllerIsAimPointOffScreen(cPlayerController* self, cOrderUnit* target) {
    if (target) {
        cViewer* view = self->mPlayerIndex < gNumLocalViews ? gLocalViews[self->mPlayerIndex] : 0;
        f32 width = view->mWidth;
        f32 height = view->mHeight;
        f32 halfWidth = 0.5f * width;
        f32 halfHeight = 0.5f * height;
        sVector4 point;
        target->getAimPoint(&point, unitSelectWeapon(self->mpOwnUnit, 1), 0);
        viewProjectPointToScreen(view, &point);
        if (std::fabs(halfWidth - point.x) > halfWidth) {
            return 1;
        }
        if (std::fabs(halfHeight - point.y) > halfHeight) {
            return 1;
        }
    }
    return 0;
}

// the turn input through the controller ramp (mTurnRamp grows to 2 while the input stays outside the band)
// the ramp read into a local, scaled in place, then capped by its difference (fsel)
extern "C" void controllerRampTurnInput(cPlayerController* self, f32* value, int a, f32 rate, f32 limit, f32 angle) {
    bool surface = false;
    if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cSurfaceVehicle::sClass)) {
        surface = true;
    }
    if (surface) {
        *value *= self->mpOwnUnit->getSurfaceVehicleBase()->mCameraRotateFactor;
    }
    if (a && (*value > kNearlyOne || *value < -0.95f)) {
        f32 turnRamp = self->mTurnRamp;
        f32 ramp = turnRamp;
        ramp *= 1.04f;
        f32 d = 2.0f - ramp;
        self->mTurnRamp = d >= 0.0f ? ramp : 2.0f;
    } else {
        f32 turnRamp = self->mTurnRamp;
        f32 ramp = turnRamp;
        ramp *= 0.9f;
        f32 d = ramp - 1.0f;
        self->mTurnRamp = d >= 0.0f ? ramp : 1.0f;
    }
    *value *= self->mTurnRamp;
    *value *= 30.0f * (rate * gFrameTime);
    controllerTurnToAimPoint(self, value, limit, angle);
}

extern "C" void controllerTurnToAimPoint(cPlayerController* self, f32* value, f32 limit, f32 angle) {
    sVector4 point;
    if (controllerGetAimPoint(self, &point, 0)) {
        controllerStateSetGetCurrent()->itemGate()->adjustAimPoint(self, &point);
        sVector4 offset = psSub3(point, self->mpOwnUnit->getBody()->mPosition);
        f32 turn = turnToOffset(angle, &offset);
        f32 current = angle;
        angleFollowerUpdate(&self->mTurnFollower, current + turn, current);
        *value = self->mTurnFollower.mSpeed;
    } else {
        f32 step = gPlayerSettings->mAimFollowStep;
        self->mTurnFollower.mSpeed = 0.0f;
        self->mTurnFollower.mLimit = limit;
        self->mTurnFollower.mStepFraction = step;
        self->mTurnFollower.mWrapAngle = 0;
    }
}

extern "C" void controllerScalePitchStep(cPlayerController* self, f32* value, int a, int b, int c, f32 rate, f32 limit, f32 angle) {
    *value *= 30.0f * (rate * gFrameTime);
    if (c) {
        controllerAimPitchFromCamera(self, value, limit, angle);
    }
    if (b) {
        controllerAutoLevelPitch(self, value, a, angle);
    }
}

// the pitch the aim point asks for, from the camera's forward vector
extern "C" void controllerAimPitchFromCamera(cPlayerController* self, f32* value, f32 limit, f32 angle) {
    sVector4 point;
    if (controllerGetAimPoint(self, &point, 0)) {
        controllerStateSetGetCurrent()->itemGate()->adjustAimPoint(self, &point);
        cOrderUnit* camera = cameraOf(self);
        sVector4 offset = psSub3(point, camera->getBody()->mPosition);
        offset.w = 0.0f;
        sVec2 forward;
        forward.x = camera->getBody()->mForward.x;
        forward.y = camera->getBody()->mForward.z;
        f32 flatSq = forward.x * forward.x + forward.y * forward.y;
        forward.x = psSqrtNewtonHalfFirst(flatSq);
        forward.y = camera->getBody()->mForward.y;
        f32 lengthSq = forward.x * forward.x + forward.y * forward.y;
        f32 length = psSqrtNewton(lengthSq);
        if (length > 1e-6f) {
            f32 scale = 1.0f / length;
            forward.x *= scale;
            forward.y *= scale;
        } else {
            forward.y = 0.0f;
            forward.x = 0.0f;
        }
        f32 pitch = atan2(-forward.y, forward.x);
        f32 turn = pitchToOffset(pitch, &offset);
        f32 current = angle;
        angleFollowerUpdate(&self->mPitchFollower, current + turn, current);
        *value = self->mPitchFollower.mSpeed;
    } else {
        f32 step = gPlayerSettings->mAimFollowStep;
        self->mPitchFollower.mSpeed = 0.0f;
        self->mPitchFollower.mLimit = limit;
        self->mPitchFollower.mStepFraction = step;
        self->mPitchFollower.mWrapAngle = 0;
    }
}

extern "C" int controllerGetAimPoint(cPlayerController* self, sVector4* point, int flag) {
    return controllerStateSetGetCurrent()->itemGate()->getAimPoint(self, point, flag);
}

// the pitch that levels the unit
extern "C" void controllerAutoLevelPitch(cPlayerController* self, f32* value, int a, f32 angle) {
    switch (self->mAutoLevelState) {
    case 0:
        if (controllerCanAutoLevel(self)) {
            self->mAutoLevelState = 1;
        }
        break;
    case 1: {
        bool air = false;
        if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
            air = true;
        }
        if (air) {
            self->mLevelPitchFollower.mSpeed = 0.0f;
            self->mLevelPitchFollower.mLimit = 0.008726646f;
            self->mLevelPitchFollower.mStepFraction = 0.1f;
            self->mLevelPitchFollower.mWrapAngle = 1;
        } else {
            self->mLevelPitchFollower.mSpeed = 0.0f;
            self->mLevelPitchFollower.mLimit = 0.034906585f;
            self->mLevelPitchFollower.mStepFraction = 0.015f;
            self->mLevelPitchFollower.mWrapAngle = 1;
        }
        self->mAutoLevelState = 2;
    }
    case 2: {
        if (!controllerCanAutoLevel(self)) {
            self->mAutoLevelState = 0;
        }
        f32 target = 0.0f;
        if (!a && !(self->mpCamera->mCameraSlide > kCameraSlideThreshold)) {
            target = unitGetSlopeAhead(self->mpOwnUnit);
        }
        bool air = false;
        if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
            air = true;
        }
        if (!air) {
            bool surface = false;
            if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cSurfaceVehicle::sClass)) {
                surface = true;
            }
            if (surface) {
                target += 0.04363323f;
            } else {
                bool character = false;
                if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cCharacter::sClass)) {
                    character = true;
                }
                if (character) {
                    target += -0.034906585f;
                }
            }
        }
        angleFollowerUpdate(&self->mLevelPitchFollower, target, angle);
        f32 step = self->mLevelPitchFollower.mSpeed;
        bool surface = false;
        if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cSurfaceVehicle::sClass)) {
            surface = true;
        }
        if (surface) {
            cOrderUnit* unit = self->mpOwnUnit;
            f32 height = unit->mPosition.y - objectProbeGroundHeight(reinterpret_cast<cWorldObject*>(unit));
            if (height > 1.0f) {
                f32 rise = (height - 1.0f) / 10.0f;
                step *= 1.0f - minByDifference(rise, 1.0f);
            }
        }
        *value += step;
        break;
    }
    }
}

// whether the auto-level may run (an aircraft waits 30 updates after the player pitched)
extern "C" int controllerCanAutoLevel(cPlayerController* self) {
    if (self->interaction().mbCanUseCursor) {
        return 0;
    }
    bool air = false;
    if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
        air = true;
    }
    if (air && (self->mbLookModifierHeld || self->mbAimLocked)) {
        self->mAutoLevelDelay = 30;
        self->mLevelPitchFollower.mStepScale = 0.05f;
        return 0;
    }
    if (self->mAutoLevelDelay) {
        self->mAutoLevelDelay--;
        return 0;
    }
    if (!self->mbLookModifierHeld && !self->mbAimLocked) {
        return 1;
    }
    bool air2 = false;
    if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
        air2 = true;
    }
    return air2;
}

extern "C" void controllerRequestAimUnlock(cPlayerController* self) {
    self->mbAimUnlockRequested = 1;
}

extern "C" void controllerUnlockAim(cPlayerController* self) {
    self->mAimLockMode = 0;
    self->mbAimLocked = 0;
    aimSetLocked(aimOf(self), 0);
}

extern "C" void controllerLockAim(cPlayerController* self) {
    self->mAimLockMode = 1;
    self->mbAimLocked = 1;
    aimSetLocked(aimOf(self), 1);
}

extern "C" void controllerUpdateAimUnlocked(cPlayerController* self) {
    self->mbAimUnlockRequested = 0;
    controllerStateSetGetCurrent()->itemGate()->updateAimPoint(self);
    aimUpdateDecalAndReticule(aimOf(self), interactionIsValueAboveLimit(&self->interaction()));
    if (!self->mpPicked) {
        aimSelectLockTarget(aimOf(self), 0, &cUnit::aimScoreAnglePreferred);
    }
    aimUpdateReticuleLock(aimOf(self));
    if (self->interaction().mbCanUseCursor) {
        if (self->mpPicked) {
            controllerLockAim(self);
        }
    } else {
        cOrderUnit* picked = aimOf(self)->mpLockTarget;
        if (picked && itemState1(self, 0x3D)) {
            self->mpPicked = picked;
            controllerLockAim(self);
        }
    }
}

extern "C" void controllerUpdateAimLocked(cPlayerController* self) {
    if (controllerIsTargetLost(self, self->mpPicked)) {
        controllerUnlockAim(self);
    }
    if ((!self->interaction().mbCanUseCursor && !itemState2(self, 0x3C)) || self->mbAimUnlockRequested) {
        controllerUnlockAim(self);
    }
    aimUpdateDecalAndReticule(aimOf(self), interactionIsValueAboveLimit(&self->interaction()));
    controllerStateSetGetCurrent()->itemGate()->updateLockTarget(self);
    if (itemState1(self, 0x3D)) {
        cOrderUnit* picked = aimOf(self)->mpLockTarget;
        self->mpPicked = picked;
        if (picked) {
            picked->mPickedByPlayerMask |= aimOf(self)->mPlayerMask;
        }
        hudPlayEventSound(&self->self200(), 7);
    }
}

extern "C" void controllerUpdateAim(cPlayerController* self) {
    if (!hudIsAnyMenuOpen()) {
        controllerStateSetGetCurrent()->itemGate()->updateAim(self);
    }
    if (self->mpPicked && (!objectIsLive(reinterpret_cast<cObject*>(self->mpPicked)) || !self->mpPicked->State)) {
        self->mActive = 0;
    }
}

// whether the unit's weapon reaches what the player is next to
extern "C" void controllerCheckInteractionReach(cPlayerController* self) {
    cOrderUnit* target = self->mTimer.mpTarget;
    self->mbTargetInReach = 0;
    if (target) {
        cOrderUnit* unit = self->mpOwnUnit;
        if (unitCanFireSelectedWeapon(unit) && objectIsLive(reinterpret_cast<cObject*>(unit))) {
            self->mbTargetInReach = weaponCanReachTarget(reinterpret_cast<cWeapon*>(unitSelectWeapon(unit, 1)),
                                                  reinterpret_cast<cWorldObject*>(target));
        }
    }
}

extern "C" void controllerUpdateAimFlash(cPlayerController* self) {
    if (interactionIsIdle(&self->interaction())) {
        aimShrinkDecalScale(aimOf(self), 1.0f);
    }
    if (self->interaction().mbCanUseCursor && self->mActive && !self->mTimer.mpTarget) {
        aimOf(self)->mFlashFrames = 1;
        aimOf(self)->mbFlashHostile = 0;
    }
}

// item 0x1D selects what the player is next to (state 1) or lets it go (state 3)
extern "C" void controllerHandleSelectItem(cPlayerController* self) {
    if (!self->interaction().mbCanUseCursor) {
        return;
    }
    if (itemState1(self, 0x1D)) {
        cOrderUnit* target = self->mTimer.mpTarget;
        bool select = true;
        if (!target) {
            select = false;
        } else {
            if (unitOwnersAreAllied(static_cast<cNetObject*>(static_cast<cReflect*>(target)),
                                    static_cast<cNetObject*>(static_cast<cReflect*>(self->mpOwnUnit))) &&
                !target->isKindOf(&cCapturePoint::sClass)) {
                select = false;
            }
            if (unitArmiesAreEqualOrArmy5(target, self->mpOwnUnit, 0)) {
                select = true;
                if (target->mEnemyTargetableOnly) {
                    select = false;
                } else if (itemState2(self, 0x32)) {
                    bool loaded = false;
                    if (target->isKindOf(&cUnitCarrier::sClass)) {
                        loaded = target->getSeat(0)->mSeatWeapon != 0;
                    }
                    if (!target->isKindOf(&cBuildingImp::sClass) || loaded) {
                        select = false;
                    }
                }
            }
            if (self->mpOwnUnit->isKindOf(&cUnitCarrier::sClass)) {
                cObjectId carrier;
                carrier.mValue = target->mContainerId;
                if (findObject(carrier)) {
                    cObjectId same;
                    same.mValue = target->mContainerId;
                    if (findObject(same) == static_cast<cReflect*>(self->mpOwnUnit)) {
                        select = false;
                    }
                }
            }
        }
        if (select) {
            controllerStateSetGetCurrent()->itemGate()->select(self);
            self->mActive = 1;
        }
    } else if (itemState3(self, 0x1D)) {
        controllerDeselect(self);
    }
    if (self->mTimer.mpTarget == self->mpOwnUnit) {
        self->mActive = 0;
    }
    controllerStateSetGetCurrent()->itemGate()->updateSelection(self);
    if (!hudIsSelectionActive(self->mpHUD)) {
        self->mbSelectionActive = 0;
    }
    if (self->mActive) {
        hudResetSelectionTimer(self->mpHUD);
    }
}

extern "C" void controllerDeselect(cPlayerController* self) {
    controllerStateSetGetCurrent()->itemGate()->deselect(self);
    self->mActive = 0;
}

// holding the command items sends the cursor's commands (after 0.2 s)
extern "C" void controllerSendCursorCommands(cPlayerController* self) {
    f32 hold = 0.2f;
    bool held = false;
    if (!self->mpHUD || self->mpHUD->mbComponentsVisible) {
        if (itemState2(self, 0x1F)) {
            held = true;
            self->mCommandRepeatTimer += frameTime();
            if (self->mCommandRepeatTimer > hold) {
                cursorOf(self)->sendKind1(1, 1);
                hudSetCommandIssued(self->mpHUD);
                self->mbSelectionActive = 1;
                self->mCommandRepeatTimer = 0.0f;
            }
        } else if (itemState2(self, 0x20)) {
            if (!cursorOf(self)->getTargetFlag()) {
                held = true;
                self->mCommandRepeatTimer += frameTime();
                if (self->mCommandRepeatTimer > hold) {
                    cursorOf(self)->sendKind2(1, 1);
                    hudSetCommandIssued(self->mpHUD);
                    self->mbSelectionActive = 1;
                    self->mCommandRepeatTimer = 0.0f;
                }
            }
        } else if (itemState2(self, 0x21)) {
            held = true;
            self->mCommandRepeatTimer += frameTime();
            if (self->mCommandRepeatTimer > hold) {
                cursorOf(self)->sendKind0(1, 1);
                hudSetCommandIssued(self->mpHUD);
                self->mbSelectionActive = 1;
                self->mCommandRepeatTimer = 0.0f;
            }
        }
        if (itemState2(self, 0x26)) {
            if (cursorOf(self)->getTargetFlag()) {
                held = true;
                self->mTargetCommandRepeatTimer += frameTime();
                if (self->mTargetCommandRepeatTimer > hold) {
                    if (!cursorOf(self)->getZeroB(false)) {
                        int kind = controllerStateSetGetCurrent()->interactionState()->getCommandKind(&self->interaction());
                        cursorOf(self)->sendKind3(1, kind, 0, 0, true);
                        self->mbSelectionActive = 1;
                    }
                    self->mTargetCommandRepeatTimer = 0.0f;
                    self->mCommandRepeatTimer = 0.0f;
                }
            }
        } else if (itemState2(self, 0x27)) {
            held = true;
            self->mTargetCommandRepeatTimer += frameTime();
            if (self->mTargetCommandRepeatTimer > hold) {
                if (!cursorOf(self)->getZeroA(false)) {
                    cursorOf(self)->sendKind4(1, 1, 0, 1, true);
                    self->mbSelectionActive = 1;
                }
                self->mTargetCommandRepeatTimer = 0.0f;
            }
        }
        if (!held) {
            self->mCommandRepeatTimer = hold;
            self->mTargetCommandRepeatTimer = hold;
        }
    }
}

// holding item 0x2C (or 0x2B where usable) runs the timer reads
extern "C" void controllerUpdateHoldTimer(cPlayerController* self) {
    if ((itemState2(self, 0x2C) && !self->mActive) || (controllerIsItemUsable(self, 0x2B) && itemState2(self, 0x2B))) {
        self->mTransferHoldTime += frameTime();
    } else {
        self->mTransferHoldTime = 0.0f;
    }
    if (controllerHoldTimerPassed(self)) {
        self->mbTransferHoldPassed = 1;
    }
    if (itemState3(self, 0x2C) || itemState3(self, 0x2B)) {
        self->mbTransferHoldPassed = 0;
    }
}

extern "C" void controllerResetTransferTimers(cPlayerController* self) {
    self->mTransferHoldTime = -2.0f;
    self->mBoardPressTime = 0.0f;
}

extern "C" void controllerSilenceVoiceOnTransferRelease(cPlayerController* self) {
    if (itemState3(self, 0x2C) || itemState3(self, 0x2B)) {
        if (self->mpVoice1A0C) {
            soundVoiceSetSlotVolume(self->mpVoice1A0C, 0.0f);
        }
    }
}

// the hold timer has passed 0.25 s
extern "C" bool controllerHoldTimerPassed(cPlayerController* self) {
    return self->mTransferHoldTime > 0.25f;
}

extern "C" int controllerWantsAimedTransfer(cPlayerController* self) {
    cOrderUnit* target = self->mTimer.mpTarget;
    if (self->mpPicked) {
        int result = 0;
        if (controllerHoldTimerPassed(self) && aimIsPickedAllied(aimOf(self)) && self->mbAimLocked) {
            result = 1;
        }
        return result;
    }
    if (target && unitArmiesAreEqualOrArmy5(self->mpOwnUnit, target, 0) && self->mActive && controllerHoldTimerPassed(self)) {
        return 1;
    }
    return 0;
}

extern "C" int controllerWantsCursorTransfer(cPlayerController* self) {
    bool fire = false;
    if (cursorOf(self)->getMode() == 2) {
        return 0;
    }
    if (itemState2(self, 0x1D)) {
        return 0;
    }
    if (cursorOf(self)->getTargetFlag()) {
        fire = true;
    } else {
        if (!self->interaction().mbCanUseCursor) {
            if (!self->mbAimLocked) {
                fire = true;
            } else if (self->mpPicked && unitOwnersAreHostile(static_cast<cNetObject*>(static_cast<cReflect*>(self->mpPicked)),
                                                             static_cast<cNetObject*>(static_cast<cReflect*>(self->mpOwnUnit)))) {
                fire = true;
            }
        } else {
            fire = true;
            if (self->mActive && self->mTimer.mpTarget && unitArmiesAreEqualOrArmy5(self->mTimer.mpTarget, self->mpOwnUnit, 0)) {
                fire = false;
            }
        }
    }
    int result = 0;
    if (controllerHoldTimerPassed(self) && fire) {
        result = 1;
    }
    return result;
}

extern "C" void controllerResetForNewUnit(cPlayerController* self) {
    controllerRequestAimUnlock(self);
    controllerSuppressFire(self);
    self->mAirVehicleInput.reset();
    self->mTransferFrame = gGameFrame;
}

// the player as script_calls.h declares it
static inline cPlayerController* controllerOf(sScriptPlayerController* player) {
    return reinterpret_cast<cPlayerController*>(player);
}
static inline const cPlayerController* controllerOf(const sScriptPlayerController* player) {
    return reinterpret_cast<const cPlayerController*>(player);
}

// the player const
extern "C" int playerGetTransferred(const sScriptPlayerController* player, int* army, int* b) {
    const cPlayerController* self = controllerOf(player);
    *army = self->mTransferMode;
    *b = self->mTransferFrame;
    return (u32)*army >> 31 ^ 1;
}

extern "C" cObjectIdRef playerGetCommandedUnitId(sScriptPlayerController* player) {
    cObjectIdRef id;
    cPlayerController* self = controllerOf(player);
    if (self->mpOwnUnit) {
        id.mValue = self->mpOwnUnit->mId;
        return id;
    }
    id.mValue = gNoObject[0];
    return id;
}

// the unit the player commands
extern "C" void controllerSetOwnUnit(cPlayerController* self, cWorldObject* object) {
    u8 flag = 0;
    bool armed = false;
    bool attached = false;
    self->mpOwnUnit = reinterpret_cast<cOrderUnit*>(object);
    cOrderUnit* unit = reinterpret_cast<cOrderUnit*>(object);
    if (unit && unitCanFireSelectedWeapon(unit)) {
        attached = true;
    }
    if (attached && unitSelectWeapon(self->mpOwnUnit, 1)->mpInfo) {
        armed = true;
    }
    if (armed && (unitSelectWeapon(self->mpOwnUnit, 1)->mpInfo->mpBulletType->mFlags84 & 0x1000)) {
        flag = 1;
    }
    self->mbBallisticWeapon = flag;
    if (self->mpCamera) {
        reinterpret_cast<cCamera*>(self->mpCamera)->takeLagFrom(reinterpret_cast<cWorldObject*>(unit));
    }
    if (self->mArmy == -1 && unit) {
        self->mArmy = unit->mArmy;
    }
}

extern "C" void controllerStartTransfer(cPlayerController* self, int mode) {
    if (!self->mTransferState) {
        if (!unitFindNearestTransferable(&self->mpOwnUnit->mPosition, self->mArmy)) {
            self->mbNoTransferPoint = 1;
        }
        self->mpTransferPoint = 0;
        self->mTransferMode = mode;
        if (self->mpOwnUnit->isKindOf(&cCapturePoint::sClass)) {
            self->mTransferDelay = 0.0f;
        } else {
            self->mTransferDelay = 2.0f;
        }
        self->mTransferState = 1;
    }
}

extern "C" bool controllerHasBoardDelayElapsed(cPlayerController* self) {
    return gGameTime > 1.5f + self->mBoardPressTime;
}

extern "C" void controllerMarkBoardButtonPress(cPlayerController* self) {
    self->mBoardPressTime = gGameTime;
}

// the free look while the camera follows another unit (x clamped to -0.5..0.2), and the respawn states (0 alive, 1 waiting, 2 out, 3 respawning)
extern "C" int controllerUpdateFreeLookAndRespawn(cPlayerController* self) {
    controllerReleaseUnusableInteraction(self);
    if (cameraOf2(self) && (cameraOf2(self)->mFlags & 8)) {
        f32 rightTurn = inputOf(self, 0x19);
        f32 leftTurn = inputOf(self, 0x18);
        f32 turn = leftTurn - rightTurn;
        f32 down = inputOf(self, 0x14);
        f32 up = inputOf(self, 0x15);
        cameraOf2(self)->mFreeLookOffset.y += 0.05f * (up - down);
        cameraOf2(self)->mFreeLookOffset.x += 0.1f * turn;
        cameraOf2(self)->mFreeLookOffset.x = clampInPlace(cameraOf2(self)->mFreeLookOffset.x, -0.5f, 0.2f);
    }
    int state = self->mTransferState;
    if (state == 0) {
        controllerWarnIncomingMissile(self);
        return self->mTransferState;
    }
    if (state == 1) {
        self->mTransferDelay -= frameTime();
        if (self->mTransferDelay > 0.0f) {
            return state;
        }
        self->mTransferDelay = 0.0f;
        self->mTransferState = 3;
    }
    if (!self->mpTransferPoint) {
        self->mpTransferPoint = unitFindNearestTransferable(&self->mpOwnUnit->mPosition, self->mArmy);
    }
    if (self->mpTransferPoint) {
        self->mbNoTransferPoint = 0;
        if (!hudIsAnyMenuOpen()) {
            bool ready = true;
            if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
                ready = false;
            }
            if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
                ready = false;
            }
            if (!ready) {
                hudSetComponentsRenderEnabled(self->mpHUD, 1, -1);
            }
        }
        if (gLevelSettings->mLevelType == 4) {
            hudSkipPromptSetShowCursor(self->mpHUD, 0);
            self->mpHUD->mRenderOptional = 0;
        }
        if (cameraOf2(self)) {
            cameraOf2(self)->mFlags &= ~8;
        }
        cObjectId point;
        point.mValue = self->mpTransferPoint->mId;
        if (unitTransferPlayerById(self->mpOwnUnit, &point, 1, self->mTransferMode, 1)) {
            self->mLastTransferTime = gGameTime;
            self->mpTransferPoint = 0;
            self->mTransferState = 0;
        }
        self->mbTransferred = 1;
    } else {
        self->mbNoTransferPoint = 1;
        hudSetComponentsRenderEnabled(self->mpHUD, 0, 2);
        hudSetComponentRenderEnabled(self->mpHUD, 1, 1);
        if (gLevelSettings->mLevelType == 4) {
            hudSkipPromptSetShowCursor(self->mpHUD, 1);
        }
        self->mTransferState = 2;
        self->mTransferDelay = 0.0f;
        if (gGame.mIsNetworkGame) {
            hudSetComponentRenderEnabled(self->mpHUD, 0, 1);
            hudSetComponentRenderEnabled(self->mpHUD, 0xC, 1);
            self->mpHUD->mRenderOptional = 1;
            if (self->mbTransferred) {
                hudMenuClose(self->mpHUD->mpMenu, 0, 1);
            }
            self->mpPicked = 0;
            aimOf(self)->mpLockTarget = 0;
            aimSetFrozen(aimOf(self), 1);
            if (!aimOf(self)->mTimer.mFlag) {
                aimOf(self)->mTimer.mpPreviousTarget = self->mTimer.mpTarget;
                self->mTimer.mpTarget = 0;
            }
            self->mActive = 0;
            cNetPlayerUnits* slots = gGame.mpSession->mpPlayerUnits;
            int local = gGame.mpSession->getLocalPlayer();
            cNetObject* partner = slots->getSlotObject(1 - local);
            if (partner && objectIsLive(reinterpret_cast<cObject*>(partner)) && armiesAreAllied(self->mArmy, static_cast<cOrderUnit*>(static_cast<cReflect*>(partner))->mArmy)) {
                cCamera* camera = cameraOf2(self);
                if (camera && camera->mTarget != reinterpret_cast<cWorldObject*>(partner)) {
                    cameraSetTarget(camera, partner, 1, 1);
                    cameraStartStep(camera, 2.0f, reinterpret_cast<cWorldObject*>(partner), 1);
                    camera->mFlags |= 8;
                    self->mCameraSlideTarget = 1.0f;
                    psCopyVec4(&camera->mFreeLookOffset, &gOrigin);
                }
                self->mTransferState = 1;
                self->mTransferDelay = 0.25f;
            }
        }
        self->mbTransferred = 0;
    }
    return self->mTransferState;
}

// lets go of what the player is next to when it can no longer be used
extern "C" void controllerReleaseUnusableInteraction(cPlayerController* self) {
    cOrderUnit* target;
    bool drop = false;
    target = self->mTimer.mpTarget;
    if (self->mpOwnUnit && target) {
        if (itemState2(self, 0x32) && unitArmiesAreEqualOrArmy5(self->mpOwnUnit, target, 0)) {
            bool loaded = false;
            if (target->isKindOf(&cUnitCarrier::sClass)) {
                loaded = target->getSeat(0)->mSeatWeapon != 0;
            }
            if (!target->isKindOf(&cBuildingImp::sClass) || loaded) {
                drop = true;
            }
        }
        if (!target->isKindOf(&cCapturePoint::sClass) && self->mActive &&
            unitOwnersAreAllied(static_cast<cNetObject*>(static_cast<cReflect*>(self->mpOwnUnit)),
                                static_cast<cNetObject*>(static_cast<cReflect*>(target))) &&
            !unitArmiesAreEqualOrArmy5(self->mpOwnUnit, target, 0)) {
            drop = true;
        }
        if (target->part88().getHealth() <= 0.0f) {
            drop = true;
        }
        if (drop) {
            aimOf(self)->mTimer.mFlag = 0;
            self->mTimer.mpTarget = 0;
            aimOf(self)->mTimer.mpPreviousTarget = 0;
            aimOf(self)->mTimer.mTime = 0.0f;
            hudSetReticuleLockTarget(&self->self200(), 0, 0);
        }
    }
}

// the HUD of the player (its optional parts off unless the player's camera is one of the current two)
extern "C" void controllerAttachHUD(cPlayerController* self, cHUD* hud) {
    self->mpHUD = hud;
    cObjectId first = gCurrentCameraIds[0];
    if (reinterpret_cast<cReflect*>(self->mpCamera) != findObject(first)) {
        cObjectId second = gCurrentCameraIds[1];
        if (reinterpret_cast<cReflect*>(self->mpCamera) != findObject(second)) {
            hudSetComponentsRenderEnabled(self->mpHUD, 0, 2);
        }
    }
}

// a unit outside the mission area fades out, walks back toward the nearest boundary zone and fades in
extern "C" void controllerUpdateOutOfBounds(cPlayerController* self) {
    if (!self->mpOwnUnit) {
        return;
    }
    switch (self->mOutOfBoundsState) {
    case 0:
        if (0.0f != self->mOutOfBoundsTime) {
            f32 now = gGameTime;
            if (now > self->mOutOfBoundsTime && gGame.anyViewNotReady() && !self->mFlags178C &&
                !gMissionComplete && self->mpOwnUnit) {
                if (!pathWorldTestTileFlag4(gGame.mpPathWorld, &self->mpOwnUnit->mPosition)) {
                    self->mOutOfBoundsState = 1;
                    f32 now = gGameTime;
                    self->mOutOfBoundsTime = 0.1f + now;
                    cAttachedWeapon* weapon = unitSelectWeapon(self->mpOwnUnit, 1);
                    if (weapon) {
                        weapon->stopFiring();
                    }
                    self->mFlags178C |= 4;
                    self->mpReturnUnit = self->mpOwnUnit;
                } else {
                    self->mOutOfBoundsTime = 0.0f;
                    controllerEnableHoldItems(self);
                }
            }
        }
        break;
    case 1:
        if (gGameTime > self->mOutOfBoundsTime) {
            gCameraManager.fadeOut(1.0f);
            f32 now = gGameTime;
            self->mOutOfBoundsTime = 1.0f + now;
            self->mReturnStep = 2.0f;
            self->mBoundarySearchMargin = 5.64f;
            self->mOutOfBoundsState = 2;
        }
        break;
    case 2:
        if (gGameTime > self->mOutOfBoundsTime) {
            bool done = false;
            if (!(self->mpOwnUnit != self->mpReturnUnit || !(self->mpReturnUnit->part88().getHealth() > 0.0f))) {
                sVector4 position = self->mpReturnUnit->getMoveController()->mMoveWatch.mInBoundsPosition;
                cMapZone* zone = zoneFindMissionBoundaryAround(&position, self->mBoundarySearchMargin);
                if (zone) {
                    sVector4 direction = psSub3(*reinterpret_cast<const sVector4*>(zone->mMatrix.m[3]), position);
                    direction.y = 0.0f;
                    f32 length = psSqrtNewton(psLengthSq3(&direction));
                    if (length > 1e-6f) {
                        f32 scale = 1.0f / length;
                        direction.x *= scale;
                        direction.y *= scale;
                        direction.z *= scale;
                    } else {
                        direction.z = 0.0f;
                        direction.y = 0.0f;
                        direction.x = 0.0f;
                    }
                    f32 z = direction.z;
                    f32 heading = atan2(direction.x, z);
                    cAnimatedModel* model = self->mpOwnUnit->getModel();  // the speed read after mReturnStep
                    f32 step = self->mReturnStep * model->mBoundingRadius;
                    sVector4 move = psScale4XyFirst(direction, step);
                    psAddVec3ToPairs(&position, &move);
                    if (self->mpOwnUnit->findFreePlace(&position, 1, 0, 0.5f * step)) {
                        self->mpOwnUnit->teleport(self->mpOwnUnit, &position, 0, heading);
                        if (pathWorldTestTileFlag4(gGame.mpPathWorld, &self->mpOwnUnit->mPosition)) {
                            done = true;
                        }
                    }
                } else {
                    self->mBoundarySearchMargin += 0.25f;
                    return;
                }
            } else {
                done = true;
            }
            if (done) {
                self->mpReturnUnit = 0;
                self->mOutOfBoundsState = 3;
                self->mOutOfBoundsTime = 1.0f + gGameTime;
                gCameraManager.fadeIn(1.0f);
            } else {
                self->mReturnStep += 0.25f;
            }
        }
        break;
    case 3:
        if (gGameTime > self->mOutOfBoundsTime) {
            self->mFlags178C &= ~4;
            self->mOutOfBoundsState = 0;
            self->mOutOfBoundsTime = 0.0f;
            controllerEnableHoldItems(self);
        }
        break;
    }
}

// the incoming missile the controller keeps: the projectile the id names, or 0
static inline cProjectile* incomingMissile(cObjectId* id) {
    return static_cast<cProjectile*>(static_cast<cWorldObject*>(findObject(*id)));
}

// the warning of the missile that comes at the player's unit
extern "C" void controllerWarnIncomingMissile(cPlayerController* self) {
    u32 lock;
    u8 dodge;
    if (self->mIncomingId != gNoObject[0]) {
        cWorldObject* object = static_cast<cWorldObject*>(findObject(self->mIncoming));
        cProjectile* missile = static_cast<cProjectile*>(object);
        if (missile && (s32)missile->mTarget.mValue == (s32)self->mpOwnUnit->mId) {
            f32 distance = psSqrtNewton(self->mIncomingDistanceSq);
            hudSetMissileWarningFraction(self->mpHUD, projectileGetWarningFraction(missile, distance));
            f32 now = gameGetTime();
            if (now - self->mMissileWarningTime > projectileGetWarningInterval(missile, distance)) {
                sProjectileBase* bullet = missile->mpBullet;
                int message = 0x11;
                lock = bullet->mObjFlags & 0x10001;
                if (lock == 0x10001) {
                    message = 0x13;
                }
                dodge = 0;
                if (lock != 0x10001 && self->mIncomingDistanceSq > bullet->mRollDodgeMin * bullet->mRollDodgeMin &&
                    self->mIncomingDistanceSq < bullet->mRollDodgeMax * bullet->mRollDodgeMax) {
                    dodge = 1;
                }
                hudPlayEventSound(&self->self200(), message);
                hudStartMissileLaunchFlash(self->mpHUD, (missile->mpBullet->mObjFlags & 0x10001) == 0x10001, dodge);
                missile->mbWarningShown = 1;
                self->mMissileWarningTime = now;
            }
            return;
        }
    }
    controllerClearIncomingMissile(self);
}

// a missile at the player's unit is gone
extern "C" void controllerOnMissileGone(cPlayerController* self, cObjectId* id) {
    BOOL lock;
    if ((s32)id->mValue != gNoObject[0]) {
        cWorldObject* object = static_cast<cWorldObject*>(findObject(*id));
        cProjectile* missile = static_cast<cProjectile*>(object);
        lock = (missile->mpBullet->mObjFlags & 0x10001) == 0x10001;
        if (missile->mbWarningShown) {
            hudPlayEventSound(&self->self200(), lock ? 0x14 : 0x12);
        }
        cOrderUnit* unit = self->mpOwnUnit;
        if (unit) {
            sVector4 offset = psSub3(missile->mPosition, unit->mPosition);
            f32 distance = sqrtOf(vecLengthSq(&offset));
            hudStartMissileGoneFlash(self->mpHUD, lock, projectileGetWarningFraction(missile, distance));
        }
        if (self->mIncomingId == (s32)id->mValue) {
            controllerClearIncomingMissile(self);
        }
    }
}

// a missile at the player's unit keeps the nearest one
extern "C" void controllerTrackNearestMissile(cPlayerController* self, cObjectId* id, f32 distanceSq) {
    bool tracking = false;
    if (self->mIncomingId != gNoObject[0]) {
        cProjectile* missile = incomingMissile(&self->mIncoming);
        if (missile && (s32)missile->mTarget.mValue == (s32)self->mpOwnUnit->mId) {
            tracking = true;
        }
    }
    if (!tracking || distanceSq < self->mIncomingDistanceSq) {
        cObjectId nearest = *id;
        self->mIncomingDistanceSq = distanceSq;
        self->mIncoming = nearest;
    }
}

extern "C" void controllerClearIncomingMissile(cPlayerController* self) {
    self->mIncoming.mValue = gNoObject[0];
    self->mIncomingDistanceSq = 1000000.0f;
    self->mMissileWarningTime = 0.0f;
    if (self->mpHUD) {
        hudSetMissileWarningFraction(self->mpHUD, 2.0f);
    }
}

// item 0x3B (state 1, 2 or its axis) sets the flags / read
extern "C" void controllerReadLookModifier(cPlayerController* self) {
    self->mbLookModifierHeld = 0;
    self->mbLookModifierPressed = 0;
    if (itemState1(self, 0x3B)) {
        self->mbLookModifierHeld = 1;
        self->mbLookModifierPressed = 1;
    }
    if (itemState2(self, 0x3B)) {
        self->mbLookModifierHeld = 1;
    }
    if (0.0f != inputOf(self, 0x3B)) {
        self->mbLookModifierHeld = 1;
    }
    if (self->mbForceLookModifier) {
        if (!self->interaction().mbCanUseCursor) {
            self->mAxes[0x3B].mValue = 1.0f;
        }
        self->mbForceLookModifier = 0;
    }
}

extern "C" void controllerForceLookModifier(cPlayerController* self) {
    self->mbForceLookModifier = 1;
}

extern "C" void controllerClearTransfer(cPlayerController* self) {
    self->mpTransferPoint = 0;
    self->mTransferState = 0;
    self->mTransferDelay = 0.0f;
}

extern "C" void controllerEnableHoldItems(cPlayerController* self) {
    self->mItemDisabled[0x2B] = 0;
    self->mItemDisabled[0x2C] = 0;
    self->mItemDisabled[0x6C] = 0;
}

extern "C" void controllerDisableHoldItems(cPlayerController* self) {
    self->mItemDisabled[0x2B] = 1;
    self->mItemDisabled[0x2C] = 1;
    self->mItemDisabled[0x6C] = 1;
}

// |v|^2
static inline f32 lengthSq2(const sVec2& v) {
    return v.x * v.x + v.y * v.y;
}

// a 2D direction scaled to length 1 (0 when it is too short)
static inline void normalize2(sVec2& v) {
    f32 length = squareRoot(lengthSq2(v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
    } else {
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// a 2D direction turned by -angle
static inline void rotate2(sVec2& v, f32 angle) {
    f32 s = sin(-angle);
    f32 c = cos(-angle);
    f32 x = v.x;
    f32 y = v.y;
    v.x = c * x - s * y;
    v.y = s * x + c * y;
}

// the angle from one unit direction to another, signed by their perp-dot (pitchToOffset, turnToOffset)
static inline f32 signedAngle2Fz(const sVec2& from, const sVec2& to) {
    f32 dot = from.y * to.y;
    dot = from.x * to.x + dot;
    f32 angle = acos(clampByOd(dot, -1.0f, 1.0f));
    if (angle) {
        angle = from.y * to.x + -from.x * to.y >= 0.0f ? angle : -angle;
    }
    return angle;
}

// the pitch from the angle to the offset (its horizontal length against its height)
extern "C" f32 pitchToOffset(f32 angle, const sVector4* offset) {
    sVec2 target;
    sVec2 forward;
    target.x = offset->x;
    target.y = offset->z;
    target.x = psSqrtNewtonHalfFirst(lengthSq2(target));
    target.y = offset->y;
    normalize2(target);
    forward.x = 1.0f;
    forward.y = 0.0f;
    rotate2(forward, angle);
    normalize2(forward);
    return signedAngle2Fz(forward, target);
}

// the turn from the angle to the offset (its x and z)
extern "C" f32 turnToOffset(f32 angle, const sVector4* offset) {
    sVec2 target;
    sVec2 forward;
    target.x = offset->x;
    target.y = offset->z;
    normalize2(target);
    forward.x = 0.0f;
    forward.y = 1.0f;
    rotate2(forward, angle);
    normalize2(forward);
    return signedAngle2Fz(forward, target);
}

// each update while the controller has a handle: the look axes from the pointer, the look area, the toggle
extern "C" void controllerUpdateLook(cPlayerController* self) {
    if (self->interaction().mbCanUseCursor) {
        self->mLookIdleTime = 0;
        controllerUpdateLookAxes(self);
        controllerUpdateLookArea(self);
        controllerToggleCursorTargetFlag(self);
    }
}

// a point's x, read again through the inline
static inline f32 xOf(const sVec2& point) { return point.x; }

// the look axes (0x14, 0x15, 0x18, 0x19 and their copies) from where the pointer is in the look area
extern "C" void controllerUpdateLookAxes(cPlayerController* self) {
    if (!controllerStateSetGetCurrent()->itemGate()->keepsLookAxes(self)) {
        f32 upperLeft = self->mLookArea.mUpperLeft;
        f32 upperRight = self->mLookArea.mUpperRight;
        f32 upperTop = self->mLookArea.mUpperTop;
        f32 upperBottom = self->mLookArea.mUpperBottom;
        f32 lowerLeft = self->mLookArea.mLowerLeft;
        f32 lowerRight = self->mLookArea.mLowerRight;
        f32 lowerTop = self->mLookArea.mLowerTop;
        f32 lowerBottom = self->mLookArea.mLowerBottom;
        sVec2 point = controllerGetPointer(self);
        point.x /= 640.0f;
        point.y /= 480.0f;
        if (gWideScreen) {
            f32 scale = 0.75f;
            lowerLeft = 0.5f - (0.5f - lowerLeft) * scale;
            lowerRight = (lowerRight - 0.5f) * scale + 0.5f;
        }
        self->mAxes[0x19].mValue = lookAreaEase(self, point.y, upperTop, lowerTop);
        self->mAxes[0x18].mValue = lookAreaEase(self, point.y, upperBottom, lowerBottom);
        self->mAxes[0x15].mValue = lookAreaEase(self, point.x, upperRight, lowerRight);
        f64 left = lookAreaEase(self, point.x, upperLeft, lowerLeft);
        f32 right;
        f32 top;
        f32 bottom = self->mAxes[0x18].mValue;
        top = self->mAxes[0x19].mValue;
        right = self->mAxes[0x15].mValue;
        self->mAxes[0x14].mValue = left;
        self->mAxes[4].mValue = bottom;
        self->mAxes[5].mValue = top;
        self->mAxes[7].mValue = right;
        self->mAxes[6].mValue = self->mAxes[0x14].mValue;
        self->mAxes[9].mValue = self->mAxes[0x18].mValue;
        self->mAxes[10].mValue = self->mAxes[0x19].mValue;
        self->mAxes[13].mValue = lookAreaEase(self, xOf(point), upperRight, lowerRight);
        self->mAxes[12].mValue = lookAreaEase(self, point.x, upperLeft, lowerLeft);
    }
}

// the look area in use: the unit's scroll region (the advanced one with the advanced controls), between its
// up and down regions by the view's pitch (not for aircraft), and towards the fourth region by the view's mCameraSlide
extern "C" void controllerUpdateLookArea(cPlayerController* self) {
    static f32 sMinPitch = 0.017453292f;
    controllerStateSetGetCurrent()->itemGate()->updateLookArea(self);
    if (self->mpOwnUnit) {
        cRevConScrollRegionBase* region;
        cRevConScrollRegionBase* up;
        cRevConScrollRegionBase* down;
        f32 angleUp;
        f32 angleDown;
        if (self->mRumble == 0) {
            region = self->mpOwnUnit->getInfo()->mRevConScrollRegion;
            up = self->mpOwnUnit->getInfo()->mRevConScrollRegionUp;
            down = self->mpOwnUnit->getInfo()->mRevConScrollRegionDown;
            angleUp = 0.017453292f * self->mpOwnUnit->getInfo()->mRevConCameraAngleUp;
            angleDown = 0.017453292f * self->mpOwnUnit->getInfo()->mRevConCameraAngleDown;
        } else {
            region = self->mpOwnUnit->getInfo()->mRevConScrollRegionAdvanced;
            up = self->mpOwnUnit->getInfo()->mRevConScrollRegionUpAdvanced;
            down = self->mpOwnUnit->getInfo()->mRevConScrollRegionDownAdvanced;
            angleUp = 0.017453292f * self->mpOwnUnit->getInfo()->mRevConCameraAngleUpAdvanced;
            angleDown = 0.017453292f * self->mpOwnUnit->getInfo()->mRevConCameraAngleDownAdvanced;
        }
        if (!region) {
            region = &self->mLookArea194C;
        }
        lookAreaFromRegion(&self->mLookArea, region);
        if (self->mpOwnUnit && self->mpOwnUnit->isKindOf(&cAirVehicle::sClass)) {
            return;
        }
        if (!up) {
            up = &self->mLookArea18E4;
        }
        if (!down) {
            down = &self->mLookArea1918;
        }
        sControllerCameraView* view = self->mpCamera;
        if (view) {
            f32 blend = view->mCameraSlide;
            if (blend < 0.999f) {
                f32 pitch = asin(view->mForward.y);
                if (__fabs(pitch) > sMinPitch) {
                    if (pitch >= 0.0f) {
                        f32 t = pitch / angleUp;
                        t = clampInPlace(t, 0.0f, 1.0f);
                        f32 rest = 1.0f - t;
                        self->mLookArea.mUpperTop = up->mLookAreaUpperTop * t + region->mLookAreaUpperTop * rest;
                        self->mLookArea.mLowerTop = up->mLookAreaLowerTop * t + region->mLookAreaLowerTop * rest;
                        self->mLookArea.mLowerBottom = up->mLookAreaLowerBottom * t + region->mLookAreaLowerBottom * rest;
                        self->mLookArea.mUpperBottom = up->mLookAreaUpperBottom * t + region->mLookAreaUpperBottom * rest;
                    } else {
                        f32 t = pitch / angleDown;
                        t = clampInPlace(t, 0.0f, 1.0f);
                        f32 rest = 1.0f - t;
                        self->mLookArea.mUpperTop = down->mLookAreaUpperTop * t + region->mLookAreaUpperTop * rest;
                        self->mLookArea.mLowerTop = down->mLookAreaLowerTop * t + region->mLookAreaLowerTop * rest;
                        self->mLookArea.mLowerBottom = down->mLookAreaLowerBottom * t + region->mLookAreaLowerBottom * rest;
                        self->mLookArea.mUpperBottom = down->mLookAreaUpperBottom * t + region->mLookAreaUpperBottom * rest;
                    }
                }
                if (blend > 0.0001f) {
                    f32 rest = 1.0 - blend;
                    self->mLookArea.mUpperTop = self->mLookArea1980.mLookAreaUpperTop * blend + self->mLookArea.mUpperTop * rest;
                    self->mLookArea.mLowerTop = self->mLookArea1980.mLookAreaLowerTop * blend + self->mLookArea.mLowerTop * rest;
                    self->mLookArea.mLowerBottom =
                        self->mLookArea1980.mLookAreaLowerBottom * blend + self->mLookArea.mLowerBottom * rest;
                    self->mLookArea.mUpperBottom =
                        self->mLookArea1980.mLookAreaUpperBottom * blend + self->mLookArea.mUpperBottom * rest;
                }
            } else {
                self->mLookArea.mUpperTop = self->mLookArea1980.mLookAreaUpperTop;
                self->mLookArea.mLowerTop = self->mLookArea1980.mLookAreaLowerTop;
                self->mLookArea.mLowerBottom = self->mLookArea1980.mLookAreaLowerBottom;
                self->mLookArea.mUpperBottom = self->mLookArea1980.mLookAreaUpperBottom;
            }
        }
    }
}

// item 0x2E toggles the cursor target's flag when pressed and keeps it while held
extern "C" void controllerToggleCursorTargetFlag(cPlayerController* self) {
    controllerUpdateCursorCommands(self);
    if (controllerIsItemUsable(self, 0x2E)) {
        if (itemState1(self, 0x2E)) {
            cHUDUnitSelector* cursor = self->mpCursorState->mpUnitSelector;
            if (cursor->mbHasTarget) {
                cHUDUnitMarkerGroup* target = cursor->mpHandle->mpTarget;
                int flag;
                if (target) {
                    flag = !target->mbKeepOnScreen;
                    target->mbKeepOnScreen = flag;
                } else {
                    flag = 0;
                }
                self->mToggleSaved = flag;
                self->mToggleHeld = 1;
            } else {
                self->mToggleHeld = 0;
            }
        } else if (itemState2(self, 0x2E) && self->mpCursorState->mpUnitSelector->mbHasTarget && self->mToggleHeld) {
            cHUDUnitMarkerGroup* target = self->mpCursorState->mpUnitSelector->mpHandle->mpTarget;
            u8 flag = self->mToggleSaved;
            if (target) {
                target->mbKeepOnScreen = flag;
            }
        } else {
            self->mToggleHeld = 0;
        }
    }
}

// where x is from b to a (0 to 1), eased by tan(t * pi / 4); a when a and b are the same
extern "C" f32 lookAreaEase(cPlayerController* self, f32 x, f32 a, f32 b) {
    f32 range = a - b;
    if (0.0f != range) {
        f32 t = (x - b) / range;
        t = clampByOd(t, 0.0f, 1.0f);
        return tan(0.5f * (1.5707964f * t));
    }
    return a;
}

// the larger of x and lo, the result still a double
static inline double maxByDifferenceD(f32 x, f32 lo) {
    f32 d = selectDifferenceOf(x, lo);
    return d >= 0.0f ? x : lo;
}

// x kept within lo .. hi, the lower bound first
static inline f32 clampLowFirstBySteps(f32 x, f32 lo, f32 hi) {
    f32 raised = maxByDifferenceD(x, lo);
    return minSelectByReturn(raised, hi);
}

// the pointer in 640 x 480: the pad's pointer (read once per frame, kept inside the safe area outside split
// screen) eased back to the centre after it has been still for a while; half the view's size without a handle
extern "C" sVec2 controllerReadPointer(cPlayerController* self) {
    static sVec2 sPad = {320.0f, 240.0f};
    static u32 sReadFrame;
    sVec2 point;
    if (self->interaction().mbCanUseCursor) {
        if (gHomeMenuUp) {
            self->mPointerFrozenTime = OSGetTime();
        } else {
            void* pad = gPlayerViews[self->mPlayerIndex]->mpHandle;
            if (sReadFrame != gFrameCounter) {
                int enabled = OSDisableInterrupts();
                sPad.x = 0.01f * (640.0f * padReadInput(pad, 0xB));
                sPad.y = 0.01f * (480.0f * padReadInput(pad, 0xC));
                OSRestoreInterrupts(enabled);
                sReadFrame = gFrameCounter;
            }
            if (!gGame.mbFrontend) {
                point.x = clampLowFirstBySteps(sPad.x, 32.0f, 608.0f);
                point.y = clampLowFirstBySteps(sPad.y, 48.0f, 432.0f);
            } else {
                point.x = sPad.x;
                point.y = sPad.y;
            }
            if (sPad.x == point.x && sPad.y == point.y) {
                self->mPointerInAreaTime = OSGetTime();
            }
            if ((f32)(u32)OSTicksToMilliseconds(OSGetTime() - self->mPointerFrozenTime) > 250.0f && (sPad.x != self->mLastPointer.x || sPad.y != self->mLastPointer.y)) {
                self->mPointerMoveTime = OSGetTime();
            }
            self->mLastPointer.x = sPad.x;
            self->mLastPointer.y = sPad.y;
            sVec2 centre;
            f32 start;
            f32 end;
            if (gGame.mbFrontend) {
#if BUILD_VERSION >= BW2_EU
                static const sVec2 sSplitCentre = {320.0f, 350.0f};   // EU: 30 lower
#else
                static const sVec2 sSplitCentre = {320.0f, 320.0f};
#endif
                centre.x = sSplitCentre.x;
                centre.y = sSplitCentre.y;
                start = 30.0f;
                end = 32.0f;
            } else {
                static const sVec2 sCentre = {320.0f, 240.0f};
                centre.x = sCentre.x;
                centre.y = sCentre.y;
                start = 1.5f;
                end = 3.0f;
            }
            u32 still = OSTicksToMilliseconds(OSGetTime() - self->mPointerMoveTime);
            if ((f32)still > 1000.0f * start) {
                f32 t = (0.001f * (f32)still - start) / (end - start);
                t = clampInPlace(t, 0.0f, 1.0f);
                f32 ease = 0.5f * (1.0f + (f32)cos(3.1415927f * t));
                point.x = ease * (point.x - centre.x) + centre.x;
                point.y = ease * (point.y - centre.y) + centre.y;
            }
        }
    } else {
        cViewer* view = self->mPlayerIndex < gNumLocalViews ? gLocalViews[self->mPlayerIndex] : 0;
        f32 width = view->mWidth;
        f32 height = view->mHeight;
        point.x = 0.5f * width;
        point.y = 0.5f * height;
    }
    return point;
}

// the local player's control tuning
sPlayerSettingsValues* gPlayerSettings;

// how visible the pointer is: 1 when it last moved or stopped at the edge, down to 0 over 1.5 s
extern "C" f32 controllerGetPointerAlpha(cPlayerController* self) {
    s64 last = self->mPointerMoveTime;
    if (last < self->mPointerInAreaTime) {
        last = self->mPointerInAreaTime;
    }
    f32 alpha = -(0.001f * (f32)(u32)OSTicksToMilliseconds(OSGetTime() - last) - 1.5f) / 1.5f;
    return clampByOd(alpha, 0.0f, 1.0f);
}

// the pointer in 640 x 480 (the centre while the controller is frozen)
extern "C" sVec2 controllerGetPointer(cPlayerController* self) {
    static sVec2 sPointer = {320.0f, 240.0f};
    if (self->mFlags178C == 0) {
        controllerStateSetGetCurrent()->itemGate()->getPointer(self, &sPointer);
        return sPointer;
    }
    static const sVec2 sCentre = {320.0f, 240.0f};
    return sCentre;
}

extern "C" void controllerUpdateCursorCommands(cPlayerController* self) {
    controllerStateSetGetCurrent()->itemGate()->updateCursorCommands(self);
}

extern "C" void controllerUpdateCursorCommandTimer(cPlayerController* self) {
    if (self->mbSelectionActive && !self->mpHUD->getUnitSelector()->mbCommandIssued) {
        self->mCursorCommandTimer += frameTime();
        controllerStateSetGetCurrent()->itemGate()->issueCursorCommands(self);
    }
}

// the player is invulnerable for the level's transfer time from now
extern "C" void controllerStartInvulnerable(cPlayerController* self) {
    f32 now = gameGetTime();
    self->mInvulnerableUntil = now + gLevelSettings->mTransferInvulnerableTime;
}

// the invulnerable time left
extern "C" f32 controllerGetInvulnerableTime(cPlayerController* self) {
    f32 left = self->mInvulnerableUntil - gameGetTime();
    return maxByDifference(left, 0.0f);
}

extern "C" void controllerPreUpdate(cPlayerController* self) {
}

// a rumble on the player's screen
extern "C" void playerStartRumble(cPlayerController* self, int startStrength, int endStrength, f32 duration) {
    if (self->mpScreen) {
        f32 time = gNoPauseTime;
        viewStartRumble(self->mpScreen, startStrength, endStrength, time, duration, 0);
    }
}

// weak copies, defined here
inline cPlayerControllerBase::~cPlayerControllerBase() {}

inline cRevConScrollRegionBase::~cRevConScrollRegionBase() {}

void cControllerItemGate::adjustAimPoint(cPlayerController* controller, sVector4* point) {
}

void cControllerItemGate::updateCursorCommands(cPlayerController* controller) {
}

void cControllerItemGate::issueCursorCommands(cPlayerController* controller) {
}
