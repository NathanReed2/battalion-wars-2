// cSurfaceVehicleBase and cSurfaceVehicle: the reflection functions, the base constructor, the virtuals, the static initialiser (message node, flags and enum types, reflection statics and property tables).
#include "game/sVector2.h"
#include "game/net/cMsgHandler.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/net/cNetObjectMessage.h"
#include "game/net/cMsgNode.h"
#include "game/cScriptManager.h"
#include "game/msgQueue.h"
#include "game/cSurfaceVehicle.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/sSprite.h"
#include "game/cAnimatedModel.h"
#include "game/cPhysicsObject.h"
#include "game/sNodeTagQuery.h"
#include "game/net/cActionStack.h"
#include "game/net/cRemoteSurfaceVehicleOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/cUnoccupiedOrder.h"
#include "game/net/cOrder.h"
#include "game/cUnitBrain.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/script_calls.h"
#include "game/cWaypoint.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/cJoint.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/unit_inlines.h"
#include "game/cMatrix4x4.h"
#include "game/physics_pose_calls.h"
#include "game/unit_state_calls.h"
#include "game/msl_math_calls.h"
#include "game/gNoObject.h"
#include "game/cWaterVehicle.h"
#include "game/cSurfaceVehicleController.h"
#include "game/sQuaternion.h"
#include "game/cObjectId.h"
#include "game/cObjectIdRef.h"
#include "game/cWorldObject.h"
#include "game/cCamera.h"
#include "game/sExplodeBase.h"
#include "game/cExplosion.h"
#include "game/cWorld.h"
#include "game/frame_time.h"
#include "game/cGroundVehicleSounds.h"
#include "game/net/cNetObjectTable.h"
#include "game/fastSqrt.h"
#include "game/sVectorXZ.h"
#include "game/cSeatBase.h"
#include "game/cWeapon.h"
#include "game/cReflectionManager.h"
#include "game/cHandleBase.h"
#include "game/cEffectManager.h"
#include "game/cAttachPoint.h"
#include "game/net/cOrder.h"
#include "game/cSurfaceVehicleRig.h"
#include "game/sProbeMaterial.h"
#include "game/cSceneRenderer.h"
#include "game/net/cOrderUnit.h"
#include "game/cNodeHierarchy.h"
#include "game/cViewer.h"
#include "game/sControlOrder.h"
#include "game/cMovementController.h"
#include "game/cPolynode.h"
#include "game/cFollowLink.h"
#include "game/cGroundVehicleBase.h"
#include "game/cWaterVehicleBase.h"
#include "game/cDamagedMessage.h"
#include "game/net/sTreeNode.h"
#include "game/cDestroyableMaterial.h"
#include "game/net/cAttachedWeapon.h"
#include "game/sVector4Ret.h"
#include "game/net/cUnitTouchMessage.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/cPlayerController.h"
#include "game/cUnitCarrier.h"
#include "game/cDestroyableObject.h"
#include "game/cCharacter.h"
#include "game/cSceneryCluster.h"
#include "game/sDestroyBase.h"
#include "game/cPickup.h"
#include "game/cCharacterBase.h"
#include "game/cReflectedPhysicsParams.h"
#include "game/net/relation_calls.h"
#include "game/sHeapArena.h"
#include "game/cCompoundFileLoader.h"
#include "game/ReflectObject.h"
#include "game/net/cMsgNode.h"
#include "game/net/cControlTransferMessage.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cSInt16PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumValue.h"
#include "game/cProjectile.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/cUnit.h"
#include "game/cWorldQuadtree.h"
#include "game/cModelInstance.h"
#include "game/eObjtag.h"
#include "game/drawState.h"
#include "game/cInteractionState.h"
#include "game/cArmyAllegiance.h"
#include "game/cImpactTableBase.h"

extern const sQuaternion kQuaternionIdentity;
extern u8 gSurfaceVehicleTypeCount;   // the number of surface vehicle types
extern cSurfaceVehicleBase* gSurfaceVehicleTypes;   // the type table

extern const f32 kNearlyOne;   // the steering's smoothing factor
// The steer angle clamped to +-pi/4
static inline f32 clampSteerAngle(f32 x) {
    f32 d = 0.7853982f - x;
    if (d < 0.0f) {
        x = 0.7853982f;
    }
    d = x - -0.7853982f;
    if (d < 0.0f) {
        x = -0.7853982f;
    }
    return x;
}
extern u8 gAlphaLevel;   // drawState: the draw state's alpha level
extern u8 gDrawPass;   // drawState: the draw pass
extern u8 gDrawLevel;   // drawState
extern u32 gDrawStateFlags;  // sSprite: draw state flags (bit 2 and 4 set around the vehicle's draw passes)
extern cViewer* gCurrentView;
extern f32 kSurfaceVehicleBlastScale;   // 1.2 (defined at the end)
extern f32 gUnitReachMargin;   // 8.0 (defined at the end)
extern cMsgClassId gUnitMsgClassId;   // cUnit: cUnit's handler list

extern "C" {
void unitStartPlayerRumble(cPhysicsObject* unit, f32 strength);
void onLevelLoaded__5cUnitFv(cUnit* unit);                                    // cUnit::onLevelLoaded
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);
void unitSetAngularVelocity(cPhysicsObject* unit, const sVector4* angularVelocity);
void unitSetRotationAngles(cPhysicsObject* unit, const sVector4* angles);
u8 surfaceVehicleSetPlayerBurst(cSurfaceVehicle* unit, int mode);
struct sDriver;
void playerStartRumble(sDriver* driver, int port, u8 amount, f32 duration);
void unitStartDamageFlash(cUnit* unit);
void onAddToWorld__12cUnitCarrierFv(cUnit* unit);
void onRemoveFromWorld__12cUnitCarrierFv(cUnit* unit);
int unitGetPointPosition(cMovingUnit* unit, int index, sVector4* point);
void weaponCopyNodeMatrix(cWeapon* weapon, sMatrix* out);
void onLevelStart__5cUnitFv(cUnit* unit);                                    // cUnit::onLevelStart
int unitHasLocalPlayer(cUnit* unit);                                     // cPlayerSettings
void unitSetDrawColour(cUnit* unit, int);
void* physVehicleWriteWheelMatrixForId(cPhysHandle* handle, const sMatrix* pose, const sMatrix* inverse, u32 tag, void* out);
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*, void*), void* data);
void polynodeSetDisplayListCommand(cPolynode* node, int lines);
int unitIsCommandedByLocalPlayer(void* world, cOrderUnit* object);
void unitClearTargetTables(cOrderUnit* unit);
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
cPlayerController* unitFindLocalPlayer(cOrderUnit* unit);
void waterVehicleAddPushFromUnit(void* movement, cPhysicsObject* other);
int moveIsObjectPickable(cMovementController* controller);
int unitGetOrderRelation(cPhysicsObject* unit, cPhysicsObject* other);
}

REFLECT_SUPER_RESOLVE(cSurfaceVehicleBase)
REFLECT_REGISTER_PROPERTY(cSurfaceVehicleBase)
REFLECT_SUPER_PROPERTIES(cSurfaceVehicleBase)

REFLECT_SAVE(cSurfaceVehicleBase)

REFLECT_ISKINDOF(cSurfaceVehicleBase, cUnitCarrierBase)

REFLECT_RESOLVE(cSurfaceVehicleBase, cUnitCarrierBase)

REFLECT_GET_CLASS(cSurfaceVehicleBase)

REFLECT_PROPERTIES(cSurfaceVehicleBase, cUnitCarrierBase)

REFLECT_SUPER_RESOLVE(cSurfaceVehicle)
REFLECT_REGISTER_PROPERTY(cSurfaceVehicle)
REFLECT_SUPER_PROPERTIES(cSurfaceVehicle)

REFLECT_SAVE(cSurfaceVehicle)

REFLECT_ISKINDOF(cSurfaceVehicle, cVehicle)

REFLECT_RESOLVE(cSurfaceVehicle, cVehicle)

REFLECT_GET_CLASS(cSurfaceVehicle)

REFLECT_PROPERTIES(cSurfaceVehicle, cVehicle)

// ---- static initialiser: the vehicle message handler, the flags and enum types, the reflection statics ----
// The base class's registrar is split into two objects (30 / 26 properties).
template <class M> int msgTypeId();
template <> inline int msgTypeId<cControlTransferMessage>() { return getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId); }

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

s32 gControlTransferMessageTypeId;   // the type id of cControlTransferMessage
s8 gControlTransferMessageTypeIdGuard;    // its guard
cMsgClassId gSurfaceVehicleMsgClassId(&gUnitMsgClassId);   // the vehicle's handler list; its parent is cUnit's list
static cMsgNode<cSurfaceVehicle, cControlTransferMessage> sControlTransferMessageNode(gSurfaceVehicleMsgClassId, &cSurfaceVehicle::onControlTransferMessage);

// string "VehicleFlags": the flags a vehicle type's data can set
static cFlagsDescriptor sVehicleFlags("VehicleFlags",
    cFlagValue("AIUNIT_ALWAYS_STATIC", 0x80) | cFlagValue("AIUNIT_NO_COL_REACTION", 0x100)
    | cFlagValue("AIUNIT_EXPLODE_LAUNCH", 0x2000) | cFlagValue("AIUNIT_ENEMIES_CAN_GET_IN", 0x100000));

REFLECT_STATICS(cSurfaceVehicleBase, cUnitCarrierBase, 0, cTypeLink(0))

// ---- property tables ----
// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// a property whose registered name is not its member's name in our header
#define REFLECT_PROPERTY_NAMED(DefClass, Class, TypeName, Name, Member, Count, ElemSize)                           \
    static DefClass s_##Member(TypeName, Name, Class::registerProperty, offsetof(Class, Member), Count, ElemSize)

REFLECT_REGISTRAR(cSurfaceVehicleBaseRegistrar, sSurfaceVehicleBaseProperties)

inline cSurfaceVehicleBaseRegistrar::cSurfaceVehicleBaseRegistrar() {
    static cPropertyGroup sModels(cFxString("Models"), cFxStringBuf("Model Data"), &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cNodeHierarchyResource, cSurfaceVehicleBase, "cNodeHierarchy", mpModel, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, cSurfaceVehicleBase, "cNodeHierarchy", mpTreadTrackModelLeft, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, cSurfaceVehicleBase, "cNodeHierarchy", mpTreadTrackModelRight, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, cSurfaceVehicleBase, "cNodeHierarchy", mpDeadModel, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mYOffset, 1, 4);
    static cPropertyGroupEnd sModelsEnd;

    static cPropertyGroup sEffects(cFxString("Effects"), cFxStringBuf("Effect Information"), &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cTextureResource, cSurfaceVehicleBase, "cTexture", mpScorchTexture, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mfGroundLightFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mfGroundLightColourSaturation, 1, 4);
    REFLECT_PROPERTY(cTextureResource, cSurfaceVehicleBase, "cTexture", mpTreadBlurTexture, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mfTreadBlurSpeedMin, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mfTreadBlurSpeedMax, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mfTreadUVSpeedMax, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;

    static cPropertyGroup sImpactCollision(cFxString("ImpactCollision"), cFxStringBuf("Collision impacts"),
                                           &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehicleBase, "cImpactTableBase", mSoftCollisionImpacts, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehicleBase, "cImpactTableBase", mHardCollisionImpacts, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mSoftCollisionMinimumSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mHardCollisionMinimumSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mCollisionImpactFrequency, 1, 4);
    static cPropertyGroupEnd sImpactCollisionEnd;

    REFLECT_PROPERTY(cSUInt32PropertyDef, cSurfaceVehicleBase, "sUInt32", mUnitFlags, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", mWpEffectiveRange, 1, 4);

    static cPropertyGroup sHealthAndDamage(cFxString("Health_And_Damage"), cFxStringBuf("Collision and Health"),
                                           &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cSInt8PropertyDef, cSurfaceVehicleBase, "sInt8", mbUseRammingCollisionDamage, 1, 1);
    REFLECT_PROPERTY(cSInt16PropertyDef, cSurfaceVehicleBase, "sInt16", mCollisionDamage, 1, 2);
    REFLECT_PROPERTY(cSInt16PropertyDef, cSurfaceVehicleBase, "sInt16", mRammingCollisionDamage, 1, 2);
    static cPropertyGroupEnd sHealthAndDamageEnd;
}

REFLECT_REGISTRAR_STRIPPED(cSurfaceVehicleBaseRegistrar2, sSurfaceVehicleBaseProperties2)

inline cSurfaceVehicleBaseRegistrar2::cSurfaceVehicleBaseRegistrar2() {
    static cPropertyGroup sSpecialEffects(cFxString("SpecialEffects"), cFxStringBuf("Special Effects"),
                                          &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehicleBase, "sExplodeBase", mExplodeType, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehicleBase, "sExplodeBase", mExplodeTypeUnderwater, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cSurfaceVehicleBase, "cTequilaEffect", mShockWaveEffect, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cSurfaceVehicleBase, "sUInt8", mShockWaveWeapon, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cSurfaceVehicleBase, "sUInt8", mFiringAnimWeapon, 1, 1);
    static cPropertyGroupEnd sSpecialEffectsEnd;

    static cPropertyGroup sCamera(cFxString("Camera"), cFxStringBuf("Camera"), &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mCamPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mCamPos2, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mCamLookPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mCamLookPos2, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mCamCloseUpPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mMultiplayerCamPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mMultiplayerCamLookPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cSurfaceVehicleBase, "sVector4", mPivotOffset, 1, 16);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat32", mLagFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat32", mMaximumCameraSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat32", mCameraRotateFactor, 1, 4);
    static cPropertyGroupEnd sCameraEnd;

    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehicleBase, "cSprite", mUnitSprite, 1, 4);

    static cPropertyGroup sWheelRenderOffsets(cFxString("WRO"), cFxStringBuf("Wheel Render Offsets"),
                                              &cSurfaceVehicleBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", WheelRenderOffset, 12, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", InterpolatorRenderOffset, 10, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehicleBase, "sFloat", IdlerRenderOffset, 4, 4);
    static cPropertyGroupEnd sWheelRenderOffsetsEnd;
}

// string "ePhysicEngineType": the values of cSurfaceVehicle's mPhysEngine (mPhysEngine)
static cEnumDescriptor sPhysicEngineType("ePhysicEngineType",
    cEnumValue("physEngODE", 0) | cEnumValue("physEngAgeia", 1) | cEnumValue("physEngMax", 2));

REFLECT_STATICS(cSurfaceVehicle, cVehicle, 0, cTypeLink(0))

REFLECT_REGISTRAR(cSurfaceVehicleRegistrar, sSurfaceVehicleProperties)

inline cSurfaceVehicleRegistrar::cSurfaceVehicleRegistrar() {
    static cPropertyGroup sPassengers(cFxString("GVehiclePassengers"), cFxStringBuf("Passengers"), &cSurfaceVehicle::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehicle, "cUnit", mPassenger, 10, 4);
    static cPropertyGroupEnd sPassengersEnd;

    REFLECT_PROPERTY_NAMED(cEnumPropertyDef, cSurfaceVehicle, "ePhysicEngineType", "mPhysEngine", mPhysEngine, 1, 4);
}

// The camera block's defaults
inline sSurfaceVehicleCamera::sSurfaceVehicleCamera() {
    mCamPos = gOrigin;
    mCamPos2.x = 0.0f;
    mCamPos2.y = 20.0f;
    mCamPos2.z = -30.0f;
    mCamPos2.w = 1.0f;
    mCamLookPos = gOrigin;
    mCamLookPos2 = gOrigin;
    mCamCloseUpPos.x = 0.5f;
    mCamCloseUpPos.y = 2.1f;
    mCamCloseUpPos.z = -1.0f;
    mCamCloseUpPos.w = 1.0f;
    mMultiplayerCamPos = gOrigin;
    mMultiplayerCamLookPos = gOrigin;
    mMeleeCamPos = gOrigin;
    mMeleeCamLookPos = gOrigin;
    mMeleeCamCloseUpPos = gOrigin;
    mPivotOffset = gOrigin;
    mMeleePivotOffset = gOrigin;
    mCamFocusOffset = gOrigin;
    mLagFactor = 0.1f;
    mMaximumCameraSpeed = 10.0f;
    mCameraRotateFactor = 1.0f;
    mMeleeCameraTimeout = 6.0f;
    mVerticalMovementPitchFactor = 1.0f;
}

cSurfaceVehicleBase::cSurfaceVehicleBase() {
    mpModel = 0;
    mpTreadTrackModelLeft = 0;
    mpTreadTrackModelRight = 0;
    mpDeadModel = 0;
    mYOffset = 0.0f;
    mpScorchTexture = 0;
    mpTreadBlurTexture = 0;
    mpTreadBlurSprite = 0;
    mfTreadBlurSpeedMin = 7.0f;
    mfTreadBlurSpeedMax = 10.0f;
    mfTreadUVSpeedMax = 5.0f;
    mCollideType = 0;
    mCollideWith = 0;
    mExplodeType = 0;
    mExplodeTypeUnderwater = 0;
    mWpEffectiveRange = 0.0f;
    mbUseRammingCollisionDamage = 0;
    mCollisionDamage = 0;
    mRammingCollisionDamage = 100;
    mfGroundLightFactor = 1.0f;
    mfGroundLightColourSaturation = 0.0f;
    mSoftCollisionImpacts = 0;
    mHardCollisionImpacts = 0;
    mSoftCollisionMinimumSpeed = 2.0f;
    mHardCollisionMinimumSpeed = 12.0f;
    mCollisionImpactFrequency = 1.0f;
    mShockWaveEffect = 0;
    mShockWaveWeapon = 0;
    mFiringAnimWeapon = 0;
    for (int i = 0; i < 12; i++) {
        WheelRenderOffset[i] = 0.0f;
    }
    for (int i = 0; i < 10; i++) {
        InterpolatorRenderOffset[i] = 0.0f;
    }
    for (int i = 0; i < 4; i++) {
        IdlerRenderOffset[i] = 0.0f;
    }
}

// whether the sprite reference is in use (either of its two words set)
static inline bool spriteRefInUse(const sNodeSpriteRef* ref) {
    for (int i = 0; i < 2; i++) {
        if ((&ref->mpFirstPart)[i]) {
            return true;
        }
    }
    return false;
}

extern "C" void modelNodeCollectSprite(cModelNode* node, cModelNode* parent, sNodeTagQuery* out) {
    if (!node) {
        return;
    }
    if (!node->mHasSprite) {
        return;
    }
    sNodeSpriteRef* ref = node->mpSprite;
    if (spriteRefInUse(ref)) {
        *reinterpret_cast<sSprite**>(out) = ref->mpSprite;
    }
}

void cSurfaceVehicleBase::onLevelLoaded() {
    cUnitBase::onLevelLoaded();                         // skips cUnitCarrierBase's empty onLevelLoaded
    mUnitFlags &= 0x219B;
    mCollideWith |= 0x801003C0;                       // a flag mask, not an address
    mCollideType = armyGetMask(mArmy) | 0x40;
    if (mpTreadTrackModelLeft && mpTreadBlurTexture) {
        modelNodeTreeWalk(reinterpret_cast<cModelNode*>(mpTreadTrackModelLeft->mpTree), modelNodeCollectSprite, 0, reinterpret_cast<sNodeTagQuery*>(&mpTreadBlurSprite));
    }
    if (mpTreadBlurSprite) {
        spriteSetOverlayTexture(mpTreadBlurSprite, mpTreadBlurTexture);
        spriteSetLayerFlag(mpTreadBlurSprite, 0, 1);
    }
    mShadowFlags |= 2;
}

void cSurfaceVehicle::onPropertyChanged(const cFxString& name, int index) {
    if (name.mpRep == cFxString("Mat").mpRep) {
        mPosition.y = objectProbeGroundHeight(this);
    }
}

// getBody returns the physics body: its transform's rows, then the position row
static inline sTransform* getPose(cSurfaceVehicle* unit) {
    return (sTransform*)unit->getBody();
}

// the order's constructor is inline (FollowWaypoint, scriptBindings, builds it the same way)
inline cFollowWaypointOrderMessage::cFollowWaypointOrderMessage() : mpWaypoint(0), mPos(gOrigin), mScale(1.0f), mbLinkable(0) {}

// the vehicle's start-up (cBuildingImp::onLevelLoaded's counterpart)
void cSurfaceVehicle::onLevelLoaded() {
    unitPlaceOnGround(this, 1);
    onLevelLoaded__5cUnitFv(this);
    cSurfaceVehicleRig::init(reinterpret_cast<int>(this), reinterpret_cast<int>(getSurfaceVehicleBase()));
    unitSetVelocity(reinterpret_cast<cPhysicsObject*>(this), &gOrigin);
    unitSetAngularVelocity(reinterpret_cast<cPhysicsObject*>(this), &gOrigin);
    f32 z = getPose(this)->mMatrix.mRow[2].z;
    f32 heading = atan2(getPose(this)->mMatrix.mRow[2].x, z);
    sVector4 axis(0.0f, heading, 0.0f, 0.0f);
    unitSetRotationAngles(reinterpret_cast<cPhysicsObject*>(this), &axis);
    psCopyVec4HiFirst(&mAimAngles, &mRotationAngles);
    surfaceVehicleResetPhysicsState(this);
    psCopyVec4(&mLastFreePosition, &getPose(this)->mMatrix.mRow[3]);
    mMotionLevel = 0.0f;
    if (getLifeState() == 1) {
        unitActivate(this);
    } else if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, getSurfaceVehicleBase()->mTaggedEffectBase, 0);
    }
    unitStartAction(reinterpret_cast<cUnitBrain*>(mpBrain), createDefaultOrder(0));   // cUnit::mpBrain is the command centre (typed sUnitBrainData in cUnit.h)
    getSeats()->seatPassengers(mPassenger, getSurfaceVehicleBase()->mSeatData);
    if (mStartWaypoint && !mStartWaypoint->isKindOf(&cWaypoint::sClass)) {
        mStartWaypoint = 0;
    }
    if (getSeats()->hasDriver() && mStartWaypoint) {
        cFollowWaypointOrderMessage order;
        order.mpWaypoint = mStartWaypoint;
        order.mPos.x = 0.0f;
        order.mPos.z = 0.0f;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &order, getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId));
    }
    if (getSeats()->isManned()) {
        setLightFlags(7);
    }
    if (mUnitFlags & 0x80) {
        new cGridBlockerPoolEntry(this);
    }
    mMass = getPhysicsController()->getTotalMass();
    if (!(mUnitFlags & 0x100000) || isManned() == 0) {
        unitSetArmy(this, getInfo()->mArmy);
    }
}

void cSurfaceVehicle::onLevelStart() {
    onLevelStart__5cUnitFv(this);
    if (static_cast<cActionStack*>(unitGetActions(this))->mpCurrent && static_cast<cActionStack*>(unitGetActions(this))->mpCurrent->getOrderType() == 1 && !unitHasLocalPlayer(this)) {
        actionStackStopCurrent(static_cast<cActionStack*>(unitGetActions(this)));
        cOrder* orders = createDefaultOrder(0);
        actionStackPushAction(static_cast<cActionStack*>(unitGetActions(this)), orders);
    }
}

cOrder* cSurfaceVehicle::createDefaultOrder(int flag) {
    if (mRemote) {
        return new cRemoteSurfaceVehicleOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    } else if (getSeats() && getSeats()->isManned()) {
        if (flag) {
            cSurfaceVehicleBase* base = getSurfaceVehicleBase();
            return createIdleOrder(base, base->mWpEffectiveRange);
        }
        if (unitHasLocalPlayer(this)) {
            return new cWaitOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0, 0, 0.0f);
        }
        return new cStopAndGuardOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0, &mPosition, getInfo()->mDefensiveRadius);
    }
    return new cUnoccupiedOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));
}

void cSurfaceVehicle::onPlayerLeaving() {
}

void cSurfaceVehicle::onPlayerEntered() {
}

// the wheel records' motion cleared in a loop
extern "C" void surfaceVehicleResetPhysicsState(cSurfaceVehicle* unit) {
    unit->getPhysicsController()->attach(reinterpret_cast<cPhysicsObject*>(unit));
    unitSetModel(unit, 1, unit->getTypeFlags(), 0);
    unit->initSeats(unit->getSurfaceVehicleBase()->mSeatData);
    u32 flags = unit->mFlags;
    unit->mFlags = flags & ~0x1000;
    if (flags & 0x80) {
        unit->mFlags |= 0x1200;
    }
    unit->mFlags |= 0x100;
    u32 typeFlags = unit->getSurfaceVehicleBase()->mUnitFlags;
    unit->mUnitFlags |= typeFlags;
    psCopyMtx44(unit->spawnMatrix.m, &unit->mRight);
    unit->State = 1;
    unit->mLifePhase = -1;
    unit->mLastImpactTime = 0.0f;
    if (unit->mpAttachPoints) {
        for (int i = 0; i < 12; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mWheels[i];
            point->mSpinSpeed = 0.0f;
            point->mSpinAngle = 0.0f;
            point->mSuspensionOffset = 0.0f;
        }
    }
    unit->mThrottle = 0.0f;
    unit->mSteerInput = 0.0f;
    unit->mBarrelAimAngle = 0.0f;
}

// the model's node tags of the wheels and of the interpolators (one character each)
u8 sWheelTags[12] = {'a', 'c', 'd', 'e', 'f', 'g', 'h', 'j', 'k', 'l', 'm', 'n'};
// 10 tags and the terminator
u8 sInterpolatorTags[] = "opqrstuvwx";

// drawTreads: per side the pairs (tag in the vehicle's tree, tag in the tread model) of the nodes the tread model follows
u8 sLeftTreadTags[24] = {0x61, 0x9E, 0x6F, 0x9F, 0x63, 0xA0, 0x70, 0xA1, 0x64, 0xA2, 0x71, 0xA3, 0x65, 0xA4, 0x72, 0xFB, 0x66, 0xFC, 0x73, 0xFD, 0x67, 0xFE, 0, 0};
u8 sRightTreadTags[24] = {0x68, 0xA5, 0x74, 0xA6, 0x6A, 0xA7, 0x75, 0xA8, 0x6B, 0xA9, 0x76, 0xAA, 0x6C, 0xAB, 0x77, 0xF7, 0x6D, 0xF8, 0x78, 0xF9, 0x6E, 0xFA, 0, 0};

// the attachment records are allocated when the first node is found
#define ALLOCATE_ATTACH_RECORDS()                                  \
    mpAttachPoints = static_cast<sVehicleAttachPoints*>(heapAlloc(0x6A8, 2, 10));   \
    memset(mpAttachPoints, 0, 0x6A8);

// the radius of the node's box and the motion cleared
#define FILL_ATTACH_SHAPE(point, node)                                                                  \
    (point)->mRadius = std::fabs(0.5f * ((node)->mpInfo->mBox.mMax.y - (node)->mpInfo->mBox.mMin.y)); \
    (point)->mSpinSpeed = 0.0f;                                                                             \
    (point)->mSpinAngle = 0.0f;                                                                             \
    (point)->mSuspensionOffset = 0.0f;

// fills a record from the node: its position and shape
#define FILL_ATTACH_RECORD(point, node)               \
    (point)->mpNode = (node);                         \
    psCopyVec4(&(point)->mPosition, &(node)->mLocalPosition); \
    FILL_ATTACH_SHAPE(point, node)

// the model's tree
#define MODEL_ROOT() reinterpret_cast<cJoint*>(mpModel->mpNode)

// the records of the wheels (tags a-n), interpolators (o-x) and the chains of nodes tagged 0x79-0x7C
void cSurfaceVehicle::onModelSet() {
    u32 third;
    u32 fourth;
    u32 i;
    u32 first;
    u32 second;
    if (mpAttachPoints) {
        memset(mpAttachPoints, 0, 0x6A8);
        surfaceVehicleCreateTreadModels(this);
    }
    if (!(mFlags & 0x100000)) {
        mFlags |= 0x20000;
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&gIdentityMatrix));
        refreshModelPlacement(0);
        for (u32 i = 0; i < 12; i++) {
            if (sWheelTags[i] != 0) {
                u8 alternate = 0;
                cJoint* node = jointFindByKind(MODEL_ROOT(), sWheelTags[i], 0);
                if (!node && (u32)sWheelTags[i] == 'a') {
                    node = jointFindByKind(MODEL_ROOT(), 'b', 0);
                    if (node) {
                        alternate = 1;
                    }
                }
                if (!node && (u32)sWheelTags[i] == 'h') {
                    node = jointFindByKind(MODEL_ROOT(), 'i', 0);
                    if (node) {
                        alternate = 1;
                    }
                }
                if (node) {
                    if (!mpAttachPoints) {
                        ALLOCATE_ATTACH_RECORDS()
                        surfaceVehicleCreateTreadModels(this);
                    }
                    sAttachPoint* point = &mpAttachPoints->mWheels[i];
                    point->mpNode = node;
                    psCopyVec4(&point->mLocalPosition, &node->mLocalPosition);
                    psCopyVec4(&point->mPosition, &node->mLocalPosition);
                    FILL_ATTACH_SHAPE(point, node)
                    point->mAlternate = alternate;
                    if (alternate) {
                        mpAttachPoints->mAlternateWheels++;
                    }
                    point->mHeight = node->mLocalPosition.y;
                    if (node->mTransform.mRow[3].z < mpAttachPoints->mRearWheelZ) {
                        mpAttachPoints->mRearWheelZ = node->mTransform.mRow[3].z;
                        mpAttachPoints->mRearProbeOffsetY = point->mRadius - node->mLocalPosition.y;
                        if (mpAttachPoints->mpTreadModelRoot) {
                            mpAttachPoints->mRearProbeOffsetY += 0.2f;
                        }
                    }
                    if (node->mTransform.mRow[3].z > mpAttachPoints->mFrontWheelZ) {
                        mpAttachPoints->mFrontWheelZ = node->mTransform.mRow[3].z;
                        mpAttachPoints->mFrontProbeOffsetY = point->mRadius - node->mLocalPosition.y;
                        if (mpAttachPoints->mpTreadModelRoot) {
                            mpAttachPoints->mFrontProbeOffsetY += 0.2f;
                        }
                    }
                    mpAttachPoints->mWheelCount++;
                }
            }
        }
        for (i = 0; i < 10; i++) {
            if (sInterpolatorTags[i] != 0) {
                cJoint* node = jointFindByKind(MODEL_ROOT(), sInterpolatorTags[i], 0);
                if (node) {
                    if (!mpAttachPoints) {
                        ALLOCATE_ATTACH_RECORDS()
                    }
                    sAttachPoint* point = &mpAttachPoints->mInterpolators[i];
                    FILL_ATTACH_RECORD(point, node)
                    point->mHeight = node->mLocalPosition.y;
                    mpAttachPoints->mInterpolatorCount++;
                }
            }
        }
        if (mpAttachPoints) {
            mpAttachPoints->mExtraCount = 0;
        }
        first = 0;
        second = 0;
        cJoint* node = jointTreeFindByKind(MODEL_ROOT(), 0x79, 0, 0);
        if (node) {
            first = 1;
        } else {
            node = jointTreeFindByKind(MODEL_ROOT(), 0x7A, 0, 0);
            if (node) {
                second = 1;
            }
        }
        while (node) {
            if (!mpAttachPoints) {
                ALLOCATE_ATTACH_RECORDS()
            }
            sAttachPoint* point = &mpAttachPoints->mExtra[mpAttachPoints->mExtraCount];
            FILL_ATTACH_RECORD(point, node)
            point->mHeight = node->mLocalPosition.y;
            mpAttachPoints->mExtraCount++;
            node = jointTreeFindByKind(MODEL_ROOT(), 0x79, (u8)first, 0);
            if (node) {
                first++;
            } else {
                node = jointTreeFindByKind(MODEL_ROOT(), 0x7A, (u8)second, 0);
                if (node) {
                    second++;
                }
            }
        }
        third = 0;
        fourth = 0;
        node = jointTreeFindByKind(MODEL_ROOT(), 0x7B, 0, 0);
        if (node) {
            third = 1;
        } else {
            node = jointTreeFindByKind(MODEL_ROOT(), 0x7C, 0, 0);
            if (node) {
                fourth = 1;
            }
        }
        while (node) {
            if (!mpAttachPoints) {
                ALLOCATE_ATTACH_RECORDS()
            }
            sAttachPoint* point = &mpAttachPoints->mExtra[mpAttachPoints->mExtraCount];
            FILL_ATTACH_RECORD(point, node)
            point->mHeight = node->mLocalPosition.y;
            mpAttachPoints->mExtraCount++;
            node = jointTreeFindByKind(MODEL_ROOT(), 0x7B, (u8)third, 0);
            if (node) {
                third++;
            } else {
                node = jointTreeFindByKind(MODEL_ROOT(), 0x7C, (u8)fourth, 0);
                if (node) {
                    fourth++;
                }
            }
        }
        if (mpAttachPoints) {
            if (mpAttachPoints->mRearWheelZ < 0.0f && mpAttachPoints->mFrontWheelZ > 0.0f) {
                mpAttachPoints->mFlags684 |= 1;
                if (mpAttachPoints->mFrontWheelZ - mpAttachPoints->mRearWheelZ > 50.0f) {
                    mpAttachPoints->mFlags684 |= 2;
                }
            }
        }
    }
}

// the node's rotation (x, y, z, w)
static inline sQuaternion& rotationOf(sContactNode* node) {
    return *reinterpret_cast<sQuaternion*>(&node->mRotationX);
}

// the wheel nodes' rotation at rest
static inline void resetRotation(sContactNode* node) {
    rotationOf(node).x = kQuaternionIdentity.x;
    rotationOf(node).y = kQuaternionIdentity.y;
    rotationOf(node).z = kQuaternionIdentity.z;
    rotationOf(node).w = kQuaternionIdentity.w;
}

// multiplies the node's rotation by a turn about x (the wheel's spin)
static inline void spinAboutX(sContactNode* node, f32 angle) {
    f32 s;
    f32 c;
    f32 half = angle / 2.0f;
    sQuaternion q = rotationOf(node);
    c = cos(half);
    s = sin(half);
    rotationOf(node).x = q.w * s + q.x * c;
    rotationOf(node).y = q.y * c + q.z * s;
    rotationOf(node).z = q.z * c - q.y * s;
    rotationOf(node).w = q.w * c - q.x * s;
}

static inline f32 minimum(f32 a, f32 b) {
    return b >= a ? a : b;
}

static inline f32 maximum(f32 a, f32 b) {
    return a >= b ? a : b;
}

// the lower half of the clamp
static inline f32 atLeast(f32 x, f32 lo) {
    return (x - lo) >= 0.0f ? x : lo;
}

// the node's rotation turned about y (the steered wheels)
static inline void steerAboutY(sContactNode* node, f32 steer) {
    sQuaternion q = rotationOf(node);
    f32 c = cos(steer / 2.0f);
    f32 s = sin(steer / 2.0f);
    rotationOf(node).x = q.x * c - q.z * s;
    rotationOf(node).y = q.w * s + q.y * c;
    rotationOf(node).z = q.z * c + q.x * s;
    rotationOf(node).w = q.w * c - q.y * s;
}

// the axis divided by the scale, zero when the scale is tiny
static inline void divideAxis(sVector4* axis, f32 scale) {
    if (scale > 1.0e-6f) {
        f32 inverse = 1.0f / scale;
        axis->x *= inverse;
        axis->y *= inverse;
        axis->z *= inverse;
    } else {
        axis->x = axis->y = axis->z = 0.0f;
    }
}

// the sum of two positions made their average
static inline void averageOfTwo(sVector4* sum) {
    f32 count = 2.0f;
    divideAxis(sum, count);
}

extern "C" void surfaceVehicleRollWheel(cSurfaceVehicle* unit, f32 distance, f32 steer, sAttachPoint* point, int index) {
    point->mSpinAngle += distance / point->mRadius;
    sContactNode* node = point->mpNode;
    point->mSpinAngle = fmod(point->mSpinAngle, 6.2831855f);
    resetRotation(node);
    if (point->mAlternate) {
        steerAboutY(node, steer);
    }
    spinAboutX(node, point->mSpinAngle);
}

extern "C" void surfaceVehicleUpdateWheelNodes(cSurfaceVehicle* unit) {
    u8 i;
    f32 steer = 0.0f;
    f32 frame = gFrameTime;
    f32 distance = unit->mLocalVelocity.z * frame;
    if (unit->mUpdateLod != 0 || (unit->mpAttachPoints->mWheelCount == 0 && unit->mpAttachPoints->mpTreadModelRoot == 0)) {
        return;
    }
    if (unit->getPhysicsController()->mFlag1C && unit->getPhysicsController()->mpHandle) {
        cPhysHandle* handle = unit->getPhysicsController()->mpHandle;
        sContactNode* node;
        sMatrix pose;
        sVector4 inverse[4];
        if (handle) {
            physicsHandleGetPoseMatrix(handle, &pose);
            invertRigid(inverse, pose.mRow);
        } else {
            psCopyMtx44(inverse, &gIdentityMatrix);
        }
        for (i = 0; i < 10; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mInterpolators[i];
            if (point->mpNode) {
                u8 first;
                u8 second;
                f32 speed;
                if (i < 5) {
                    first = i;
                    second = i + 1;
                    speed = unit->getPhysicsController()->mTrackSpeedA;
                } else {
                    first = i + 1;
                    second = i + 2;
                    speed = unit->getPhysicsController()->mTrackSpeedB;
                }
                sAttachPoint* wheelA = &unit->mpAttachPoints->mWheels[first];
                sAttachPoint* wheelB = &unit->mpAttachPoints->mWheels[second];
                if (wheelA && wheelB) {
                    // the node between the two wheels: their positions averaged
                    sContactNode* nodeA = wheelA->mpNode;
                    node = wheelB->mpNode;
                    sVector4 sum = psAdd3(nodeA->mLocalPosition, node->mLocalPosition);
                    node = point->mpNode;
                    psCopyVec4(&node->mLocalPosition, &sum);
                    averageOfTwo(&node->mLocalPosition);
                } else {
                    psCopyVec4(&point->mpNode->mLocalPosition, &point->mPosition);
                }
                point->mpNode->mLocalPosition.w = 1.0f;
                point->mSpinAngle += speed * gFrameTime / point->mRadius;
                if (point->mSpinAngle < 0.0f) {
                    point->mSpinAngle += 6.2831855f;
                } else if (point->mSpinAngle > 6.2831855f) {
                    point->mSpinAngle -= 6.2831855f;
                }
                resetRotation(point->mpNode);
                spinAboutX(point->mpNode, point->mSpinAngle);
            }
        }
        for (i = 0; i < unit->mpAttachPoints->mExtraCount; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mExtra[i];
            if (point->mpNode && point->mpNode->mpInfo) {
                f32 speed;
                if (point->mpNode->mpInfo->mKind == 0x79) {
                    speed = unit->getPhysicsController()->mTrackSpeedA;
                } else {
                    speed = unit->getPhysicsController()->mTrackSpeedB;
                }
                point->mSpinAngle += speed * gFrameTime / point->mRadius;
                if (point->mSpinAngle < 0.0f) {
                    point->mSpinAngle += 6.2831855f;
                } else if (point->mSpinAngle >= 6.2831855f) {
                    point->mSpinAngle -= 6.2831855f;
                }
                resetRotation(point->mpNode);
                node = point->mpNode;
                spinAboutX(node, point->mSpinAngle);
            }
        }
    } else {
        if (unit->mpAttachPoints->mAlternateWheels != 0) {
            steer = 0.0f;
            if (unit->getPhysicsController()->getParams()->maxTurnRate) {
                f32 rate = unit->getSurfaceController()->mTurnRate;
                steer = rate / unit->getPhysicsController()->getParams()->maxTurnRate;
                f32 angle = steer * 0.7853982f;
                steer = clampByOd(angle, -0.7853982f, 0.7853982f);
                if (steer < 0.0f) {
                    steer += 6.2831855f;
                }
            }
        }
        for (i = 0; i < 12; i++) {
            if (unit->mpAttachPoints->mWheels[i].mpNode) {
                surfaceVehicleRollWheel(unit, distance, steer, &unit->mpAttachPoints->mWheels[i], i);
            }
        }
        if (unit->mRemote) {
            for (i = 0; i < 4; i++) {
                sAttachPoint* point = &unit->mpAttachPoints->mExtra[i];
                if (point->mpNode) {
                    surfaceVehicleRollWheel(unit, distance, steer, point, i);
                }
            }
            for (i = 0; i < 10; i++) {
                sAttachPoint* point = &unit->mpAttachPoints->mInterpolators[i];
                if (point->mpNode) {
                    surfaceVehicleRollWheel(unit, distance, steer, point, i);
                }
            }
        }
    }
    surfaceVehicleUpdateTreadUvOffsets(unit);
}

// puts the unit in a seat (cBuildingImp::unloadSeat's counterpart)
cObjectIdRef cSurfaceVehicle::unloadSeat(u8 seat, const sVector3* position, f32 unused, u8 send) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    cUnit* unit = removeUnitFromSeat(seat);
    if (unit) {
        result.mValue = unit->mId;
        unit->exitCarrier(this, seat, position, 0.0f);
        mSeatRefreshTimer = 0.1f;
        if (gGame.mIsNetworkGame && send) {
            gGame.mpSession->mpMessages->sendSlotVacateForUnit((cNetObject*)unit, (cNetObject*)this, seat, (mMaterialFlags >> 6) & 1);
        }
    }
    return result;
}

// the wreck flags, read where they are used
static inline u32 flags5F4Of(const cSurfaceVehicle* vehicle) {
    return vehicle->mFlags5F4;
}

// a point through a matrix
static inline void transformPoint(sVector4* out, const sVector4* p, const sVector4* matrix) {
    psXformPointXyLow(out, p, matrix);
}

// a point seen from the frame of a matrix (the inverse and the turn as inlines of their own)
static inline void pointToFrameOf(sVector4* out, const sVector4* p, const sMatrix* frame) {
    sVector4 inverse[4];
    invertRigidCut(inverse, frame->mRow);
    transformPoint(out, p, inverse);
}

// the unit leaves play; when the wreck's flag is set, the other unit's position in this unit's frame steers the controller
void cSurfaceVehicle::onKilled(cUnit* a, int b, int c) {
    tileMarkerClearApplied(&mCache200);
    if (mpSound) {
        mpSound->stopSounds();
    }
    if (flags5F4Of(this) & 0x02000000) {
        mFlags5F4 |= 0x04000000;
        cUnit* other = a;
        if (other) {
            const sVector4& p = reinterpret_cast<sTransform*>(other->getBody())->mMatrix.mRow[3];
            sVector4 local;
            pointToFrameOf(&local, &p, reinterpret_cast<const sMatrix*>(&mRight));
            sVector2 steer(-local.x, -local.z);
            cSurfaceVehicleController* controller = getSurfaceController();
            controller->mSteer364 = steer.x;
            controller->mSteer368 = steer.y;
        }
    }
    onKilled__5cUnitFP5cUnitii(this, a, b, c);
}

// the wreck: the first call sets up the dead model and the explosion; then it rolls to a stop (the controller's
// timer or the speed) and the unit is finished
int cSurfaceVehicle::updateDying() {
    unitUpdateDeathScoreEffect(this);
    int finished = 0;
    f32 time;
    if (!(mStateFlags & 4)) {
        if (!(mStateFlags & 2)) {
            if (getSurfaceVehicleBase()->mpDeadModel) {
                unitSetModel(this, 3, 0, 0);
                getPose(this)->mMatrix.mRow[3].y = objectProbeGroundHeight(this);
                worldPlaceModel(gWorld, mpModel, &mRight, 1);
            }
            mStateFlags |= 2;
            setMaterialFlags(2);
        }
        if (getSurfaceVehicleBase()->mExplodeType) {
            if (mpAttachPoints) {
                mpAttachPoints->mWheels[0].mpNode = 0;
                mpAttachPoints->mWheels[1].mpNode = 0;
                mpAttachPoints->mWheels[2].mpNode = 0;
                mpAttachPoints->mWheels[3].mpNode = 0;
                mpAttachPoints->mWheels[4].mpNode = 0;
                mpAttachPoints->mWheels[5].mpNode = 0;
                mpAttachPoints->mWheels[6].mpNode = 0;
                mpAttachPoints->mWheels[7].mpNode = 0;
                mpAttachPoints->mWheels[8].mpNode = 0;
                mpAttachPoints->mWheels[9].mpNode = 0;
                mpAttachPoints->mWheels[10].mpNode = 0;
                mpAttachPoints->mWheels[11].mpNode = 0;
                mpAttachPoints->mAlternateWheels = 0;
                mpAttachPoints->mWheelCount = 0;
                mpAttachPoints->mFlags684 = 0;
                mpAttachPoints->mpTreadModelRoot = 0;
                mpAttachPoints->mSteerAngle = 0.0f;
            }
            sMatrix transform = *reinterpret_cast<const sMatrix*>(&mRight);
            transform.mRow[3].y += 0.1f;
            sExplodeBase* explode = getSurfaceVehicleBase()->mExplodeType;
            if (isKindOf(&cWaterVehicle::sClass)) {
                cWaterVehicle* water = static_cast<cWaterVehicle*>(this);
                water->mSinkTilt = 0.0f;
                if (water->mSubmerged > 0.9f) {
                    explode = getSurfaceVehicleBase()->mExplodeTypeUnderwater;
                }
            }
            cWorldObject* started = 0;
            if (explode) {
                cObjectId owner;
                owner.mValue = mId;
                started = explosionSpawn(explode, &transform, this, 0, &owner, 0, 0, 0.0f);
            }
            if (started && (mFlags5F4 & 0x04000000)) {
                if (explosionChainDamageDelay(started, &time)) {
                    f32 delay = minByDifference(time, 4.0f);
                    mFlags5F4 |= 0x10000000;
                    mWreckTimer = delay;
                }
            }
        }
        mStateFlags |= 4;
    }
    if (mFlags5F4 & 0x04000000) {
        if (mFlags5F4 & 0x10000000) {
            f32 frame = gFrameTime;
            mWreckTimer -= frame;
            if (mWreckTimer <= 0.0f) {
                mFlags5F4 = flags5F4Of(this) & ~0x10000000;
            }
            sVector4 slowed = psScale4(mVelocity, 0.99f);
            unitSetVelocity(reinterpret_cast<cPhysicsObject*>(this), &slowed);
            steerSetDriveSpeed(getSurfaceController(), 0.0f);
        } else {
            if (!(mFlags5F4 & 0x08000000)) {
                getPhysicsController()->tumble();
                mWreckTimer = 10.0f;
            }
            getPhysicsController()->updateTumble();
            worldPlaceModel(gWorld, mpModel, &mRight, 1);
            if (mFlags5F4 & 0x20000000) {
                finished = 1;
            }
        }
    } else {
        sVector4 damped = scaled(mLocalVelocity, 0.98f);
        copyVector(&mLocalVelocity, &damped);
        sVector4 slowed = scaled(mVelocity, 0.98f);
        unitSetVelocity(reinterpret_cast<cPhysicsObject*>(this), &slowed);
        getSurfaceController()->stop();
        f32 speed = mSpeed;
        cSurfaceVehicleController* controller = getSurfaceController();
        u32 mode = controller->mGoal.mMode;
        if (speed < 1.0f || mode <= 1) {
            finished = 1;
        }
    }
    mFlags |= 0x60000;
    if (finished) {
        psCopyVec4HiFirst(&mLocalVelocity, &gOrigin);
        mSpeed = 0.0f;
        if (mStateFlags & 6) {
            surfaceVehicleStopWeaponsAndSound(this);
            if (mpSound) {
                mpSound->stopSounds();
            }
            return 1;
        }
    }
    return 0;
}

// fades the wreck out over the base's decay time
void cSurfaceVehicle::updateDead() {
    unitUpdateDeathScoreEffect(this);
    if (!(mFlags & 0x1000)) {
        if (getSurfaceVehicleBase()->mDeadModelDecayTime > 0.0f) {
            f32 step = gFrameTime;
            mFadeTimer += step;
            if (mFadeTimer < getSurfaceVehicleBase()->mDeadModelDecayTime) {
                f32 decay = getSurfaceVehicleBase()->mDeadModelDecayTime;
                u32 level = (u8)(int)(255.0f * (getSurfaceVehicleBase()->mDeadModelDecayTime - mFadeTimer) / decay);
                mAlpha = level;
                if (mpModel && mAlpha < 200.0f) {
                    modelSetShapeFlags(mpModel, 0);
                }
            } else {
                mAlpha = 0.0f;
                unitReleaseShadow(this);
                mFlags |= 0x1000;
            }
        }
    }
}

// (cBuilding::revive's counterpart)
void cSurfaceVehicle::revive(int revive) {
    cUnit::revive(revive);
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
        unitSetModel(this, 1, getTypeFlags(), 0);
        initSeats(getSurfaceVehicleBase()->mSeatData);
        attachTaggedEffects(this, mpModel->mpNode, getSurfaceVehicleBase()->mTaggedEffectBase, 0);
    }
}

u32 cSurfaceVehicle::getTouchShapeMask() {
    return getSurfaceVehicleBase()->mCollideWith;
}

// a hit (mEvasionCooldown <= 0.3) turns the heading by 30-60 degrees and sets mEvasionCooldown to 1 + rand(0.5); may start the evasion flag
void cSurfaceVehicle::onDamaged(f32 damage, cReflect* attacker, int) {
    f32 s;
    f32 x;
    u32 modelFlags = mpModel->mFlags;
    unitStartDamageFlash(this);
    if ((modelFlags & 0x3C) && damage && (mUnitFlags & 0x8000) && mEvasionCooldown <= 0.3f) {
        sVectorXZ heading;
        heading.x = getPose(this)->mMatrix.mRow[2].x;
        heading.z = getPose(this)->mMatrix.mRow[2].z;
        f32 lengthSq = heading.x * heading.x + heading.z * heading.z;
        f32 length = psSqrtNewtonHalfFirst(lengthSq);
        if (length) {
            f32 inverse = 1.0f / length;
            heading.x *= inverse;
            heading.z *= inverse;
        } else {
            heading.x = 0.0f;
            heading.z = 1.0f;
        }
        f32 angle = 0.5235988f + randomFloatBelow(0.5235988f);
        if (0.5f - randomFloatBelow(1.0f) < 0.0f) {
            angle = -angle;
        }
        s = sin(angle);
        f32 c = cos(angle);
        x = heading.x;
        f32 z = heading.z;
        heading.x = c * x - s * z;
        heading.z = s * x + c * z;
        cSurfaceVehicleController* controller = getSurfaceController();
        controller->mSteer364 = heading.x;
        controller->mSteer368 = heading.z;
        mEvasionCooldown = 1.0f + randomFloatBelow(0.5f);
    }
    unitStartPlayerRumble(reinterpret_cast<cPhysicsObject*>(this), damage);
    if (getMaterial()->getHealth() <= 0.0f && attacker && (mUnitFlags & 0x2000)) {
        if (attacker->isKindOf(&cProjectile::sClass) || attacker->isKindOf(&sClass__10cExplosion)) {
            if (damage > 80.0f && damage > (f32)(getMaxHealth() / 10)) {
                mFlags5F4 |= 0x02000000;
            }
        } else if (damage > 100.0f) {
            if (damage > (f32)(getMaxHealth() / 10) && randomFloatBelow(1.0f) < 0.25f) {
                mFlags5F4 |= 0x02000000;
            }
        }
    }
    if (getMaterial()->getHealth() <= 0.0f && mpSound) {
        mpSound->playKilled(&getPose(this)->mMatrix.mRow[3]);
    }
}

// the unit starts (or leaves a wreck) with the flags cleared and its model reset
void cSurfaceVehicle::onAddToWorld() {
    mFlags5F4 = 0;
    mFlags5F4 |= 0x10;
    if (getPhysicsController()->getParams()->buoyancy > 0.0f) {
        mFlags5F4 |= 4;
    }
    sVectorXZ forward;
    forward.x = 0.0f;
    forward.z = 1.0f;
    cSurfaceVehicleController* controller = getSurfaceController();
    controller->mSteer364 = forward.x;
    controller->mSteer368 = forward.z;
    mWreckTimer = 0.0f;
    modelSetShapeFlags(mpModel, getSurfaceVehicleBase()->mCollideType);
    if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, getSurfaceVehicleBase()->mTaggedEffectBase, 0);
    }
    onAddToWorld__12cUnitCarrierFv(this);
}

void cSurfaceVehicle::onRemoveFromWorld() {
    if (getPhysicsController()) {
        getPhysicsController()->release();
    }
    if (mpSound) {
        mpSound->stopSounds();
    }
    tileMarkerClearApplied(&mCache200);
    onRemoveFromWorld__12cUnitCarrierFv(this);
}

void cSurfaceVehicle::getSpawnPlacement(sVector4* matrix) {
    matrix[3].y = objectProbeGroundHeight(this);
}

extern "C" void surfaceVehicleUpdateMotionLevels(cSurfaceVehicle* unit) {
    if (unit->mMotionTimer == 0.0f) {
        if (unit->hasDriver()) {
            unit->mMotionTimer = 0.5f;
        } else {
            unit->mMotionTimer = -3.0f;
        }
    }
    if (unit->hasDriver()) {
        f32 timer = unit->mMotionTimer;
        if (timer >= 0.5f) {
            unit->mPowerLevel = 1.0f;
        } else if (timer >= 0.0f) {
            timer += gFrameTime;
            unit->mMotionTimer = timer;
            f32 wave = sin(7.0f * (3.1415927f * timer));
            unit->mPowerLevel = 2.0f * (unit->mMotionTimer * __fabsf(wave));
        } else {
            f32 dt = gFrameTime;
            unit->mMotionTimer = dt;
            unit->mPowerLevel = 0.0f;
        }
    } else {
        f32 timer = unit->mMotionTimer;
        if (timer <= -3.0f) {
            unit->mPowerLevel = 0.0f;
        } else if (timer <= 0.0f) {
            unit->mPowerLevel = 1.0f + timer / 3.0f;
            unit->mMotionTimer = timer - gFrameTime;
        } else {
            unit->mMotionTimer = -gFrameTime;
            unit->mPowerLevel = 1.0f;
        }
    }
    if (unit->getSurfaceController()->mbBraking) {
        unit->mMotionLevel += 0.3f;
    } else {
        unit->mMotionLevel -= 0.3f;
    }
    unit->mMotionLevel = clampInPlace(unit->mMotionLevel, 0.01f, 1.0f);
    cSurfaceVehiclePhysicsBase* params = unit->getPhysicsController()->getParams();
    f32 ratio = 0.0f;
    if (unit->getPhysicsController() && unit->getPhysicsController()->getParams()) {
        sVector4 velocity = unit->mVelocity;
        f32 speed = vecLength(&velocity);
        ratio = speed / params->attackSpeed;
        ratio = clampInPlace(ratio, 0.0f, 1.0f);
        unit->mSpeedFraction = ratio;
    } else {
        unit->mSpeedFraction = 0.0f;
    }
    f32 slip = 0.5f * (unit->getPhysicsController()->mTrackSpeedA + unit->getPhysicsController()->mTrackSpeedB) - ratio;
    slip /= params->attackSpeed;
    f32 difference = clampByOd(__fabsf(slip), 0.0f, 0.8f);
    unit->mDirtLevel = clampByOd(0.5f * unit->mThrottle + (0.6f * unit->mSpeedFraction + difference), 0.0f, 1.0f);
}

// cVehicle's five readings (each 1.0 there)
f32 cSurfaceVehicle::getBrakingLevel() {
    if (mLightFlags & 2) {
        return mMotionLevel * mPowerLevel;
    }
    return 0.0f;
}

f32 cSurfaceVehicle::getHeadlightLevel() {
    return mPowerLevel;
}

f32 cSurfaceVehicle::getThrottleLevel() {
    f32 value = mPowerLevel * (0.5f * (mThrottle + mSpeedFraction));
    value = clampInPlace(value, 0.2f, 1.0f);
    return (mPowerLevel == 0.0f) ? 0.001f : value;
}

f32 cSurfaceVehicle::getSpeedLevel() {
    return mSpeedFraction;
}

f32 cSurfaceVehicle::getDirtLevel() {
    return mDirtLevel;
}

// the type data's readers the carrier base's thunks call
cTequilaEffect* cSurfaceVehicle::getTakingDamageEffect() {
    return getSurfaceVehicleBase()->mTakingDamageEffect;
}

cTequilaEffect* cSurfaceVehicle::getDrowningEffect() {
    return getSurfaceVehicleBase()->mDrowningEffect;
}

cTequilaEffect* cSurfaceVehicle::getTakingHealingEffect() {
    return getSurfaceVehicleBase()->mTakingHealingEffect;
}

s8 cSurfaceVehicle::getSurface() {
    return getSurfaceVehicleBase()->mSurfaceType;
}

cSurfaceVehicle::cSurfaceVehicle() {
    mWreckTimer = 0.0f;
    mpAttachPoints = 0;
    mpLeftTreadModel = 0;
    mpRightTreadModel = 0;
    mMotionLevel = 0.0f;
    mSpeedFraction = 0.0f;
    mDirtLevel = 0.0f;
    mMotionTimer = 0.0f;
    mLastImpactTime = 0.0f;
    mFlags5F4 = 0;
    mEvasionCooldown = 0.0f;
    mpSound = 0;
    mpTypeData = 0;
    mMass = 0.0f;
    mThrottle = 0.0f;
    mbBurstActive = 0;
    mBurstTime = -3.0f;
    mPhysEngine = 0;
    mPositionBlend = 0.0f;
    memset(mPassenger, 0, sizeof(mPassenger));
    mDrawFlags |= 4;
    mLastHazardDamageTime = gGameTime;
}

int cSurfaceVehicle::getPool() {
    return 0;
}

void cSurfaceVehicle::endCreate() {
}

// the surface vehicle type count and table (declared above)
u8 gSurfaceVehicleTypeCount;
cSurfaceVehicleBase* gSurfaceVehicleTypes;

cSurfaceVehicle::~cSurfaceVehicle() {
    surfaceVehicleStopWeaponsAndSound(this);
    if (mpSound) {
        mpSound->stopSounds();
    }
    for (u32 type = 0; type < gSurfaceVehicleTypeCount; type++) {
        for (u32 i = 0; i < 10; i++) {
            if (gSurfaceVehicleTypes[type].mSeatData[i]) {
                delete gSurfaceVehicleTypes[type].mSeatData[i];
            }
            gSurfaceVehicleTypes[type].mSeatData[i] = 0;
        }
    }
    if (mpSound) {
        delete mpSound;
    }
}

// the cross product written into the result's fields (w kept from a)
static inline sVector4 crossOrdered(const sVector4& a, const sVector4& b) {
    sVector4 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.w = a.w;
    return r;
}

// the frame update: held by a carrier (nothing), a wreck, riding a carrier, or flying free (shock wave effect, controller, ground height)
int cSurfaceVehicle::updateVehicle() {
    cEffectManager* effects;
    if (isDestroyed()) {
        return 0;
    }
    if (!objectIsLive(this) && (mFlags & 0x1000)) {
        unitUpdateScript(this);
        if (mRevivable) {
            unitTryRevive(this);
        }
        // the ground height under the unit, never below 1
        cCamera* nearest = 0;
        f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
        f32 above = height - 1.0f;
        mCameraDistance = above >= 0.0f ? height : 1.0f;
        return 1;
    }
    if (State == 0) {
        unitUpdateScript(this);
        cCamera* nearest = 0;
        f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
        f32 above = height - 1.0f;
        mCameraDistance = above >= 0.0f ? height : 1.0f;
        unitResendDeactivate(this);
        return 1;
    }
    if (mFlags2E8 & 1) {
        cObjectId id;
        id.mValue = mContainerId;
        cObjectHeader* header = cReflectionManager::get().findObject(id);
        cUnitCarrier* carrier = header ? static_cast<cUnitCarrier*>(header) : 0;
        sMatrix seatMatrix;
        if (carrier->getSeatMatrix(mSeatIndex, reinterpret_cast<cMatrix4x4*>(&seatMatrix))) {
            psCopyMtx44(&mRight, &seatMatrix);
        } else {
            unitGetPointPosition(reinterpret_cast<cMovingUnit*>(carrier), mSeatIndex, &mPosition);
        }
        mAlpha = 255.0f;
        cCamera* nearest = 0;
        f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
        f32 above = height - 1.0f;
        mCameraDistance = above >= 0.0f ? height : 1.0f;
        if (mRemote) {
            const sVector4* velocity;
            cUnit* target;
            cOrder* order = static_cast<cActionStack*>(unitGetActions(reinterpret_cast<cUnit*>(cSurfaceVehicleRig::mpOwnerUnit)))->mpCurrent;
            if (order) {
                if (order->getOrderType() == 0x31) {
                    if (order) {
                        cSurfaceVehicleController* controller = getSurfaceController();
                        if (controller) {
                            controller->mbRemoteOrderSteering = 1;
                        }
                        target = reinterpret_cast<cUnit*>(cSurfaceVehicleRig::mpOwnerUnit);
                        velocity = target->getVelocity();
                        f32 speed = unitGetHeadingAngle(reinterpret_cast<cOrderUnit*>(target));
                        static_cast<cRemoteGroundUnitOrder*>(order)->applyRemoteMotion(&mPosition, velocity, speed);
                    }
                }
            }
        }
        return 1;
    }
    if (mpPlayer && mbBurstActive) {
        surfaceVehicleKeepPlayerBurst(this);
    }
    surfaceVehicleUpdateDrawState(this);
    if (getSurfaceVehicleBase()->mShockWaveEffect) {
        cWeapon* weapon = getSeat(getSurfaceVehicleBase()->mShockWaveWeapon)->mpData;
        if (weapon && (weapon->mFlags & 0x400)) {
            f32 waterLevel = gWorld->mWaterLevel;
            f32 ground = objectProbeGroundHeight(this);
            sVector4 position;
            position.x = mPosition.x;
            position.y = mPosition.y;
            position.z = mPosition.z;
            position.w = mPosition.w;
            f32 waterLevelMinusGround = waterLevel - ground;
            position.y = (waterLevelMinusGround >= 0.0f) ? waterLevel : ground;
            if (isSphereInFrustum(0, &position, 0, 4.0f)) {
                cEffectHandle handle;
                effects = gEffectManager;
                effects->start(reinterpret_cast<const cEffectDef*>(getSurfaceVehicleBase()->mShockWaveEffect), &handle, 0, 0, 0);
                sMatrix weaponMatrix;
                weaponCopyNodeMatrix(weapon, &weaponMatrix);
                cMatrix4x4 attach = *reinterpret_cast<const cMatrix4x4*>(&mRight);
                sVector4 axis = crossOrdered(weaponMatrix.mRow[2], *reinterpret_cast<sVector4*>(attach.m[1]));
                psCopyVec4(attach.m[3], &position);
                psCopyVec4(attach.m[0], &axis);
                f32 lengthSq = psLengthSq3(attach.m[0]);
                if (lengthSq < 0.000001f) {
                    psCopyVec4(attach.m[0], &mRight);
                } else {
                    f32* right = attach.m[0];
                    f32 axisLength = sqrt(lengthSq);
                    if (axisLength > 0.000001f) {
                        f32 inverse = 1.0f / axisLength;
                        right[0] *= inverse;
                        right[1] *= inverse;
                        right[2] *= inverse;
                    } else {
                        right[2] = 0.0f;
                        right[1] = 0.0f;
                        right[0] = 0.0f;
                    }
                    sVector4 forward = crossOrdered(*reinterpret_cast<sVector4*>(attach.m[1]), *reinterpret_cast<sVector4*>(right));
                    psCopyVec4(attach.m[2], &forward);
                }
                handle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&attach));
            }
        }
    }
    unitCarrierUpdate(this);
    getSurfaceController()->updateSteering();
    if (!mRemote) {
        getSurfaceController()->updateGroundContact();
    }
    getSurfaceController()->applyMovement();
    updatePlacement();
    cCamera* nearest = 0;
    f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
    f32 above = height - 1.0f;
        mCameraDistance = above >= 0.0f ? height : 1.0f;
    if (mAlpha > 1.0f) {
        unitUpdateShadow(this);
    }
    return 1;
}

int cSurfaceVehicle::onUpdate() {
    return updateVehicle();
}

// the unit's pose follows its seat in the carrier, or the controller and the model are updated
void cSurfaceVehicle::updatePlacement() {
    if (mFlags2E8 & 1) {
        cObjectId id;
        id.mValue = mContainerId;
        cObjectHeader* header = cReflectionManager::get().findObject(id);
        cUnitCarrier* carrier = header ? static_cast<cUnitCarrier*>(header) : 0;
        sSeat* seat = carrier->getSeat(mSeatIndex);
        if (seat && seat->mpAttach) {
            sVector4* matrix = seat->mpAttach->mMatrix;
            psCopyMtx44(&mRight, matrix);
        } else {
            psCopyVec4(&mPosition, &carrier->mPosition);
        }
    } else {
        getPhysicsController()->update();
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
    }
}

void cSurfaceVehicle::updateController() {
    cUnit::updateController();
}

// bit 1 of the model's visible flags
static inline void setModelHidden(cAnimatedModel* model, int hidden) {
    if (hidden) {
        model->mVisibleFlags |= 2;
    } else {
        model->mVisibleFlags &= ~2;
    }
}

extern "C" void surfaceVehicleUpdateDrawState(cSurfaceVehicle* unit) {
    if (objectIsLive(unit) && unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cOrderUnit*>(unit))) {
        unit->mpModel->mDetailLevelBias = -1;
    } else {
        unit->mpModel->mDetailLevelBias = 0;
    }
    if (unit->mpModel->mFlags & 0x3C) {
        unit->mDrawFlags |= 1;
        if (unit->State && !(unit->mDrawFlags & 2) && !(unit->mFlags & 0x1000) && (!(unit->mFlags & 0x100000) || unit->getLifeState() == 2)) {
            // the ground light (colour bytes, factor, saturation); cUnit declares it without arguments, so through the full table
            reinterpret_cast<cOrderUnit*>(unit)->setLightColour(unit->getGroundLightColour(), unit->getSurfaceVehicleBase()->mfGroundLightFactor, unit->getSurfaceVehicleBase()->mfGroundLightColourSaturation);
        }
        int hidden = modelUpdateBelowHeightFlag(unit->mpModel, 0, 0.0f);
        if (unit->mpLeftTreadModel) {
            setModelHidden(unit->mpLeftTreadModel, hidden);
        }
        if (unit->mpRightTreadModel) {
            setModelHidden(unit->mpRightTreadModel, hidden);
        }
        if (unit->hasPassengers()) {
            for (u32 i = 0; i < unit->getCount(); i++) {
                if (unit->getSeat(i)->mpUnit) {
                    setModelHidden(unit->getSeat(i)->mpUnit->getModel(), hidden);
                }
            }
        }
        cAnimatedModel* model = unit->mpModel;
        cAnimatedModel* animator = 0;
        if (model->mpResource->mAnimationCount) {
            animator = model;
        }
        if (animator) {
            if (animator->mAnimationState == 1 || (unit->mFlags5F4 & 0x200000)) {
                if (unit->getSeat(unit->getSurfaceVehicleBase()->mFiringAnimWeapon)->mpData) {
                    sQuaternion turret[10];
                    sQuaternion barrel[10];
                    u32 i;
                    for (i = 0; i < 10; i++) {
                        sSeat* seat = unit->getSeat(i);
                        if (seat && seat->mpData) {
                            weaponGetTurretAndBarrelRotations(reinterpret_cast<cWeapon*>(seat->mpData), &turret[i], &barrel[i]);
                        }
                    }
                    animator->advanceAnimation(gFrameTime);
                    for (i = 0; i < 10; i++) {
                        sSeat* seat = unit->getSeat(i);
                        if (seat && seat->mpData) {
                            weaponSetTurretAndBarrelRotations(reinterpret_cast<cWeapon*>(seat->mpData), &turret[i], &barrel[i]);
                        }
                    }
                } else {
                    unit->mFlags5F4 &= ~0x200000;
                }
            }
            if (unit->mFlags5F4 & 0x200000) {
                if (animator->mAnimationState == 1) {
                    animator->queueAnimation(0, 0.0f);
                    unit->mFlags5F4 &= ~0x200000;
                } else {
                    animator->queueAnimation(1, 0.0f);
                }
            }
        }
    } else {
        unit->mFlags5F4 &= ~0x200000;
        unit->mDrawFlags &= ~1;
    }
}

// the frame's last step (physics controller, sound, blend back to the ground height)
void cSurfaceVehicle::postPhysicsUpdate() {
    if (objectIsLive(this) && State) {
        sControlOrder* order = moveGetCurrentOrder(reinterpret_cast<cMovementController*>(getMoveController()));
        if (!order || order->mKind != 1) {
            tileMarkerMoveTo(&mCache200, &mPosition, mpModel->mBoundingRadius);
        }
    } else {
        tileMarkerClearApplied(&mCache200);
    }
    getPhysicsController()->updateFromActor();
    if (mpSound && State && objectIsLive(this)) {
        mpSound->updateSounds(&getPose(this)->mMatrix.mRow[3]);
        f32 pitch = mThrottle;
        mpSound->setPower(pitch);
        f32 volume = mSpeed;
        mpSound->setSpeed(volume);
    }
    if (getPhysicsController()->mFlag1C) {
        mFlags |= 0x60000;
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
        if (getInfo()->isKindOf(&cGroundVehicleBase::sClass)) {
            surfaceVehiclePoseWheelNodes(this);
        }
        if (getInfo()->isKindOf(&cWaterVehicleBase::sClass)) {
            mPositionBlend = 1.0f;
            mBlendFromY = mPosition.y;
        }
    } else if (mPositionBlend > 0.0f) {
        f32 blend = mPositionBlend;
        f32 inverse = 1.0f - blend;
        mPosition.y = mBlendFromY * blend + inverse * mPosition.y;
        mPositionBlend = blend - 0.05f;
        mFlags |= 0x60000;
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
    }
    refreshModelPlacement(0);
    if (objectIsLive(this)) {
        surfaceVehicleUpdateMotionLevels(this);
        updateTaggedEffects(this, isSphereInFrustum(mDrawFlags & 1, &mPosition, 0, mEffects.mRadius));
    }
    cUnit::postPhysicsUpdate();
}

void cSurfaceVehicle::drawCarried(int, f32) {
    modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
    cObjectId id;
    id.mValue = mContainerId;
    cObjectHeader* header = cReflectionManager::get().findObject(id);
    surfaceVehicleDraw(this, header ? static_cast<cUnitCarrier*>(header) : 0);
}

// as cWorldObject's
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

static inline bool isDrawn(cSurfaceVehicle* unit) {
    if (!unit->State || (unit->mFlags & 0x1000)) {
        return false;
    }
    return isSeenInView(unit->getCollisionModel()->mFlags, gCurrentView->mId);
}

// draws the vehicle when its model is seen in the view being drawn
void cSurfaceVehicle::draw() {
    if ((mFlags2E8 & 3) == 1) {
        return;
    }
    if (isDrawn(this)) {
        surfaceVehicleDraw(this, 0);
    } else {
        carrierPlacePassengers(this, 0, 255);
    }
}

void cSurfaceVehicle::drawJoints() {
    if (mpModel) {
        modelDrawJoints(mpModel, isPlayerOwned, this);
        modelFinishDraw(mpModel, 0.0f, 0);
    }
}

// the alpha stored through a float (u32 -> f32 -> int)
static inline u8 alphaByte(u8 value) {
    f32 a = (u32)value;
    return (u8)(int)a;
}

f32 surfaceVehicleEaseToward(f32 from, f32 to) {
    return from + 0.04f * (to - from);
}

// carrier: what carries the unit (0 flying free)
extern "C" void surfaceVehicleDraw(cSurfaceVehicle* unit, cUnitCarrier* carrier) {
    unit->mDrawFlags &= ~0x800;
    if (!unit->mpModel) {
        return;
    }
    u8 level[2] = { 0, 0 };
    u8 flag4[2] = { 0, 0 };
    u8 passes[2] = { 0, 1 };
    u32 count = 1;
    u8 savedLevel = 0xFF;
    u8 savedPass = 0;
    u32 alpha = 0xFF;
    if (carrier) {
        unit->mpModel->mVisibleFlags &= ~0x20;
        unit->mDrawAlpha = 0;
    } else {
        unit->mDrawAlpha = alphaByte((u8)alpha);
        alpha = (int)(unit->mAlpha * unit->getInvisibilityAlpha());
        if ((u8)alpha < 8) {
            return;
        }
        if ((u8)alpha < 255) {
            passes[0] = 1;
            if (unit->isKindOf(&cWaterVehicle::sClass) && static_cast<cWaterVehicle*>(unit)->mSubmerged >= 0.1f) {
                count = 2;
                passes[0] = 0;
                level[0] = 3;
                level[1] = 2;
                flag4[0] = 1;
                unit->mpModel->mVisibleFlags &= ~0x20;
            }
            savedLevel = gAlphaLevel;
            savedPass = gDrawPass;
            if (gAlphaLevel != (u8)alpha) {
                gAlphaLevel = alpha;
            }
            gDrawPass = 1;
        } else {
            unit->mpModel->mVisibleFlags &= ~0x20;
        }
    }
    unitSetDrawColour(unit, 0);
    u32 i;
    if (!(unit->mFlags & 0x100000) && unit->getInfo()->isKindOf(&cGroundVehicleBase::sClass) && !modelCalcDetailLevel(unit->mpModel)) {
        for (i = 0; i < 12; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mWheels[i];
            if (point && point->mpNode) {
                point->mpNode->mLocalPosition.y += unit->getSurfaceVehicleBase()->WheelRenderOffset[i];
            }
        }
        for (i = 0; i < 10; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mInterpolators[i];
            if (point && point->mpNode) {
                point->mpNode->mLocalPosition.y += unit->getSurfaceVehicleBase()->InterpolatorRenderOffset[i];
            }
        }
        for (i = 0; i < 4; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mExtra[i];
            if (point && point->mpNode) {
                point->mpNode->mLocalPosition.y += unit->getSurfaceVehicleBase()->IdlerRenderOffset[i];
            }
        }
        unit->drawTreads();
        unit->refreshModelPlacement(1);
        for (i = 0; i < 12; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mWheels[i];
            if (point && point->mpNode) {
                point->mpNode->mLocalPosition.y -= unit->getSurfaceVehicleBase()->WheelRenderOffset[i];
            }
        }
        for (i = 0; i < 10; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mInterpolators[i];
            if (point && point->mpNode) {
                point->mpNode->mLocalPosition.y -= unit->getSurfaceVehicleBase()->InterpolatorRenderOffset[i];
            }
        }
        for (i = 0; i < 4; i++) {
            sAttachPoint* point = &unit->mpAttachPoints->mExtra[i];
            if (point && point->mpNode) {
                point->mpNode->mLocalPosition.y -= unit->getSurfaceVehicleBase()->IdlerRenderOffset[i];
            }
        }
    } else {
        unit->refreshModelPlacement((unit->mFlags2E8 & 3) == 1);
    }
    scorchTextureApplyForHealth(&static_cast<cDestroyableMaterial&>(*unit), unit->getSurfaceVehicleBase()->mpScorchTexture);
    carrierPlacePassengers(unit, 1, (u8)alpha);
    for (u32 i = 0; i < count; i++) {
        gDrawPass = passes[i];
        if (flag4[i]) {
            gDrawStateFlags |= 4;
        } else {
            gDrawStateFlags &= ~4;
        }
        gDrawLevel = level[i];
        unit->drawJoints();
    }
    gDrawStateFlags &= ~6;
    if (!(unit->mFlags & 0x100000) && (unit->mpModel->mFlags & 0x3C)) {
        unit->mDrawFlags |= 0x800;
    }
    if (carrier) {
        unit->mDrawAlpha = 0;
        return;
    }
    unit->mDrawAlpha = alphaByte((u8)alpha);
    if ((u8)alpha < 255) {
        if (gAlphaLevel != savedLevel) {
            gAlphaLevel = savedLevel;
        }
        gDrawPass = savedPass;
    }
}

// also inlined in ~cSurfaceVehicle
extern "C" void surfaceVehicleStopWeaponsAndSound(cSurfaceVehicle* unit) {
    unitStopWeapons(unit);
    if (unit->mpSound) {
        unit->mpSound->stopSounds();
    }
}

// as cCharacter's (cCharacter::onUpdate)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15) : mAmount(0.0f), mpSource(source) {
    mFlag15 = flag15;
    mFlag16 = 1;
    mFlag14 = flag14;
}

// the message built by its (source, flag 14, flag 15) constructor (flag 14 = 0, flag 15 = !remote, flag 16 = 1)
// as cBuildingImp::reduceHealth
void cSurfaceVehicle::reduceHealth(int amount, cUnit* attacker) {
    if (unitCanTakeDamage(this)) {
        getMaterial()->addHealth((f32)-amount);
        cDamagedMessage message((cNetObject*)(attacker ? attacker : this), false, mRemote == 0);
        message.send(&static_cast<cMsgQueue&>(*this));
        mpLastAttacker = attacker;
    }
}

// Teleport: the pose is the identity turned about y by the angle, at the position's x and z
void cSurfaceVehicle::teleport(cUnit*, sVector3* position, f32 angle, int order) {
    sTransform* pose = getPose(this);
    psCopyMtx44(&pose->mMatrix, &gIdentityMatrix);
    f32 s = (f32)sin(angle);
    f32 c = (f32)cos(angle);
    psRotateY(&pose->mMatrix, s, c);
    pose->mMatrix.mRow[3].x = position->x;
    pose->mMatrix.mRow[3].z = position->z;
    getPhysicsController()->release();
    if (!(mFlags2E8 & 1)) {
        mFlags5F4 |= 0x10;
        steerFollowGround(getSurfaceController());
    }
    f32 z = getPose(this)->mMatrix.mRow[2].z;
    f32 heading = atan2(getPose(this)->mMatrix.mRow[2].x, z);
    sVector4 angles(0.0f, heading, 0.0f, 0.0f);
    unitSetRotationAngles(reinterpret_cast<cPhysicsObject*>(this), &angles);
    psCopyVec4HiFirst(&mAimAngles, &mRotationAngles);
    psCopyMtx44(spawnMatrix.m, &mRight);
    psCopyVec4HiFirst(&mLocalVelocity, &gOrigin);
    unitSetVelocity(reinterpret_cast<cPhysicsObject*>(this), &gOrigin);
    if (static_cast<cActionStack*>(unitGetActions(this))->mpCurrent && static_cast<cActionStack*>(unitGetActions(this))->mpCurrent->getOrderType() == 0x2F) {
        actionStackStopCurrentOfKind5(static_cast<cActionStack*>(unitGetActions(this)));
    }
    if (!(mFlags2E8 & 1) && !mpPlayer) {
        if (getActionState() != 9) {
            if (mOrderLink.getLinkKind()) {
                mOrderLink.disband();
            }
            cOrder* newOrder = createDefaultOrder(order);
            actionStackReplaceWith(static_cast<cActionStack*>(unitGetActions(this)), reinterpret_cast<cOrder*>(newOrder));
        }
        unitClearTargetTables(reinterpret_cast<cOrderUnit*>(this));
    }
}

// as cBuildingImp::getBodyCentre: half the model's radius
sVector4Ret cSurfaceVehicle::getBodyCentre() {
    cAnimatedModel* model = mpModel;
    sVector4Ret position;
    psCopyVec4(&position, &mPosition);
    if (model) {
        position.y += model->mBoundingRadius / 2.0f;
    }
    return position;
}

void cSurfaceVehicle::setPolynodeDisplayListCommand(int lines) {
    if (mpModel && mpModel->mpNode && mpModel->mpNode->mpPolynode) {
        polynodeSetDisplayListCommand(static_cast<cPolynode*>(mpModel->mpNode->mpPolynode), lines);
    }
    if (mpAttachPoints) {
        for (u8 i = 0; i < 12; i++) {
            sContactNode* node = mpAttachPoints->mWheels[i].mpNode;
            if (node && node->mpInfo) {
                polynodeSetDisplayListCommand(reinterpret_cast<cPolynode*>(node->mpInfo), lines);
            }
        }
    }
}

// as cBuildingImp's
sVector4Copy* cSurfaceVehicle::getCamFocusOffset() const {
    if (mpModel) {
        getSurfaceVehicleBase()->mCamFocusOffset.y = mpModel->mBoundingRadius;
    }
    return &getSurfaceVehicleBase()->mCamFocusOffset;
}

// the velocity, flat while the unit is on the ground
const sVector4* cSurfaceVehicle::getVelocity() {
    if (mUnitFlags & 0x80) {
        return &gOrigin;
    }
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cOrderUnit*>(this))) {
        static sVector4 velocity;
        psCopyVec4(&velocity, &mVelocity);
        velocity.y = 0.0f;
        return &velocity;
    }
    return &mVelocity;
}

extern "C" int vehicleWeaponIsAiming(cSurfaceVehicle* unit) {
    cAttachedWeapon* data = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(unit->cSurfaceVehicleRig::mpOwnerUnit), 1);
    if (data && data->mpTurretNode) {
        return 1;
    }
    return 0;
}

// the blast through a copy of its vector
void cSurfaceVehicle::applyBlast(cReflect* source, f32 strength, sVector4* __restrict blast) {
    sVector4Copy copy = *reinterpret_cast<const sVector4Copy*>(blast);   // the implicit copy: word moves
    getPhysicsController()->applyBlast(reinterpret_cast<const sVector4*>(&copy), strength * kSurfaceVehicleBlastScale);
}

void cSurfaceVehicle::exitCarrier(cUnit* other, u8, const sVector3*, f32) {
    getBody();
    other->getBody();
    mpExitedCarrier = other;
    State = -1;
    mLifePhase = -1;
    mDrawFlags |= 4;
    if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, getSurfaceVehicleBase()->mTaggedEffectBase, 0);
    }
}

void cSurfaceVehicle::onSeatTaken(sSeat*) {
    setLightFlags(7);
}

void cSurfaceVehicle::onSeatVacated(sSeat*) {
}

// the unit is put into one of the carrier's seats (0 when it is not the carrier's to take)
int cSurfaceVehicle::boardCarrier(cUnit* other, int seat) {
    if (other && objectIsLive(other) && other->mOwnerArmy == mOwnerArmy) {
        unitReleaseShadow(this);
        mDrawFlags &= ~4;
        cUnitCarrier* carrier = static_cast<cUnitCarrier*>(other);
        carrier->getSeatData();
        if (!carrier->isSeatFree(seat)) {
            seat = carrier->findFreeSeatForVehicle();
        }
        sVector4 unused(0.0f, 1.0f, 0.0f, 0.0f);   // built and never read
        if (seat >= 0) {
            bool selfBottom = unitQueryBottomAction(this);
            bool commanded = selfBottom && !unitQueryBottomAction(other);
            if (!unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cOrderUnit*>(this))) {
                carrier->putInSeat(seat, this, carrier->getSeatData());
            } else {
                carrier->takeAboard(this);
            }
            if (commanded) {
                u32 carrierId = other->mId;
                if (unitArmiesAreEqualOrArmy5(reinterpret_cast<cOrderUnit*>(other), reinterpret_cast<cOrderUnit*>(this), 1) && carrier->isManned() && other->isKindOf(&cSurfaceVehicle::sClass)) {
                    cPlayerController* player = unitFindLocalPlayer(reinterpret_cast<cOrderUnit*>(this));
                    if (player) {
                        cObjectId id;
                        id.mValue = carrierId;
                        interactionCallObjectById(&player->interaction(), &id, 0, 0);
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}

extern "C" void physicsObjectSendNearMessage(cPhysicsObject* unit, cPhysicsObject* target) {
    sVector4 offset = psSub3Pairs(target->mPosition, unit->mPosition);
    f32 distance = vecLength(&offset);
    sCollisionShape* unitShape = unit->getModel();
    sCollisionShape* targetShape = target->getModel();
    f32 gap = distance - unitShape->mSphere.w - targetShape->mSphere.w;
    if (gap <= 1.0f) {
        // the dispatch written out
        cObjectInReachMessage message(reinterpret_cast<cMovingUnit*>(target));
        msgQueueDispatch(unit->mNetChannel, &message, cObjectInReachMessage::typeId());
    }
}

extern "C" void contactNodeFindNearestToUnit(cPhysicsObject* unit, sContactNode* node, f32 nearest, sContactNode** closest) {
    sContactInfo* info = node->mpInfo;
    if (info && objtagCollideFlag(info->mKind)) {
        sVector4 offset = psSub3Pairs(node->mTransform.mRow[3], unit->mPosition);
        f32 distanceSq = psLengthSq3(&offset);
        if (*closest == 0 || distanceSq < nearest) {
            *closest = node;
            nearest = distanceSq;
        }
    }
    if (node->mpFirst) {
        contactNodeFindNearestToUnit(unit, node->mpFirst, nearest, closest);
    }
    if (node->mpSecond) {
        contactNodeFindNearestToUnit(unit, node->mpSecond, nearest, closest);
    }
}

// this touches another unit
void cSurfaceVehicle::onTouchObject(cUnit* other, sVector4* hitSphere) {
    cPhysicsObject* self = reinterpret_cast<cPhysicsObject*>(this);
    if (reinterpret_cast<cPhysicsObject*>(other) == self) {
        return;
    }
    if (other) {
        cUnitTouchMessage message(reinterpret_cast<cPhysicsObject*>(other));
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, cUnitTouchMessage::typeId());  // written out, as above
    }
    if (other->isKindOf(&cPickup::sClass) && (!gGame.mIsNetworkGame || !self->mFlagBC)) {
        physicsObjectSendNearMessage(self, reinterpret_cast<cPhysicsObject*>(other));
    } else if (isKindOf(&cWaterVehicle::sClass) && other->isKindOf(&cWaterVehicle::sClass) && objectIsLive(other)) {
        waterVehicleAddPushFromUnit(self->getSteeringState(), reinterpret_cast<cPhysicsObject*>(other));
        handleContact(reinterpret_cast<cPhysicsObject*>(other), hitSphere);
    } else {
        handleContact(reinterpret_cast<cPhysicsObject*>(other), hitSphere);
        if (!getPhysicsController()->mFlag1C) {
            getPhysicsController()->collide(self, reinterpret_cast<cPhysicsObject*>(other));
        }
    }
}

bool surfaceVehicleWithinMaxRange(f32 distanceSq) {
    return distanceSq < 9999999.0f;
}

// this and the other unit touch (hitSphere is the sphere member of a shape, as contactCallback's)
void cSurfaceVehicle::handleContact(cPhysicsObject* other, sVector4* hitSphere) {
    cPhysicsObject* self = reinterpret_cast<cPhysicsObject*>(this);
    sCollisionShape* hitShape = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(hitSphere) - offsetof(sCollisionShape, mSphere));
    sVector4 sphere = self->mpShape->mSphere;
    sVector4 otherSphere = reinterpret_cast<cPhysicsObject*>(other->getBody())->getModel()->mSphere;
    if (other->isTankCrushable() && !objectIsLive(reinterpret_cast<cUnit*>(other))) {
        return;
    }
    if (other->getRenderable()->getShape()->mFlags & 8) {
        return;
    }
    if (!getSeats()->getPassengerCount()) {
        return;
    }
    if (other->isKindOf(&cSurfaceVehicle::sClass)) {
        f32 ownReach = getSurfaceController()->mStopDistance;
        f32 reach = gUnitReachMargin + (ownReach + reinterpret_cast<cSurfaceVehicle*>(other)->getMovementController()->mStopDistance);
        sVector4 velocity = other->mVec248;
        int kind = unitGetOrderRelation(self, other);
        getPhysicsController()->hitSphere(self, &sphere, other, &otherSphere, &velocity, kind, reach);
    } else if (other->isKindOf(&cCharacter::sClass)) {
        f32 ownReach = getSurfaceController()->mStopDistance;
        f32 reach = gUnitReachMargin + (ownReach + reinterpret_cast<cMovementController*>(reinterpret_cast<cCharacter*>(other)->getNavigationController())->mStopDistance);
        sVector4 velocity = other->mVec248;
        int kind = unitGetOrderRelation(self, other);
        getPhysicsController()->hitSphere(self, &sphere, other, &otherSphere, &velocity, kind, reach);
    } else if (other->isKindOf(&cDestroyableObject::sClass)) {
        if (reinterpret_cast<cDestroyableObject*>(other)->mPickFlags & 0x800) {
            return;
        }
        if (other->isCrushableBy(self)) {
            return;
        }
        f32 reach = gUnitReachMargin + getSurfaceController()->mStopDistance;
        sContactNode* closest = 0;
        if (other->getModel() && other->getModel()->mSolid) {
            contactNodeFindNearestToUnit(self, other->getModel()->mSolid, 100000000.0f, &closest);
        }
        if (closest) {
            if (moveIsObjectPickable(reinterpret_cast<cMovementController*>(getMoveController())) && closest->mTransform.mRow[3].y < sphere.y - sphere.w) {
                return;
            }
            getPhysicsController()->hitBox(self, &sphere, other, &closest->mpInfo->mBox, reinterpret_cast<sBox*>(&closest->mTransform), reach);
        } else {
            f32 shapeReach = gUnitReachMargin + getSurfaceController()->mStopDistance;
            sCollisionShape* shape = other->getModel();
            getPhysicsController()->hitBox(self, &sphere, other, &shape->mpBody->mBounds, reinterpret_cast<sBox*>(&other->mRight), shapeReach);
        }
    } else if (other->isKindOf(&cSceneryCluster::sClass)) {
        sCollisionShape* clusterShape = reinterpret_cast<cPhysicsObject*>(other->getBody())->getModel();
        f32 squared = distanceSq(&sphere, &clusterShape->mSphere);
        f32 radii = sphere.w + clusterShape->mSphere.w;
        radii *= radii;
        bool inside = squared < radii;
        if (inside) {
            f32 distance = psSqrtNewton(squared);
            if (distance + sphere.w < clusterShape->mSphere.w) {
                cSurfaceVehicleController* controller = getSurfaceController();
                controller->mbInsideSceneryCluster = 1;
            }
        }
        sShapeBody* body = hitShape->mpBody;
        bool placed = false;
        if (body) {
            sContactInfo* info = body->mpInfo;
            if (info) {
                info = info->mpNext;
            }
            while (info) {
                if (info->mKind == 0x97) {
                    sBounds bounds = info->mBox;
                    sBox box = *reinterpret_cast<sBox*>(&hitShape->mSolid->mTransform);
                    f32 scale = fastSqrtAssigned(psLengthSq3(&box.mAxis[0]));
                    psScaleVec4InPlace(&bounds.mMin, scale);
                    psScaleVec4InPlace(&bounds.mMax, scale);
                    divideAxis(&box.mAxis[0], scale);
                    divideAxis(&box.mAxis[2], scale);
                    divideAxis(&box.mAxis[1], scale);
                    f32 boxReach = gUnitReachMargin + getSurfaceController()->mStopDistance;
                    getPhysicsController()->hitBox(self, &sphere, other, &bounds, &box, boxReach);
                    info = 0;
                    placed = true;
                } else {
                    info = info->mpSibling;
                }
            }
        }
        if (!placed) {
            sBounds bounds = body->mpInfo->mBox;
            sContactNode* solid = hitShape->mSolid;
            f32 solidReach = gUnitReachMargin + getSurfaceController()->mStopDistance;
            getPhysicsController()->hitBox(self, &sphere, other, &bounds, reinterpret_cast<sBox*>(&solid->mTransform), solidReach);
        }
    }
}

extern "C" void surfaceVehicleCreateTreadModels(cSurfaceVehicle* unit) {
    if (unit->getSurfaceVehicleBase()->mpTreadTrackModelLeft) {
        unit->mpLeftTreadModel = static_cast<cAnimatedModel*>(new cModelInstance(unit->getSurfaceVehicleBase()->mpTreadTrackModelLeft, unit, 0));
        if (unit->mpLeftTreadModel) {
            modelSetShapeFlags(unit->mpLeftTreadModel, 0);
            unit->mpAttachPoints->mpTreadModelRoot = unit->mpLeftTreadModel->mpNode;
        }
    }
    if (unit->getSurfaceVehicleBase()->mpTreadTrackModelRight) {
        unit->mpRightTreadModel = static_cast<cAnimatedModel*>(new cModelInstance(unit->getSurfaceVehicleBase()->mpTreadTrackModelRight, unit, 0));
        if (unit->mpRightTreadModel) {
            modelSetShapeFlags(unit->mpRightTreadModel, 0);
            unit->mpAttachPoints->mpTreadModelRoot = unit->mpRightTreadModel->mpNode;
        }
    }
}

// the unit's forward speed (the z of its own-frame velocity), read where it is used
static inline f32 forwardSpeedOf(const cSurfaceVehicle* unit) {
    return unit->mLocalVelocity.z;
}

extern "C" void surfaceVehicleUpdateTreadUvOffsets(cSurfaceVehicle* unit) {
    if (unit->mpAttachPoints->mpTreadModelRoot) {
        cPhysHandle* handle = unit->getPhysicsController()->mFlag1C ? unit->getPhysicsController()->mpHandle : 0;
        f32 speedLeft = handle ? unit->getPhysicsController()->mTrackSpeedA : unit->mLocalVelocity.z;
        f32 speedRight = handle ? unit->getPhysicsController()->mTrackSpeedB : forwardSpeedOf(unit);
        int signLeft = speedLeft < 0.0f ? -1 : 1;
        speedLeft = signLeft * minByDifference(__fabsf(speedLeft), unit->getSurfaceVehicleBase()->mfTreadUVSpeedMax);
        int signRight = speedRight < 0.0f ? -1 : 1;
        speedRight = signRight * minByDifference(__fabsf(speedRight), unit->getSurfaceVehicleBase()->mfTreadUVSpeedMax);
        f32 linkSize = unit->getPhysicsController()->mpParams->mPhysicsParams->mTrackLinkSize;
        if (linkSize > 0.0f) {
            f32 factor = -gFrameTime / linkSize;
            speedLeft *= factor;
            speedRight *= factor;
        }
        unit->mpAttachPoints->mLeftTreadUvOffset += speedLeft;
        unit->mpAttachPoints->mLeftTreadUvOffset = (f32)fmod(unit->mpAttachPoints->mLeftTreadUvOffset, 1.0);
        if (unit->mpAttachPoints->mLeftTreadUvOffset < 0.0f) {
            unit->mpAttachPoints->mLeftTreadUvOffset += 1.0f;
        }
        unit->mpAttachPoints->mRightTreadUvOffset += speedRight;
        unit->mpAttachPoints->mRightTreadUvOffset = (f32)fmod(unit->mpAttachPoints->mRightTreadUvOffset, 1.0);
        if (unit->mpAttachPoints->mRightTreadUvOffset < 0.0f) {
            unit->mpAttachPoints->mRightTreadUvOffset += 1.0f;
        }
    }
}

// the tread models follow the wheels' nodes and are drawn with the texture offsets
void cSurfaceVehicle::drawTreads() {
    const u8* tags;
    if (mpAttachPoints) {
        sVector4 offset(0.0f, 0.0f, 0.0f, 0.0f);
        cPhysHandle* handle = getPhysicsController()->mFlag1C ? getPhysicsController()->mpHandle : 0;
        cAnimatedModel* leftModel = mpLeftTreadModel;
        cAnimatedModel* rightModel = mpRightTreadModel;
        sSprite* blur = getSurfaceVehicleBase()->mpTreadBlurSprite;
        for (int side = 0; side < 2; side++) {
            cAnimatedModel* model = side == 0 ? leftModel : rightModel;
            tags = side == 0 ? sLeftTreadTags : sRightTreadTags;
            offset.z = side == 0 ? mpAttachPoints->mLeftTreadUvOffset : mpAttachPoints->mRightTreadUvOffset;
            if (model) {
                for (int i = 0; i < 11; i++) {
                    cJoint* wheel = jointFindByKind(static_cast<cJoint*>(reinterpret_cast<cPhysicsObject*>(this)->mpShape->mSolid), tags[0], 0);
                    cJoint* tread = jointFindByKind(reinterpret_cast<cJoint*>(model->mpNode), tags[1], 0);
                    if (wheel && tread) {
                        tread->mLocalPosition.y = wheel->mLocalPosition.y;
                    }
                    tags += 2;
                }
                if (blur) {
                    f32 speed = 0.0f;
                    if (handle) {
                        speed = side == 0 ? getPhysicsController()->mTrackSpeedA : getPhysicsController()->mTrackSpeedB;
                    }
                    f32 magnitude = __fabsf(speed);
                    f32 fraction = 0.0f;
                    f32 minimum = getSurfaceVehicleBase()->mfTreadBlurSpeedMin;
                    f32 maximum = getSurfaceVehicleBase()->mfTreadBlurSpeedMax;
                    if (magnitude > minimum) {
                        f32 ratio = (magnitude - minimum) / (maximum - minimum);
                        fraction = clampInPlace(ratio, 0.0f, 1.0f);
                    }
                    blur->mBlendAmount = (int)(255.0f * fraction);
                }
                modelPlaceAtMatrix(model, reinterpret_cast<const sMatrix*>(&mRight));
                gxSetTexMatrixOffset(&offset.z, 1.0f);
                model->placeJoints();
                modelDrawJoints(model, 0, 0);
                gxSetTexMatrixOffset(&offset.x, 1.0f);
                if (blur) {
                    blur->mBlendAmount = 0;
                }
            }
        }
    }
}

int cSurfaceVehicle::getMovementState(int) {
    return 4;
}

// the game time through the inline getter
static inline f32 currentTime() {
    return gGameTime;
}

static inline f32 speedOf(cSurfaceVehicle* vehicle) {
    return vehicle->mSpeed;
}

extern "C" void surfaceVehiclePlayImpactAtMatrix(cSurfaceVehicle* vehicle, int kind, const sMatrix* matrix, int flag) {
    if (flag || currentTime() > vehicle->mLastImpactTime + vehicle->getSurfaceVehicleBase()->mCollisionImpactFrequency) {
        vehicle->mLastImpactTime = gGameTime;
        void* effects = 0;
        if (speedOf(vehicle) > vehicle->getSurfaceVehicleBase()->mHardCollisionMinimumSpeed) {
            effects = vehicle->getSurfaceVehicleBase()->mHardCollisionImpacts;
        } else if (speedOf(vehicle) > vehicle->getSurfaceVehicleBase()->mSoftCollisionMinimumSpeed) {
            effects = vehicle->getSurfaceVehicleBase()->mSoftCollisionImpacts;
        }
        if (effects) {
            cObjectId id;
            id.mValue = gNoObject[0];
            impactPlayAtMatrix(effects, kind, matrix, reinterpret_cast<cOrderUnit*>(vehicle), id, 0, 1.0f);
        }
    }
}

// the target's impact tables when it is a cDestroyableObject, else this unit's
extern "C" void surfaceVehiclePlayCollisionImpact(cSurfaceVehicle* unit, cPhysicsObject* target, const sVector4* matrix) {
    if (unit->getSurfaceVehicleBase()) {
        if (currentTime() > unit->mLastImpactTime + unit->getSurfaceVehicleBase()->mCollisionImpactFrequency) {
            unit->mLastImpactTime = gGameTime;
            void* effects = 0;
            if (target->isKindOf(&cDestroyableObject::sClass)) {
                if (speedOf(unit) > unit->getSurfaceVehicleBase()->mHardCollisionMinimumSpeed) {
                    effects = reinterpret_cast<cDestroyableObject*>(target)->mpShape->mHardCollisionImpactTable;
                } else if (speedOf(unit) > unit->getSurfaceVehicleBase()->mSoftCollisionMinimumSpeed) {
                    effects = reinterpret_cast<cDestroyableObject*>(target)->mpShape->mSoftCollisionImpactTable;
                }
            }
            if (effects) {
                s8 kind = reinterpret_cast<cPhysicsObject*>(unit)->getMaterial()->getSurface();
                cObjectId id;
                id.mValue = gNoObject[0];
                impactPlayAtMatrix(effects, kind, reinterpret_cast<const sMatrix*>(matrix), reinterpret_cast<cOrderUnit*>(unit), id, 0, 1.0f);
            } else {
                if (speedOf(unit) > unit->getSurfaceVehicleBase()->mHardCollisionMinimumSpeed) {
                    effects = unit->getSurfaceVehicleBase()->mHardCollisionImpacts;
                } else if (speedOf(unit) > unit->getSurfaceVehicleBase()->mSoftCollisionMinimumSpeed) {
                    effects = unit->getSurfaceVehicleBase()->mSoftCollisionImpacts;
                }
                if (effects) {
                    cObjectId id;
                    id.mValue = gNoObject[0];
                    impactPlayAtMatrix(effects, target->getMaterial()->getSurface(), reinterpret_cast<const sMatrix*>(matrix), reinterpret_cast<cOrderUnit*>(unit), id, 0, 1.0f);
                }
            }
        }
    }
}

bool cSurfaceVehicle::isMovingInFormation() {
    return getMovementController()->mGoal.mMode == 3;
}

// the handler of the control transfer message (the list gSurfaceVehicleMsgClassId)
bool cSurfaceVehicle::onControlTransferMessage(cControlTransferMessage*) {
    if (getPhysicsController()->mFlag1C && !getPhysicsController()->mpHandle->isPlain()) {
        surfaceVehicleSetPlayerBurst(this, 0);
    }
    cAttachedWeapon* weapon = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1);
    if (weapon) {
        weapon->mIdleAimTime = 0.0f;
    }
    return true;
}

extern "C" u8 surfaceVehicleSetPlayerBurst(cSurfaceVehicle* unit, int mode) {
    cSurfaceVehiclePhysics* controller = unit->getPhysicsController();
    cVehiclePhysHandle* handle = 0;
    if (controller->mFlag1C) {
        handle = (cVehiclePhysHandle*)controller->mpHandle;
    }
    u8 active = unit->mbBurstActive;
    f32 now = gGameTime;
    if (active && now >= unit->mBurstTime) {
        mode = 0;
    }
    if (mode) {
        if (!handle || !unit->mpPlayer || unit->mSpeed > 5.0f || (!active && now < 3.0f + unit->mBurstTime)) {
            mode = 0;
        }
        if (mode && !active) {
            unit->mbBurstActive = 1;
            unit->mBurstTime = 2.0f + now;
        }
    }
    if (!mode && unit->mbBurstActive) {
        unit->mBurstTime = now;
        unit->mbBurstActive = 0;
    }
    if (handle) {
        handle->mbAmphibious = unit->mbBurstActive;
    }
    return unit->mbBurstActive;
}

extern "C" void surfaceVehicleKeepPlayerBurst(cSurfaceVehicle* unit) {
    if (unit->mbBurstActive) {
        surfaceVehicleSetPlayerBurst(unit, 1);
    }
}

// the pickup's flags gate cUnit's range test
bool cSurfaceVehicle::isWithinPickupRange(cWorldObject* other) {
    u16 flags = static_cast<cPickup*>(other)->mFlags;
    if ((flags & 0x20) || !(flags & 0x40)) {
        return false;
    }
    return cUnit::isWithinPickupRange(other);
}

f32 cSurfaceVehicle::getDraft() {
    sShapeBody* body = reinterpret_cast<cPhysicsObject*>(this)->mpShape->mpBody;
    f32 fraction = 1.0f - getPhysicsController()->getParams()->buoyancy;
    return fraction * (body->mBounds.mMax.y - body->mBounds.mMin.y);
}

// x kept at or above lo
static inline f32 maxInPlace(f32 x, f32 lo) {
    f32 d = 0.0f;
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// the offset's y kept at or above 0 in place
extern "C" int surfaceVehicleRunOver(cSurfaceVehicle* unit, cPhysicsObject* target) {
    cPhysicsObject* self = reinterpret_cast<cPhysicsObject*>(unit);
    if ((target->mFlag2E8 & 3) != 1) {
        sVector4 heading = self->mVec248;
        sVector4 offset = psSub3Pairs(target->mPosition, self->mPosition);
        f32 speed = vecLength(&heading);
        divideAxis(&heading, speed);
        if (speed > 0.1f) {
            f32 distance = psSqrtNewton(psLengthSq3(&offset));
            divideAxis(&offset, distance);
            f32 approach = psDot3(&heading, &offset);
            if (approach > 0.0f) {
                f32 push = speed * approach;
                if (psDot3(&offset, &self->mRight) > 0.0f) {
                    psAddVec3(&offset, &offset, &self->mRight);
                } else {
                    psSubVec3(&offset, &offset, &self->mRight);
                }
                f32 strength = 3.0f + push;
                offset.y = maxInPlace(offset.y, 0.0f);
                distance = psSqrtNewton(psLengthSq3(&offset));
                divideAxis(&offset, distance);
                cUnit* victim = reinterpret_cast<cUnit*>(target);
                strength *= target->getMass();
                victim->applyRamForce(reinterpret_cast<cUnit*>(unit), &target->mPosition, strength, &offset);
                if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(target))) {
                    strength /= target->getMass();
                    victim->takeDamage(strength, reinterpret_cast<cObject*>(unit), 7, (int)reinterpret_cast<cUnit*>(unit)->getCollisionDamage(), 0);
                }
                if (speed > 1.0f && unit->mpPlayer) {
                    playerStartRumble(reinterpret_cast<sDriver*>(unit->mpPlayer), 50, 50, 0.1f);
                }
                surfaceVehiclePlayCollisionImpact(unit, target, &self->mRight);
                return 1;
            }
        }
    }
    return 0;
}

// what physVehicleWriteWheelMatrixForId reports for one wheel
struct sWheelProbe {
  u8 pad_00[0x14];
  f32 mSpinAcross;                      // with mSpinAlong: atan2 gives the wheel's spin
  f32 mSpinAlong;
  u8 pad_1C[0x18];
  f32 mHeight;                     // the ground height under the wheel, averaged over the wheels
  u8 pad_38[8];
};

// the node's rotation inverted
static inline sQuaternion conjugateOf(sContactNode* node) {
    sQuaternion q;
    q.x = -rotationOf(node).x;
    q.y = -rotationOf(node).y;
    q.z = -rotationOf(node).z;
    q.w = rotationOf(node).w;
    return q;
}

// puts the wheel nodes of a ground vehicle on the ground under the physics body (turn by the steering, spin by the probe, height by the ground)
// the wheel's spin from its probe: atan2 into a named f32
static inline f32 wheelSpinOf(f32 along, f32 across) {
    f32 spin = atan2(along, across);
    return spin;
}

extern "C" void surfaceVehiclePoseWheelNodes(cSurfaceVehicle* unit) {
    sMatrix pose;
    sMatrix inverse;
    sWheelProbe probes[12];
    u8 i;
    cPhysHandle* handle = unit->getPhysicsController()->mpHandle;
    if (handle) {
        physicsHandleGetPoseMatrix(handle, &pose);
        inverse.mRow[0].x = pose.mRow[0].x;
        inverse.mRow[0].y = pose.mRow[1].x;
        inverse.mRow[0].z = pose.mRow[2].x;
        inverse.mRow[0].w = 0.0f;
        inverse.mRow[1].x = pose.mRow[0].y;
        inverse.mRow[1].y = pose.mRow[1].y;
        inverse.mRow[1].z = pose.mRow[2].y;
        inverse.mRow[1].w = 0.0f;
        inverse.mRow[2].x = pose.mRow[0].z;
        inverse.mRow[2].y = pose.mRow[1].z;
        inverse.mRow[2].z = pose.mRow[2].z;
        inverse.mRow[2].w = 0.0f;
        turnByRows(&inverse.mRow[3], &pose.mRow[3], &inverse.mRow[0]);
        inverse.mRow[3].x = -inverse.mRow[3].x;
        inverse.mRow[3].y = -inverse.mRow[3].y;
        inverse.mRow[3].z = -inverse.mRow[3].z;
    }
    if (unit->mpAttachPoints->mAlternateWheels) {
        if (unit->mpPlayer) {
            cPlayerController* pad = reinterpret_cast<cPlayerController*>(unit->mpPlayer);
            f32 axisNegative = inputOf(pad, 6);
            f32 axisPositive = inputOf(pad, 7);
            f32 axisSteer = axisPositive - axisNegative;
            f32 sideNegative = pad->mbLeftDisabled ? 0.0f : pad->mInputLeft;
            f32 sidePositive = pad->mbRightDisabled ? 0.0f : pad->mInputRight;
            f32 sideways = sidePositive - sideNegative;
            f32 target;
            if (__fabs(axisSteer) > fabs(sideways)) {
                target = 0.7853982f * axisSteer;
            } else {
                target = 0.7853982f * sideways;
            }
            f32 step = 0.05f * target;
            unit->mpAttachPoints->mSteerAngle = kNearlyOne * unit->mpAttachPoints->mSteerAngle + step;
        } else {
            f32 rate = unit->getSurfaceController()->mTurnRate;
            unit->mpAttachPoints->mSteerAngle = 0.7853982f * ((3.0f * rate) / unit->getPhysicsController()->getParams()->maxTurnRate);
        }
        unit->mpAttachPoints->mSteerAngle = clampSteerAngle(unit->mpAttachPoints->mSteerAngle);
    }
    f32 average = 0.0f;
    u32 count = 0;
    for (i = 0; i < 12; i++) {
        sAttachPoint* wheel = &unit->mpAttachPoints->mWheels[i];
        sContactNode* node;
        if (wheel && (node = wheel->mpNode) && node->mpInfo) {
            if (wheel->mAlternate) {
                if ((u32)sWheelTags[i] == 'a') {
                    physVehicleWriteWheelMatrixForId(handle, &pose, &inverse, 'b', &probes[i]);
                }
                if ((u32)sWheelTags[i] == 'h') {
                    physVehicleWriteWheelMatrixForId(handle, &pose, &inverse, 'i', &probes[i]);
                }
            } else {
                physVehicleWriteWheelMatrixForId(handle, &pose, &inverse, sWheelTags[i], &probes[i]);
            }
            count++;
            average += probes[i].mHeight;
        }
    }
    average /= (f32)count;
    f32 upper, lower;
    upper = average + 0.1f * average;
    lower = average - 0.1f * average;
    for (i = 0; i < 12; i++) {
        sAttachPoint* wheel = &unit->mpAttachPoints->mWheels[i];
        sContactNode* node;
        if (wheel && (node = wheel->mpNode) && node->mpInfo) {
            resetRotation(node);
            f32 across = probes[i].mSpinAcross;
            f32 along = probes[i].mSpinAlong;
            f32 spin = wheelSpinOf(along, across);
            if (wheel->mAlternate) {
                steerAboutY(node, unit->mpAttachPoints->mSteerAngle);
            }
            spinAboutX(node, spin);
            f32 drop = probes[i].mHeight - wheel->mLocalPosition.y;
            f32 offset = clampByOd(drop, -1.0f, 0.25f);
            if (unit->mpAttachPoints->mpTreadModelRoot) {
                node->mLocalPosition.y = clampByOd(probes[i].mHeight, lower, upper);
                cReflectedPhysicsParams* params = unit->getCurrentPhysicsBase()->mPhysicsParams;
                node->mLocalPosition.y += params->mTrackThickness;
            } else {
                node->mLocalPosition.y = wheel->mLocalPosition.y + offset;
            }
            node->mLocalPosition.x = wheel->mLocalPosition.x;
            node->mLocalPosition.z = wheel->mLocalPosition.z;
            node->mLocalPosition.w = 1.0f;
            if (node->mpSecond && node->mpSecond->mpInfo && node->mpSecond->mpInfo->mKind == 0xF6) {
                sContactNode* child = node->mpSecond;
                rotationOf(child) = conjugateOf(node);
                if (unit->mpAttachPoints->mWheels[i].mAlternate) {
                    steerAboutY(child, unit->mpAttachPoints->mSteerAngle);
                }
            }
        }
    }
}

cUnitCarrierBase* cSurfaceVehicle::getCarrierBase() {
    return mpTypeData;
}

// cUnit's default (cSurfaceVehicle overrides it)
cSeatBase** cUnit::getSeatData() {
    return 0;
}

// cUnit's default
cUnitSensor* cUnit::getNavigationController() {
    return 0;
}

// the three rigid-body masses added up
f32 cSurfaceVehiclePhysics::getTotalMass() {
    cReflectedPhysicsParams* body = mpParams->mPhysicsParams;
    return body->mBarrelMass + (body->mChassisMass + body->mTurretMass);
}

extern "C" void surfaceVehicleKeepMessageDispatch(cUnitTouchMessage* touch, cObjectInReachMessage* reach, void* queue) {
    touch->cUnitTouchMessage::dispatch(queue);
    reach->cObjectInReachMessage::dispatch(queue);
}

void* cWaterVehicle::getWaterController() {
    return &mMovementController;
}

cUnitSensor* cCharacter::getNavigationController() {
    return 0;
}

// the type data's reflected `mass`
f32 cCharacter::getMass() {
    return reinterpret_cast<cCharacterBase*>(getTypeData())->mass;
}

int cModelInstance::advanceAnimation(f32) {
    return 0;
}

f32 kSurfaceVehicleBlastScale = 1.2f;   // cSurfaceVehicle::applyBlast's blast factor
f32 gUnitReachMargin = 8.0f;   // the margin added to the units' reach

