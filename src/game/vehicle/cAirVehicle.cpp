// Air vehicles: the type data (sAirVehicleBase) and cAirVehicle.
// CAIRVEHICLE_COPIES_LATE: the headers leave five inline bodies (three destructors, ~cUnitCarrierBase,
// cDamagedMessage::send) to this file, which defines them further down, next to the cUnit / cUnitCarrier
// functions it holds.
#define CAIRVEHICLE_COPIES_LATE
#include "game/cAirVehicleRigSetup.h"
#include "game/net/cOrderMessage.h"
#include "game/sAirVehicleBase.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehiclePhysicsBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "MSL/math.h"
#include "game/cWaypoint.h"
#include "game/cWorldObject.h"
#include "game/cAnimatedModel.h"
#include "game/cAirVehicleSounds.h"
#include "game/cWeapon.h"
#include "game/sWeaponBase.h"
#include "game/cUnitBrain.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cActionStack.h"
#include "game/net/cRemoteAirVehicleOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/cUnoccupiedAirVehicleOrder.h"
#include "game/cLevelSettings.h"
#include "game/sNodeTagQuery.h"
#include "game/cKeptDecal.h"
#include "game/cSeatBase.h"
#include "game/cAirVehicleNetState.h"
#include "game/net/cGame.h"
#include "game/net/cMsgClassId.h"
#include "game/cProbeHit.h"
#include "game/frame_time.h"
#include "game/net/cPlayerControllers.h"
#include "game/fastSqrt.h"
#include "game/sVectorXZ.h"
#include "game/msl_math_calls.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cLandOrderMessage.h"
#include "game/net/cAerialAttackOrder.h"
#include "game/net/cAerialDodgeOrder.h"
#include "game/sExplodeBase.h"
#include "game/unit_state_calls.h"
#include "game/cMemTag.h"
#include "game/net/sTreeNode.h"
#include "game/cPolynode.h"
#include "game/cGroundProbe.h"
#include "game/cViewer.h"
#include "game/cCamera.h"
#include "game/cWorld.h"
#include "game/net/sProbe.h"
#include "game/cEffectManager.h"
#include "game/cTequilaEffect.h"
#include "game/cMatrix4x4.h"
#include "game/cMovingUnit.h"
#include "game/net/cPlayerController.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroup.h"
#include "game/cFlightData.h"
#include "game/cFxStringBuf.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSInt16PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#include "game/cAirVehiclePhysics.h"
#include "game/scalar_ops.h"
#include "game/cUnit.h"
#include "game/cArmyAllegiance.h"
#include "game/cInputHelpers.h"
#include "game/cUnitCarrier.h"
#include "game/cProjectile.h"
#include "game/cCubicCurve.h"
#include "game/fxMath.h"
#include "game/cWorldQuadtree.h"
#include "game/cSceneRenderer.h"

extern cMemTag gLevelTag;       // the memory tag the sound state is allocated with

class cAirVehiclePhysicsBase;
class sProjectileBase;

extern "C" {
cActionStack* unitGetActions(cUnit* unit);
int unitHasLocalPlayer(cUnit* unit);
void unitStartPlayerRumble(cUnit* unit, f32 damage);
void unitStartDamageFlash(cUnit* unit, f32 damage);

int unitIsCommandedByLocalPlayer(cPlayerControllers* players, cUnit* unit);
int unitNotifyPlayer(cUnit* unit);
void unitReleaseShadow(cUnit* unit);
f32 objectQueryGroundHeight(cWorldObject* object);
bool seatIsOccupied(sSeat* seat);
}

// the node tags the rig collects: two kinds for the rotor lists, seven single nodes
u8 gAirVehicleSingleNodeTags[7] = {0x86, 0x87, 0x8A, 0x8B, 0x88, 0x89, 0xAC};
u8 gAirVehicleNodeTagsA[2] = {0x1C, 0x1E};
u8 gAirVehicleNodeTagsB[2] = {0x1B, 0x1D};

s32 gOrderMessageTypeId;                    // the type id of cOrderMessage's own dispatch
s8 gOrderMessageTypeIdGuard;                     // its guard

s32 gFollowWaypointOrderMessageTypeId;                    // the type id of the order cFollowWaypointOrderMessage
s8 gFollowWaypointOrderMessageTypeIdGuard;                     // its guard

s32 gLandOrderMessageTypeId;                    // the type id of the order cLandOrderMessage
s8 gLandOrderMessageTypeIdGuard;                     // its guard

#include "game/cDamagedMessage.h"
#include "game/cExplosion.h"

extern cMsgClassId gUnitMsgClassId;     // cUnit's handler list (cUnit)

extern sVector4 gZeroVector4;         // the inputs' start values
extern const sVector3 kVec3Zero;  // the controller's starting values
extern f32 gFrameTime;             // the time of one frame
extern u32 gNumLocalViews;            // the number of local views

// as cCharacter's (cCharacter::onUpdate)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15) : mAmount(0.0f), mpSource(source) {
    mFlag15 = flag15;
    mFlag16 = 1;
    mFlag14 = flag14;
}

inline cLandOrderMessage::cLandOrderMessage() : mPos(gOrigin), mbUnloadPassengers(0), mRadius(20.0f), mHeading(-1) {}   // inline as in scriptBindings (LandAirUnit)

// the order's constructor is inline (FollowWaypoint, scriptBindings, builds it the same way)
inline cFollowWaypointOrderMessage::cFollowWaypointOrderMessage() : mpWaypoint(0), mPos(gOrigin), mScale(1.0f), mbLinkable(0) {}

REFLECT_REGISTER_PROPERTY(sAirVehicleBase)
REFLECT_SAVE(sAirVehicleBase)
REFLECT_CREATE(sAirVehicleBase)
REFLECT_ISKINDOF(sAirVehicleBase, cUnitCarrierBase)

REFLECT_RESOLVE(sAirVehicleBase, cUnitCarrierBase)

REFLECT_GET_CLASS(sAirVehicleBase)

REFLECT_PROPERTIES(sAirVehicleBase, cUnitCarrierBase)

REFLECT_REGISTER_PROPERTY(cAirVehicle)

// REFLECT_SAVE's body: the base cAirVehicleController has a save of its own, so the reflection one is named through cReflect
void cAirVehicle::save(cWriter* writer) {
    if (!static_cast<cReflect*>(this)->skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

REFLECT_CREATE(cAirVehicle)
REFLECT_ISKINDOF(cAirVehicle, cVehicle)

REFLECT_RESOLVE(cAirVehicle, cVehicle)

REFLECT_GET_CLASS(cAirVehicle)

REFLECT_PROPERTIES(cAirVehicle, cVehicle)

// ---- static data and property tables ----
// sAirVehicleBase's registrar is split into five objects at the group boundaries and inside SpecialEffects;
// the extra four do no work of their own.
// The resource members' definitions, as in cSurfaceVehicle.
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

// one entry of a member array registered under a name of its own (GroundDust_<surface>)
#define REFLECT_PROPERTY_ELEMENT(DefClass, Class, TypeName, Name, Member, Index)                                         static DefClass s_##Member##Index(TypeName, Name, Class::registerProperty, offsetof(Class, Member[Index]), 1, 4)

REFLECT_STATICS(sAirVehicleBase, cUnitCarrierBase, sAirVehicleBase::create,
                cTypeLink("cSimpleTequilaTaggedEffectBase") | cTypeLink("cImpactTableTaggedEffectBase")
                    | cTypeLink("cSprite") | cTypeLink("sWeaponBase"))

REFLECT_REGISTRAR(sAirVehicleBaseRegistrar, sAirVehicleBaseProperties)

inline sAirVehicleBaseRegistrar::sAirVehicleBaseRegistrar() {
    static cPropertyGroup sNormalControls(cFxString("NormalControls"), cFxStringBuf("Normal Scroll Region Controls"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegion, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUp, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDown, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mRevConCameraAngleUp, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mRevConCameraAngleDown, 1, 4);
    static cPropertyGroupEnd sNormalControlsEnd;

    static cPropertyGroup sAdvancedControls(cFxString("AdvancedControls"), cFxStringBuf("Advanced Scroll Region Controls"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDownAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mRevConCameraAngleUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mRevConCameraAngleDownAdvanced, 1, 4);
    static cPropertyGroupEnd sAdvancedControlsEnd;
    REFLECT_PROPERTY(cEnumPropertyDef, sAirVehicleBase, "eBoolean", mDisableStrafeWhenNotLocked, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cAirVehiclePhysicsBase", mPhysicsBase, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sAirVehicleBase, "sUInt32", mUnitFlags, 1, 4);

}

REFLECT_REGISTRAR_STRIPPED(sAirVehicleBaseRegistrar2, sAirVehicleBaseProperties2)

inline sAirVehicleBaseRegistrar2::sAirVehicleBaseRegistrar2() {
    static cPropertyGroup sSpecialEffects(cFxString("SpecialEffects"), cFxStringBuf("Special Effects"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_STONE", GroundDust, 0);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_WOOD", GroundDust, 1);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_METAL", GroundDust, 2);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_FLESH", GroundDust, 3);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_WATER", GroundDust, 4);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_GRAVEL", GroundDust, 5);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_SAND", GroundDust, 6);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_SNOW", GroundDust, 7);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_MUD", GroundDust, 8);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_GRASS", GroundDust, 9);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_AIRBURST", GroundDust, 10);
}

REFLECT_REGISTRAR_STRIPPED(sAirVehicleBaseRegistrar2b, sAirVehicleBaseProperties2b)

inline sAirVehicleBaseRegistrar2b::sAirVehicleBaseRegistrar2b() {
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_ROAD", GroundDust, 11);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_CLOTH", GroundDust, 12);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_UNDERWATER", GroundDust, 13);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_PATH", GroundDust, 14);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_FOLIAGE", GroundDust, 15);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_CORNFIELD", GroundDust, 16);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_METAL_WOOD_HYBRID", GroundDust, 17);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_XYLVANIAN_STONE", GroundDust, 23);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_ICE", GroundDust, 24);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_CONCRETE", GroundDust, 25);
    REFLECT_PROPERTY_ELEMENT(cTequilaEffectResource, sAirVehicleBase, "cTequilaEffect", "GroundDust_NEROCYTE", GroundDust, 26);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mLandingEffectMaxHeight, 1, 4);
    static cPropertyGroupEnd sSpecialEffectsEnd;

}

REFLECT_REGISTRAR_STRIPPED(sAirVehicleBaseRegistrar3, sAirVehicleBaseProperties3)

inline sAirVehicleBaseRegistrar3::sAirVehicleBaseRegistrar3() {
    static cPropertyGroup sStartStates(cFxString("StartStates"), cFxStringBuf("Start States And Properties"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, sAirVehicleBase, "eAiUnitState", startState, 1, 4);
    static cPropertyGroupEnd sStartStatesEnd;

    static cPropertyGroup sCombatProperties(cFxString("CombatProperties"), cFxStringBuf("Combat Properties"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", flyByAttackProb, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", attackModeChangeTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", flyOutDist, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", wpEffectiveRange, 1, 4);
    REFLECT_PROPERTY(cSInt16PropertyDef, sAirVehicleBase, "sInt16", critDamageLevel, 1, 2);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mDodgeTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mMissileLoseLockHeight, 1, 4);
    static cPropertyGroupEnd sCombatPropertiesEnd;

    static cPropertyGroup sAirVehicleResources(cFxString("AirVehicleResources"), cFxStringBuf("Air Vehicle Resources"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cNodeHierarchyResource, sAirVehicleBase, "cNodeHierarchy", model, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, sAirVehicleBase, "cNodeHierarchy", deadModel, 1, 4);
    static cPropertyGroupEnd sAirVehicleResourcesEnd;

    static cPropertyGroup sEffects(cFxString("Effects"), cFxStringBuf("Effect Information"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cTextureResource, sAirVehicleBase, "cTexture", mpScorchTexture, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mfGroundLightFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mfGroundLightColourSaturation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mfGroundLightHeightFadeOff, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;

}

REFLECT_REGISTRAR_STRIPPED(sAirVehicleBaseRegistrar4, sAirVehicleBaseProperties4)

inline sAirVehicleBaseRegistrar4::sAirVehicleBaseRegistrar4() {
    static cPropertyGroup sStrafeAttackGroup(cFxString("StrafeAttackGroup"), cFxStringBuf("Properties of the strafe attack"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", strafeAttackProb, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", minStrafeAttackRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", maxStrafeAttackRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", strafeFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", strafeChangeTime, 1, 4);
    static cPropertyGroupEnd sStrafeAttackGroupEnd;

    static cPropertyGroup sDistanceAttackGroup(cFxString("DistanceAttackGroup"), cFxStringBuf("Properties of the distance attack"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", distAttackProb, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", minDistAttackRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", maxDistAttackRange, 1, 4);
    static cPropertyGroupEnd sDistanceAttackGroupEnd;

    static cPropertyGroup sExplosionType(cFxString("ExplosionType"), cFxStringBuf("Explosion Types"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "sExplodeBase", explodeType, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "sExplodeBase", airExplodeType, 1, 4);
    static cPropertyGroupEnd sExplosionTypeEnd;

    static cPropertyGroup sCameraVectors(cFxString("CameraVectors"), cFxStringBuf("Camera Properties"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mCamPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mCamPos2, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mCamLookPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mCamLookPos2, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mCamCloseUpPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mMultiplayerCamPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mMultiplayerCamLookPos, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, sAirVehicleBase, "sVector4", mPivotOffset, 1, 16);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat32", mLagFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat32", mMaximumCameraSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat32", mVerticalMovementPitchFactor, 1, 4);
    static cPropertyGroupEnd sCameraVectorsEnd;

    static cPropertyGroup sSound(cFxString("Sound"), cFxStringBuf("Sound"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cAirVehicleSoundBase", mpSoundBase, 1, 4);
    static cPropertyGroupEnd sSoundEnd;

    static cPropertyGroup sCollisionDamage(cFxString("CollisionDamage"), cFxStringBuf("Collision Damage"), &sAirVehicleBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mObjectCollisionDamageRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mGroundCollisionDamageRate, 1, 4);
    static cPropertyGroupEnd sCollisionDamageEnd;
    REFLECT_PROPERTY(cObjectPropertyDef, sAirVehicleBase, "cSprite", mUnitSprite, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sAirVehicleBase, "sFloat", mPlayerOnlyPickupRange, 1, 4);
}

REFLECT_STATICS(cAirVehicle, cVehicle, cAirVehicle::create,
                cTypeLink("sAirVehicleBase") | cTypeLink("cTroop") | cTypeLink("cHorse") | cTypeLink("cGroundVehicle")
                    | cTypeLink("cWaypoint"))

REFLECT_REGISTRAR(cAirVehicleRegistrar, sAirVehicleProperties)

inline cAirVehicleRegistrar::cAirVehicleRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicle, "sAirVehicleBase", mBase, 1, 4);

    static cPropertyGroup sAVehiclePassengers(cFxString("AVehiclePassengers"), cFxStringBuf("Passengers"), &cAirVehicle::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicle, "cUnit", mPassenger, 10, 4);
    static cPropertyGroupEnd sAVehiclePassengersEnd;
}

u8 gAirVehicleTypeCount;                    // the number of air vehicle types
sAirVehicleBase* gAirVehicleTypes;      // the air vehicle type table

// The camera block's defaults
inline sAirVehicleCamera::sAirVehicleCamera() {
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

sAirVehicleBase::sAirVehicleBase() {
    model = 0;
    deadModel = 0;
    mpScorchTexture = 0;
    flyByAttackProb = 0.0f;
    strafeAttackProb = 0.0f;
    distAttackProb = 0.0f;
    attackModeChangeTime = 0.0f;
    minStrafeAttackRange = 0.0f;
    maxStrafeAttackRange = 0.0f;
    strafeFactor = 0.0f;
    strafeChangeTime = 0.0f;
    minDistAttackRange = 0.0f;
    maxDistAttackRange = 0.0f;
    flyOutDist = 0.0f;
    wpEffectiveRange = 0.0f;
    mPlayerOnlyPickupRange = 0.0f;
    mCollideType = 0;
    mCollideWith = 0;
    mDodgeTime = 2.0f;
    mfGroundLightHeightFadeOff = 15.0f;
    mfGroundLightFactor = 1.0f;
    mfGroundLightColourSaturation = 0.0f;
    mMissileLoseLockHeight = 15.0f;
    mDamageStage = 0;
    critDamageLevel = 0;
    startState = -1;
    explodeType = 0;
    airExplodeType = 0;
    mPhysicsBase = 0;
    mpSoundBase = 0;
    mObjectCollisionDamageRate = 10.0f;
    mGroundCollisionDamageRate = 10.0f;
    mLandingEffectMaxHeight = 10.0f;
    for (int i = 0; i < 27; i++) {
        GroundDust[i] = 0;
    }
}

int sAirVehicleBase::getPool() {
    return 0;
}

void sAirVehicleBase::endCreate() {
}

void sAirVehicleBase::onLevelLoaded() {
    cUnitBase::onLevelLoaded();                         // skips cUnitCarrierBase's empty onLevelLoaded
    f32 sum = flyByAttackProb + strafeAttackProb + distAttackProb;
    if (0.0f == sum) {
        flyByAttackProb = 0.33f;
        strafeAttackProb = 0.33f;
        distAttackProb = 0.34f;
    } else {
        flyByAttackProb /= sum;
        strafeAttackProb /= sum;
        distAttackProb /= sum;
    }
    mCollideWith = 0x801003C0;                        // a flag mask, not an address
    mCollideType = armyGetMask(mArmy) | 0x80;
    if (attackModeChangeTime < 2.0f) {
        attackModeChangeTime = 2.0f;
    }
    mObjectCollisionDamageRate *= 10.0f;
    mGroundCollisionDamageRate *= 10.0f;
    mUnitFlags |= 0x1000;
    if (mUnitSubType == 4) {
        mUnitFlags |= 0x20;
    }
    mShadowFlags |= 1;
}

// the vehicle's start-up (cSurfaceVehicle::onLevelLoaded's counterpart)
void cAirVehicle::onLevelLoaded() {
    cUnit::onLevelLoaded();
    if (mStartWaypoint && !mStartWaypoint->isKindOf(&cWaypoint::sClass)) {
        mStartWaypoint = 0;
    }
    createFlight(mBase->mPhysicsBase);
    cAirVehicleRig::initRig(this, mBase, &gAirVehicleRigSetup);
    cAirVehicleControls::initLimits(this, mBase);
    unitSetModel(this, 1, getTypeFlags(), 0);
    mFlags &= ~0x1000;
    mFlags |= 0x100;
    if (mFlags & 0x80) {
        mFlags |= 0x1200;
    }
    initSeats(getCarrierBase()->mSeatData);
    for (u32 i = 0; i < 10; i++) {
        if (getSeat(i)->mpData) {
            if (bulletFallsAtEndOfLife(getSeat(i)->mpData->mpType->BulletType)) {
                mbFiresFallingBullets = 1;
            }
        }
    }
    mUnitFlags |= getInfo()->mUnitFlags;
    psCopyVec4(&mLastFreePosition, &reinterpret_cast<cWorldObject*>(getBody())->mPosition);
    angleHistoryInit(&mYawHistory, 10, mFlightAngles.y);
    State = 1;
    mLifePhase = -1;
    unitActivate(this);
    unitStartAction(reinterpret_cast<cUnitBrain*>(mpBrain), createDefaultOrder(0));
    getSeats()->seatPassengers(mPassenger, getCarrierBase()->mSeatData);
    if (getSeats()->hasDriver() && mStartWaypoint) {
        cFollowWaypointOrderMessage order;
        order.mpWaypoint = mStartWaypoint;
        order.mPos.x = 0.0f;
        order.mPos.z = 0.0f;
        order.mScale = mBase->wpEffectiveRange;
        order.mpOwner = reinterpret_cast<cOrderOwner*>(this);
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &order, getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId));
    }
    placeOnGround();
    if (mpModel) {
        if (getAirController()->isGroundState()) {
            cAirVehicleRig::mBladeSpeed = 0.0f;
            mpModel->playAnimation(3, 0.0f);
        } else {
            mpModel->playAnimation(1, 0.0f);
        }
        attachTaggedEffects(this, mpModel->mpNode, mBase->mTaggedEffectBase, 0);
    }
    if (mBase->mpSoundBase) {
        mpSounds = new (gLevelTag, 0) cAirVehicleSounds(mBase->mpSoundBase);
        if (mpSounds) {
            mpSounds->mpSourcePosition = &mPosition;
        }
    }
    if (!(mUnitFlags & 0x100000) || !isManned()) {
        unitSetArmy(this, getInfo()->mArmy);
    }
    psCopyVec4(&mLastFreePosition, &mPosition);
}

void cAirVehicle::onLevelStart() {
    cUnit::onLevelStart();
    if (unitGetActions(this)->mpCurrent && unitGetActions(this)->mpCurrent->getOrderType() == 1 && !unitHasLocalPlayer(this)) {
        actionStackStopCurrent(unitGetActions(this));
        cOrder* orders = createDefaultOrder(0);
        actionStackPushAction(unitGetActions(this), orders);
    }
}

cOrder* cAirVehicle::createDefaultOrder(int flag) {
    if (mRemote) {
        return new cRemoteAirVehicleOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    } else if (getSeats() && getSeats()->hasDriver()) {
        if (flag) {
            cUnitBase* none;                     // passed uninitialised
            return createIdleOrder(none, 30.0f);
        }
        if (unitHasLocalPlayer(this)) {
            return new cWaitOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0, 0, 0.0f);
        }
        return new cStopAndGuardOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0, &mPosition, getInfo()->mDefensiveRadius);
    }
    return new cUnoccupiedAirVehicleOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));
}

void cAirVehicle::onDamaged(f32 damage, cReflect*, int) {
    unitStartPlayerRumble(this, damage);
    unitStartDamageFlash(this, damage);
}

// the draw's joint filter (modelDrawJoints with the vehicle as its data): a joint of a tag airVehicleIsJointShown lets show that
// isPlayerOwned also passes (its data argument 0: the filter type takes (node, data))
extern "C" bool airVehicleDrawJointFilter(sTreeNode* node, cAirVehicle* vehicle) {
    if (node->mpOwner && airVehicleIsJointShown(vehicle, (u8)node->mpOwner->mId)) {
        return isPlayerOwned(node, 0);
    }
    return false;
}

void cAirVehicle::updateSeatWeapons() {
    if (getAirController()->mFlightState == 3 || getAirController()->mFlightState == 2) {
        cUnitCarrier::updateSeatWeapons();
    }
}

f32 cAirVehicle::getBrakingLevel() {
    return 0.0f;
}

f32 cAirVehicle::getHeadlightLevel() {
    return 0.0f;
}

// the rig's blade speed (mBladeSpeed) over the flight data's mMaxBladeSpeed (or the inputs' third value), clamped to 0..1
f32 cAirVehicle::getThrottleLevel() {
    cFlightData* data = mpFlightPhysics->mpPhysics->mFlightMode;
    f32 value;
    if (0.0f == data->mForwardMinSpeed) {
        value = cAirVehicleRig::mBladeSpeed / data->mMaxBladeSpeed;
    } else {
        value = cAirVehicleControls::mInputs[2];
    }
    value = clampByNamedDifferences(value, 0.0f, 1.0f);
    return value;
}

f32 cAirVehicle::getSpeedLevel() {
    return mForwardSpeedRatio;
}

f32 cAirVehicle::getDirtLevel() {
    return 0.0f;
}

// the cloud cover of a player's air vehicle: its height above mGroundHeight eased into mRelativeHeight, scaled between the level's
// cloud start and full heights, times mForwardSpeedRatio
extern "C" f32 airVehicleUpdateCloudValue(cAirVehicle* vehicle) {
    if (!vehicle->mpPlayer) {
        return 0.0f;
    }
    f32 start = gLevelSettings->mCloudStartHeight;
    f32 full = gLevelSettings->mCloudFullHeight;
    if (full <= start) {
        return 0.0f;
    }
    cFlightData* data = vehicle->mpFlightPhysics->mpPhysics->mFlightMode;
    f32 floor = vehicle->cUnit::mGroundHeight;
    f32 value = 0.5f * vehicle->mRelativeHeight + 0.5f * ((vehicle->mPosition.y - floor) / data->mMaxHAG);
    { f32 d = 1.0f - value; value = d >= 0.0f ? value : 1.0f; }
    f32 cover = 0.0f;
    { f32 d = value - cover; value = d >= 0.0f ? value : cover; }
    vehicle->mRelativeHeight = value;
    f32 cloudStartHeight = gLevelSettings->mCloudStartHeight;
    f32 above = vehicle->mRelativeHeight - cloudStartHeight;
    if (above < cover) {
        cover = 0.0f;
    } else {
        cover = above / (gLevelSettings->mCloudFullHeight - gLevelSettings->mCloudStartHeight);
        if (cover > 1.0f) { cover = 1.0f; }
    }
    return vehicle->mForwardSpeedRatio * cover;
}

// the type data's effects and surface
cTequilaEffect* cAirVehicle::getTakingDamageEffect() {
    return mBase->mTakingDamageEffect;
}

cTequilaEffect* cAirVehicle::getDrowningEffect() {
    return mBase->mDrowningEffect;
}

cTequilaEffect* cAirVehicle::getTakingHealingEffect() {
    return mBase->mTakingHealingEffect;
}

s8 cAirVehicle::getSurface() {
    return mBase->mSurfaceType;
}

// the nodes the rig turns: up to 8 of the kinds gAirVehicleNodeTagsA and gAirVehicleNodeTagsB, and one of each gAirVehicleSingleNodeTags kind
void cAirVehicle::onModelSet() {
    sNodeTagQuery query;
    cAirVehicleRig::clear();
    if (!(mFlags & 0x100000)) {
        {
            u32 count;
            u32 i;
            u32 left;
            left = 8;
            count = 0;
            for (i = 0; i < 2; i++) {
                if (count < 8) {
                    query.mType = gAirVehicleNodeTagsA[i];
                    query.mMaximum = left;
                    query.mCount = 0;
                    query.mpNodes = &mpRotorNodesA[count];
                    query.mpParents = 0;
                    modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
                    left -= query.mCount;
                    count += query.mCount;
                }
            }
            mRotorNodeCount = count;
        }
        {
            u32 i;
            u32 left;
            u32 count;
            left = 8;
            count = 0;
            for (i = 0; i < 2; i++) {
                if (count < 8) {
                    query.mType = gAirVehicleNodeTagsB[i];
                    query.mMaximum = left;
                    query.mCount = 0;
                    query.mpNodes = &mpRotorNodesB[count];
                    query.mpParents = 0;
                    modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
                    left -= query.mCount;
                    count += query.mCount;
                }
            }
        }
        cModelNode* nodes[7] = {0, 0, 0, 0, 0, 0, 0};
        for (u32 i = 0; i < 7; i++) {
            query.mType = gAirVehicleSingleNodeTags[i];
            query.mMaximum = 1;
            query.mCount = 0;
            query.mpNodes = &nodes[i];
            query.mpParents = 0;
            modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        }
        for (u32 i = 0; i < 7; i++) {
            mpPoseNodes[i] = nodes[i];
        }
    }
}

// the dying update: the air explosion once (flag 0x10 of mAirFlags), else the wreck falls; when done, the weapons and sound stop and state 3
int cAirVehicle::updateDying() {
    unitUpdateDeathScoreEffect(this);
    int done;
    if (mAirFlags & 0x10) {
        mAirFlags &= ~0x10;
        done = explodeInAir();
    } else {
        done = airVehicleUpdateWreckFall(this);
    }
    if (done) {
        stopWeaponsAndSound();
        mLifePhase = 3;
    }
    return done;
}

// the type data's airExplodeType goes off at the vehicle (the dead model after it); 1 when the explosion's flags end the
// vehicle (flag 1, and not 4 or else 0x400)
int cAirVehicle::explodeInAir() {
    int done = 0;
    int flags = explodeGetObjFlags(mBase->airExplodeType);
    if ((flags & 1) && (!(flags & 4) || (flags & 0x400))) {
        done = 1;
    }
    cAirVehicleRig::clear();
    cObjectId id;
    id.mValue = mId;
    explosionSpawn(mBase->airExplodeType, reinterpret_cast<const sMatrix*>(&mRight), this, 0, &id, 0, 0, 0.0f);
    if (mBase->deadModel) {
        unitSetModel(this, 3, 0, 0);
    }
    mGroundDust.stop(0);
    mpGroundDustEffect = 0;
    return done;
}

extern "C" {
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);
void unitSetAngularVelocity(cPhysicsObject* unit, const sVector4* angularVelocity);
}
extern f32 gGravityStep;           // the gravity of one frame (cGameLoop)

// psScale4 with the high pair loaded through its own pointer
template <class V> inline V psScale4Split(const V& a, register f32 s) {
    V t;
    register V* d = &t;
    register const V* v = &a;
    register const void* v8 = (const char*)&a + 8;
    register f32 xy, zw, rxy, rzw;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 0(v8), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    return t;
}

extern "C" {
void unitSetDrawColour(cUnit* unit, int);
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*, cAirVehicle*), cAirVehicle* data);
}
extern u8 gAlphaLevel;     // the draw state's alpha level (drawState)
extern u8 gDrawPass;     // the draw pass
extern u32 gDrawStateFlags;    // draw state flags (sSprite)
extern cViewer* gCurrentView;   // the view being drawn

extern f32 gLowestClearance;
extern sVector4 gGroundClearanceNormal;
extern sVector4 gGroundClearanceCorner;

// the wreck falls: a rotor vehicle (a node in the rotor table) turns about y as its spin slows, the others fall by the
// frame's gravity; the velocity slowed and applied; on reaching the floor the controller traces (mGroundHeight) the ground explosion (above the
// water), the dead model, and done; in the water the fall slows and the water explosion goes off once
extern "C" int airVehicleUpdateWreckFall(cAirVehicle* vehicle) {
    sVector4 velocity = vehicle->mVelocity;
    if (vehicle->cAirVehicleRig::mpRotorNodesA[0]) {
        sVector4 spin = vehicle->cUnit::mAngularVelocity;
        f32 frame = gFrameTime;
        spin.y += vehicle->mpFlightPhysics->mpPhysics->mFallingSpinAcc;
        spin.y *= 0.9f;
        f32 angle = spin.y * frame;
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateYZFirst(&vehicle->mRight, sine, cosine);
        unitSetAngularVelocity(reinterpret_cast<cPhysicsObject*>(vehicle), &spin);
        velocity.y -= vehicle->mpFlightPhysics->mpPhysics->mFallingVertAcc;
    } else {
        velocity.y += gGravityStep;
    }
    psScaleVec4PairsInPlace(velocity, 0.99f);
    unitSetVelocity(reinterpret_cast<cPhysicsObject*>(vehicle), &velocity);
    f32 dt = gFrameTime;
    sVector4 step = psScale4Split(velocity, dt);
    psAddVec3To(vehicle->getBody()->mTransform[3], &step);
    f32 water;
    f32 floor;
    water = gWorld->mWaterLevel;
    f32 y = vehicle->getBody()->mTransform[3][1];
    vehicle->cUnit::mGroundHeight = vehicle->getAirController()->traceGround();
    floor = vehicle->cUnit::mGroundHeight;
    if (y < floor) {
        vehicle->getBody()->mTransform[3][1] = floor;
        vehicle->cUnit::mSpeed = 0.0f;
        if (!(vehicle->mStateFlags & 4) && y > water) {
            if (vehicle->mBase->explodeType) {
                vehicle->cAirVehicleRig::clear();
                cObjectId id;
                id.mValue = vehicle->mId;
                explosionSpawn(vehicle->mBase->explodeType, reinterpret_cast<const sMatrix*>(&vehicle->mRight), vehicle, 0, &id, 0, 0, 0.0f);
            }
            vehicle->mStateFlags |= 4;
        }
        if (!(vehicle->mStateFlags & 2)) {
            if (vehicle->mBase->deadModel) {
                unitSetModel(vehicle, 3, 0, 0);
            } else {
                modelSetShapeFlags(vehicle->mpModel, 0);
            }
            vehicle->mStateFlags |= 2;
            vehicle->setMaterialFlags(2);
        }
        vehicle->mGroundDust.stop(0);
        vehicle->mpGroundDustEffect = 0;
        return 1;
    }
    if (y <= water) {
        velocity.y *= 0.9f;
        if (!(vehicle->mStateFlags & 8)) {
            if (vehicle->mBase->explodeType) {
                vehicle->cAirVehicleRig::clear();
                cObjectId id;
                id.mValue = vehicle->mId;
                explosionSpawn(vehicle->mBase->explodeType, reinterpret_cast<const sMatrix*>(&vehicle->mRight), vehicle, 0, &id, 0, 0, 0.0f);
            }
            vehicle->mStateFlags |= 8;
        }
    }
    vehicle->mFlags |= 0x60000;
    return 0;
}

// the dead vehicle's update: the local player is told, the wreck fades out over the type data's decay time
void cAirVehicle::updateDead() {
    unitUpdateDeathScoreEffect(this);
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
        unitNotifyPlayer(this);
    }
    if (!(mFlags & 0x1000)) {
        if (mBase->mDeadModelDecayTime > 0.0f) {
            f32 step = gFrameTime;
            mFadeTimer += step;
            if (mFadeTimer < mBase->mDeadModelDecayTime) {
                f32 decay = mBase->mDeadModelDecayTime;
                mAlpha = (u8)(255.0f * (mBase->mDeadModelDecayTime - mFadeTimer) / decay);
            } else {
                mAlpha = 0.0f;
                unitReleaseShadow(this);
                mFlags |= 0x1000;
            }
        }
    }
}

// revived: the model rebuilt with its seats and effects, the physics state and the controller reset
void cAirVehicle::revive(int revive) {
    cUnit::revive(revive);
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
        unitSetModel(this, 1, getTypeFlags(), 0);
        initSeats(mBase->mSeatData);
        attachTaggedEffects(this, mpModel->mpNode, mBase->mTaggedEffectBase, 0);
    }
    sFlightPhysicsView* physics = mpFlightPhysics;
    if (physics) {
        psCopyVec4HiFirst(&physics->mNudge, &gOrigin);
        reinterpret_cast<cAirVehiclePhysics*>(physics)->resetRoll();
        sVector3 start = kVec3Zero;
        physics->mPitchTarget = start.x;
        physics->mYawTarget = start.y;
        physics->mBankTarget = start.z;
    }
    getAirController()->resetState();
}

// a row of the body's matrix: 0 right, 1 up, 2 forward
static inline const sVector4& bodyRow(cAirVehicle* vehicle, int index) {
    return (&reinterpret_cast<cWorldObject*>(vehicle->getBody())->mRight)[index];
}

// the vehicle (re)starts: the physics and controller state reset, the heading taken from the body's facing, the random
// sway (unit flag 8), the animation by the controller's, then cUnitCarrier's onAddToWorld
void cAirVehicle::onAddToWorld() {
    sFlightPhysicsView* physics = mpFlightPhysics;
    void* dest = cAirVehicleControls::mInputs;
    psCopyVec4HiFirst(dest, &gZeroVector4);
    mAirFlags = 0;
    if (physics) {
        psCopyVec4HiFirst(&physics->mNudge, &gOrigin);
        reinterpret_cast<cAirVehiclePhysics*>(physics)->resetRoll();
        sVector3 start = kVec3Zero;
        physics->mPitchTarget = start.x;
        physics->mYawTarget = start.y;
        physics->mBankTarget = start.z;
    }
    mbCrashed = 0;
    mUnitFlags |= 0x200000;
    sVectorXZ forward;
    forward.x = reinterpret_cast<cWorldObject*>(getBody())->mForward.x;
    forward.z = reinterpret_cast<cWorldObject*>(getBody())->mForward.z;
    f32 lengthSq = forward.x * forward.x + forward.z * forward.z;
    f32 length = psSqrtNewton(lengthSq);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        forward.x *= scale;
        forward.z *= scale;
    } else {
        forward.z = 0.0f;
        forward.x = 0.0f;
    }
    sVector3 angles = cUnit::mFlightAngles;
    angles.y = mathAsinClamped(forward.x);
    if (forward.z < 0.0f) {
        angles.y = 3.1415927f - angles.y;
    }
    if (angles.y < 0.0f) {
        angles.y += 6.2831855f;
    }
    mpFlightPhysics->mHeading = angles.y;
    angleHistoryPush(&mYawHistory, angles.y);
    angles.z = 0.0f;
    angles.x = 0.0f;
    cUnit::mFlightAngles = angles;
    if (mUnitFlags & 8) {
        cAirVehicleController::mWobblePhases.x = randomFloatBelow(6.2831855f);
        cAirVehicleController::mWobblePhases.y = randomFloatBelow(6.2831855f);
        cAirVehicleController::mWobblePhases.z = randomFloatBelow(6.2831855f);
        void* sway = &this->cAirVehicleController::mWobbleOffset;
        psCopyVec4(sway, &gOrigin);
        // each body axis by its angle's sine, twenty units, added to the sway offset
        psAddVec3(&this->cAirVehicleController::mWobbleOffset, &this->cAirVehicleController::mWobbleOffset,
                  &scaled(scaled(bodyRow(this, 0), sinf(cAirVehicleController::mWobblePhases.x)), 20.0f));
        psAddVec3(&this->cAirVehicleController::mWobbleOffset, &this->cAirVehicleController::mWobbleOffset,
                  &scaled(scaled(bodyRow(this, 1), sinf(cAirVehicleController::mWobblePhases.y)), 20.0f));
        psAddVec3(&this->cAirVehicleController::mWobbleOffset, &this->cAirVehicleController::mWobbleOffset,
                  &scaled(scaled(bodyRow(this, 2), sinf(cAirVehicleController::mWobblePhases.z)), 20.0f));
    }
    if (mbPassengersSeated) {
        placeOnGround();
        if (mpModel) {
            if (getAirController()->isGroundState()) {
                cAirVehicleRig::mBladeSpeed = 0.0f;
                mpModel->playAnimation(3, 0.0f);
            } else {
                mpModel->playAnimation(1, 0.0f);
            }
            attachTaggedEffects(this, mpModel->mpNode, mBase->mTaggedEffectBase, 0);
        }
    }
    cUnitCarrier::onAddToWorld();
}

// the spawn placement: the floor (mGroundHeight) from the controller's, raised to the ground; the spawn matrix with
// the floor's height unless the first seat is taken; mCruiseHeight keeps the height
void cAirVehicle::getSpawnPlacement(sVector4* matrix) {
    cUnit::mGroundHeight = getAirController()->traceGround();
    f32 ground = objectQueryGroundHeight(this);
    if (ground > cUnit::mGroundHeight) {
        cUnit::mGroundHeight = ground;
    }
    psCopyMtx44(matrix, &spawnMatrix);
    if (!seatIsOccupied(getSeat(0))) {
        matrix[3].y = cUnit::mGroundHeight;
    }
    mCruiseHeight = matrix[3].y;
}

cAirVehicle::cAirVehicle()
    : cAirVehicleController(reinterpret_cast<cMovingUnit*>(this)), mBase(0), mbFiresFallingBullets(0), mFireAnimEndTime(0.0f), mpGroundDustEffect(0), mpSounds(0), mAirFlags(0),
      mAimPitch(0.0f), mNextDodgeTime(0.0f), mbRollStartedRecently(0), mForwardSpeedRatio(0.0f), mPrevGroundHeight(0.0f) {
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cAirVehicleNetState(this);
    }
    for (int i = 0; i < 10; i++) {
        mPassenger[i] = 0;
    }
}

// the shadow goes, the seats of every air vehicle type are freed, then the sound state
cAirVehicle::~cAirVehicle() {
    cKeptDecal* decal = mpShadowDecal;
    if (decal) {
        if (decal->mpOwner == this) {
            decal->release();
        }
        mpShadowDecal = 0;
    }
    for (u32 type = 0; type < gAirVehicleTypeCount; type++) {
        for (u32 i = 0; i < 10; i++) {
            if (gAirVehicleTypes[type].mSeatData[i]) {
                delete[] gAirVehicleTypes[type].mSeatData[i];
            }
            gAirVehicleTypes[type].mSeatData[i] = 0;
        }
    }
    if (mpSounds) {
        delete mpSounds;
    }
}

int cAirVehicle::getPool() {
    return 0;
}

void cAirVehicle::endCreate() {
}

static inline f32 clampByIfs(f32 x, f32 lo, f32 hi) { f32 d = hi - x; if (d < 0.0f) { x = hi; } d = x - lo; if (d < 0.0f) { x = lo; } return x; }
// the vehicle's sound state, read where it is used
static inline cAirVehicleSounds* soundStateOf(const cAirVehicle* vehicle) {
    return vehicle->mpSounds;
}

// the frame update: held by a carrier (nothing), a wreck, not started, or flying: the carrier, the engine
// sound, the play-area bounds (the world's 2048 less the model's size times 1.3, at least 100) and the height between the
// controller's floor and 10000, the shadow, the passengers, the speed over the physics data's top speed (0 to 1)
int cAirVehicle::onUpdate() {
    if (mpModel->mFlags & 0x3C) {
        mDrawFlags |= 1;
    } else {
        mDrawFlags &= ~1;
    }
    if (isDestroyed()) {
        return 0;
    }
    if (!objectIsLive(this) && (mFlags & 0x1000)) {
        unitUpdateScript(this);
        if (mRevivable) {
            unitTryRevive(this);
        }
        // the camera distance, never below 1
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
    unitCarrierUpdate(this);
    if (State == 0) {
        cCamera* nearest = 0;
        f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
        f32 above = height - 1.0f;
        mCameraDistance = above >= 0.0f ? height : 1.0f;
        return 1;
    }
    if (objectIsLive(this)) {
        if (mpSounds) {
            mpSounds->updateEngine(reinterpret_cast<const sVector4*>(getBody()->mTransform[3]));
        }
        mFlags |= 0x20000;
    }
    if (canApplyMovement()) {
        static_cast<cAirVehicleController&>(*this).applyMovement();
    }
    mbHoverHeld = 0;
    if (mFlags & 0x40000) {
        f32 size = mpModel->mpResource->mSize;
        size *= 1.3f;
        f32 margin = maxByDifference(size, 100.0f);
        sProbeBody* body = getBody();
        body->mTransform[3][0] = clampByIfs(getBody()->mTransform[3][0], -2048.0f + margin, 2048.0f - margin);
        body = getBody();
        body->mTransform[3][2] = clampByIfs(getBody()->mTransform[3][2], -2048.0f + margin, 2048.0f - margin);
        body = getBody();
        body->mTransform[3][1] = clampByIfs(getBody()->mTransform[3][1], getAirController()->traceGround(), 10000.0f);
        worldPlaceModel(gWorld, mpModel, &mRight, !(mUnitFlags & 0x80));
        if (State && ((mDrawFlags & 1) || (mUnitFlags & 0x200000)) && !(mFlags & 0x1000)
            && (!(mFlags & 0x100000) || (getLifeState() == 2 && mLifePhase != 3))) {
            mDrawFlags |= 4;
        } else {
            mDrawFlags &= ~4;
        }
        mFlags &= ~0x40000;
    }
    cCamera* nearest = 0;
    f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
    f32 above = height - 1.0f;
    mCameraDistance = above >= 0.0f ? height : 1.0f;
    if (mAlpha > 1.0f) {
        unitUpdateShadow(this);
    }
    if (objectIsLive(this)) {
        static_cast<cAirVehicleRig&>(*this).animateJoints();
    }
    refreshModelPlacement(0);
    if (objectIsLive(this)) {
        updateTaggedEffects(this, isSphereInFrustum(mDrawFlags & 1, &mPosition, 0, mEffects.mRadius));
    }
    airVehicleUpdateGroundDust(this);
    if (mpSounds) {
        f32 lift, throttle;
        throttle = cAirVehicleRig::mBladeSpeed;
        lift = cUnit::mSpeed;
        mpSounds->mCurveInput[0] = throttle;
        soundStateOf(this)->mCurveInput[1] = lift;
    }
    worldPlaceModel(gWorld, mpModel, &mRight, 1);
    refreshModelPlacement(0);
    sVector4 velocity = mVelocity;
    f32 speed = vecLength(&velocity);
    f32 ratio = speed / mpFlightPhysics->mpPhysics->mFlightMode->mForwardMaxSpeed;
    mForwardSpeedRatio = clampByIfs(ratio, 0.0f, 1.0f);
    return 1;
}

// RollAirUnit's roll: while the controller is in state 3 and the physics may, a roll one way or the other
extern "C" void airVehicleStartRandomRoll(cAirVehicle* vehicle) {
    sFlightPhysicsView* physics = vehicle->mpFlightPhysics;
    if (physics && reinterpret_cast<cAirVehiclePhysics*>(physics)->canRoll() && vehicle->getAirController()->mFlightState == 3) {
        u8 roll = randomByteBelow(100);
        int mode = 1;
        if (roll > 50) {
            mode = 2;
        }
        reinterpret_cast<cAirVehiclePhysics*>(physics)->startRoll(mode, 1);
    }
}

// as with the modes 5 / 4 and no flag (onKilled's)
extern "C" void airVehicleStartRandomRollUnchecked(cAirVehicle* vehicle) {
    sFlightPhysicsView* physics = vehicle->mpFlightPhysics;
    if (physics && vehicle->getAirController()->mFlightState == 3) {
        u8 roll = randomByteBelow(100);
        int mode = 5;
        if (roll > 50) {
            mode = 4;
        }
        reinterpret_cast<cAirVehiclePhysics*>(physics)->startRoll(mode, 0);
    }
}

// cUnitSensor is the controller (cMovementController), which holds the ground probe: its mGroundHit is the probe's mHit
static inline const cGroundProbe* sensorGroundProbe(const cUnitSensor* sensor) {
    return reinterpret_cast<const cGroundProbe*>(reinterpret_cast<const u8*>(&sensor->mGroundHit) - offsetof(cGroundProbe, mHit));
}

static inline void copyProbeHit(cProbeHit* d, const cProbeHit* s) {
    psCopyVec4(&d->mPosition, &s->mPosition);
    psCopyVec4(&d->mNormal, &s->mNormal);
    d->mMask = s->mMask;
    d->mFlags = s->mFlags;
    d->mCells = s->mCells;
    *reinterpret_cast<u32*>(d->mColour) = *reinterpret_cast<const u32*>(s->mColour);
    d->mpObject = s->mpObject;
}

// the probe copied member by member (its vectors as pairs, the hit's colour as one word; the hit's last word
// is not copied)
static inline void copyGroundProbe(cGroundProbe* d, const cGroundProbe* s) {
    psCopyVec4Pairs(d->mStart, &s->mStart);
    psCopyVec4(&d->mAim, &s->mAim);
    copyProbeHit(&d->mHit, &s->mHit);
    copyVector(&d->mEnd, &s->mEnd);
    d->mObjectId = s->mObjectId;
    d->mScale = s->mScale;
    d->mFlag = s->mFlag;
    d->mpOwner = s->mpOwner;
    d->mSurface = s->mSurface;
}

// the landing dust: the ground under the vehicle (its own trace when remote, else the controller's probe), the
// effect of its surface (the water's above the ground) while the vehicle is lower than the type data's landing effect height,
// the intensity falling with the height and scaled by the speed over the physics data's
extern "C" void airVehicleUpdateGroundDust(cAirVehicle* vehicle) {
    f32 topSpeed;
    f32 ground;
    f32 height;
    f32 intensity;
    f32 water;
    cGroundProbe probe;
    if (vehicle->mRemote) {
        vehicle->cWorldObject::traceGround(&probe);
    } else {
        copyGroundProbe(&probe, sensorGroundProbe(vehicle->getMoveController()));
    }
    height = 0.0f;
    intensity = height;
    water = gWorld->mWaterLevel;
    bool onObject = probe.mObjectId != gNoObject[0];
    ground = probe.mStart.y;
    if (objectIsLive(vehicle) && vehicle->State) {
        topSpeed = vehicle->mpFlightPhysics->mpPhysics->mFlightMode->mMaxBladeSpeed;
        f32 scale = 1.0f;
        if (topSpeed > 0.0f) {
            scale = vehicle->cAirVehicleRig::mBladeSpeed / topSpeed;
        }
        if (scale) {
            if (onObject) {
                height = probe.mEnd.y;
            } else {
                height = (water - ground) >= 0.0f ? water : ground;
            }
            f32 t = (vehicle->mPosition.y - height) / vehicle->mBase->mLandingEffectMaxHeight;
            t = clampInPlace(t, 0.0f, 1.0f);
            intensity = (1.0f - t) * scale;
        }
    }
    cTequilaEffect* effect = 0;
    if (intensity > 0.0f) {
        s8 surface;
        if (onObject) {
            surface = probe.mSurface;
        } else if (water >= ground) {
            surface = 4;
        } else {
            surface = probe.mHit.getSurface();
        }
        if (surface != -1 && surface < 27) {
            effect = vehicle->mBase->GroundDust[surface];
        }
    }
    cMatrix4x4 attach;
    if (effect) {
        psCopyMtx44Row3(&attach, &gIdentityMatrix);
        attach.m[3][0] = vehicle->mPosition.x;
        attach.m[3][1] = height;
        attach.m[3][2] = vehicle->mPosition.z;
        if (!isSphereInFrustum(0, reinterpret_cast<const sVector4*>(attach.m[3]), 0, effect->mRadius)) {
            effect = 0;
        }
    }
    if (effect != vehicle->mpGroundDustEffect) {
        if (effect) {
            gEffectManager->start(reinterpret_cast<const cEffectDef*>(effect), &vehicle->mGroundDust, 0, 0, 0);
        } else {
            vehicle->mGroundDust.stop(0);
        }
        vehicle->mpGroundDustEffect = effect;
    }
    if (vehicle->mpGroundDustEffect) {
        vehicle->mGroundDust.setIntensity(0, 100.0f * intensity);
        vehicle->mGroundDust.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&attach));
    }
}

// the lower half of the clamp (as cSurfaceVehicle's)
static inline f32 atLeast(f32 x, f32 lo) {
    return (x - lo) >= 0.0f ? x : lo;
}

// as cSurfaceVehicle's (cSurfaceVehicle::draw)
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

static inline bool isDrawn(cAirVehicle* unit) {
    if (!unit->State || (unit->mFlags & 0x1000)) {
        return false;
    }
    return isSeenInView(unit->getCollisionModel()->mFlags, gCurrentView->mId);
}

static inline f32 clampByTernOd(f32 x, f32 lo, f32 hi) { f32 r; f32 d = hi - x; if (d >= 0.0f) { r = x; } else { r = hi; } d = r - lo; if (d < 0.0f) { r = lo; } return r; }
// the vehicle's alpha, read where it is used
static inline f32 alphaOf(const cAirVehicle* vehicle) {
    return vehicle->mAlpha;
}

// draws the vehicle when its model is seen in the view being drawn: the passengers, the alpha level for a
// fading vehicle, the ground light by the height over mGroundHeight (full at the ground, none from the type data's fade-off height up),
// the scorch texture and the joints the filter lets show
void cAirVehicle::draw() {
    mDrawFlags &= ~0x800;
    bool seen = isDrawn(this);
    if (mpModel && seen) {
        if (objectIsLive(this)) {
            carrierPlacePassengers(this, seen, 0xFF);
        }
        f32 alpha = mAlpha;
        u8 savedLevel = 0xFF;
        u8 savedPass = 0;
        mDrawAlpha = (u8)alpha;
        if (mAlpha < 255.0f) {
            savedLevel = gAlphaLevel;
            savedPass = gDrawPass;
            u8 level = (u8)mAlpha;
            if (savedLevel != level) {
                gAlphaLevel = level;
            }
            gDrawPass = 1;
        }
        f32 height = mPosition.y - cUnit::mGroundHeight;
        sAirVehicleBase* base = mBase;
        f32 fade = base->mfGroundLightHeightFadeOff;
        height = clampByTernOd(height, 0.0f, fade);
        if (fade > 0.0f) {
            height *= 1.0f / fade;
        }
        height = clampByTernOd(height, 0.0f, 1.0f);
        setLightColour(getGroundLightColour(), (1.0f - height) * base->mfGroundLightFactor, base->mfGroundLightColourSaturation);
        scorchTextureApplyForHealth(&static_cast<cDestroyableMaterial&>(*this), mBase->mpScorchTexture);
        unitSetDrawColour(this, 0);
        if (mFlags & 0x20000) {
            mpModel->placeJoints();
            mFlags &= ~0x20000;
        }
        modelDrawJoints(mpModel, airVehicleDrawJointFilter, this);
        gDrawStateFlags &= ~2;
        if (!(mFlags & 0x100000) && (mpModel->mFlags & 0x3C)) {
            mDrawFlags |= 0x800;
        }
        mDrawAlpha = (u8)alphaOf(this);
        if (mAlpha < 255.0f) {
            if (gAlphaLevel != savedLevel) {
                gAlphaLevel = savedLevel;
            }
            gDrawPass = savedPass;
        }
    }
}

// the damage taken (cSurfaceVehicle::reduceHealth's counterpart)
void cAirVehicle::reduceHealth(int amount, cUnit* attacker) {
    if (unitCanTakeDamage(this)) {
        getMaterial()->addHealth((f32)-amount);
        cDamagedMessage message(reinterpret_cast<cNetObject*>(attacker ? attacker : this), false, !mRemote);
        message.send(&static_cast<cMsgQueue&>(*this));
        mpLastAttacker = attacker;
    }
}

// the unit leaves play: the controller's state 10, the air explosion chance (always with a ground explosion type, else one
// in two), then cUnit's onKilled and mLifePhase 2
void cAirVehicle::onKilled(cUnit* unit, int a, int b) {
    cAirVehicleController* controller = getAirController();
    controller->mFlightState = 10;
    airVehicleStartRandomRollUnchecked(this);
    mAirFlags &= ~0x10;
    if (mBase->airExplodeType) {
        if (mBase->explodeType || randomFloatBelow(1.0f) < 0.5f) {
            mAirFlags |= 0x10;
        }
    }
    cUnit::onKilled(unit, a, b);
    mLifePhase = 2;
}

// the weapons stop and the sound state lets its voices go
void cAirVehicle::stopWeaponsAndSound() {
    unitStopWeapons(this);
    if (mpSounds) {
        mpSounds->release();
    }
}

// whether a node of the tag shows: the 0x1C / 0x1E nodes not while the rig's blade speed (mBladeSpeed) is below the flight data's
// mMinBladeSpeed, the 0x1B / 0x1D nodes not while it is at or above it
extern "C" int airVehicleIsJointShown(cAirVehicle* vehicle, u32 tag) {
    if ((tag == 0x1C || tag == 0x1E) && vehicle->cAirVehicleRig::mBladeSpeed < vehicle->mpFlightPhysics->mpPhysics->mFlightMode->mMinBladeSpeed) {
        return 0;
    }
    if ((tag == 0x1B || tag == 0x1D) && vehicle->cAirVehicleRig::mBladeSpeed >= vehicle->mpFlightPhysics->mpPhysics->mFlightMode->mMinBladeSpeed) {
        return 0;
    }
    return 1;
}

// puts the unit in a seat (cSurfaceVehicle::unloadSeat's counterpart), the lights off first; the result stays gNoObject
cObjectIdRef cAirVehicle::unloadSeat(u8 seat, const sVector3* position, f32 heading, u8 send) {
    clearLightFlags(7);
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    cUnit* unit = removeUnitFromSeat(seat);
    if (unit) {
        unit->exitCarrier(this, seat, position, heading);
        cUnit::mSeatRefreshTimer = 0.1f;
        if (gGame.mIsNetworkGame && send) {
            gGame.mpSession->mpMessages->sendSlotVacateForUnit((cNetObject*)unit, (cNetObject*)this, seat, (mMaterialFlags >> 6) & 1);
        }
    }
    return result;
}

// the position, half the model's radius up
sVector4Ret cAirVehicle::getBodyCentre() {
    cAnimatedModel* model = mpModel;
    sVector4Ret position;
    psCopyVec4(&position, &mPosition);
    if (model) {
        position.y += model->mBoundingRadius / 2.0f;
    }
    return position;
}

void cAirVehicle::updateFlightPhysics() {
    reinterpret_cast<cAirVehiclePhysics*>(mpFlightPhysics)->update();
}

void cAirVehicle::onTouchObject(cUnit*, sVector4*) {
}

void cAirVehicle::onPlayerLeaving() {
}

void cAirVehicle::onPlayerEntered() {
}

void cAirVehicle::onOccupied() {
}

// the order to land where the vehicle is (cLandOrderMessage, as LandAirUnit's)
void cAirVehicle::onEmptied() {
    cLandOrderMessage order;
    psCopyVec4(&order.mPos, &mPosition);
    msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &order, getEventTypeId(gLandOrderMessageTypeIdGuard, gLandOrderMessageTypeId));
}

int cAirVehicle::getMovementState(int) {
    return getAirController()->isGroundState() ? 4 : 1;
}

// the next dodge, mDodgeTime times 0.2 to 1.1 from now
void cAirVehicle::setNextDodgeTime() {
    f32 now = gGameTime;
    sAirVehicleBase* base = mBase;
    mNextDodgeTime = now + base->mDodgeTime * (0.2f + randomFloatBelow(0.9f));
}

cOrder* cAirVehicle::createAttackOrder(cReflect* object, int kind, const sVector4*) {
    return new cAerialAttackOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), kind, object, 0.0f);
}

cOrder* cAirVehicle::createDodgeOrder(void* arg) {
    return new cAerialDodgeOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), reinterpret_cast<int>(reinterpret_cast<u8*>(arg) + 8));
}

// the dodge time has passed and the controller is in state 3
bool cAirVehicle::canDodge() {
    f32 now = gGameTime;
    f32 until = mNextDodgeTime;
    if (until < now) {
        return cAirVehicleController::mFlightState == 3;
    }
    return false;
}

// below the type data's missile lose-lock height over mGroundHeight
extern "C" int airVehicleIsBelowMissileLoseLockHeight(cAirVehicle* vehicle) {
    f32 floor = vehicle->cUnit::mGroundHeight;
    return vehicle->mPosition.y < floor + vehicle->mBase->mMissileLoseLockHeight;
}

// cAirVehicleController's test: a unit of icon 0x61 the local player commands, whose player's aim has picked an object
// while its aim flag is set
extern "C" bool airVehicleHasPlayerAimTarget(cAirVehicle* vehicle) {
    bool isIcon = vehicle->getInfo()->unitIcon == 0x61;
    if (isIcon && unitIsCommandedByLocalPlayer(gPlayerControllers, vehicle)) {
        cPlayerController* player = reinterpret_cast<cPlayerController*>(vehicle->mpPlayer);
        if (player && player->mbAimLocked && player->mpPicked) {
            return true;
        }
    }
    return false;
}

// the lowest ground clearance of the vehicle's 0x1F nodes for the local player's vehicle:
// below the ground, the probe's normal, the depth and the corner; else, while below mGroundHeight, the heading reversed, the depth
// under mGroundHeight and the position; the result is mSpeed then, else 0
extern "C" f32 airVehicleFindGroundContact(cAirVehicle* vehicle, sVector4* normal, f32* depth, sVector4* point) {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, vehicle) && vehicle->mpModel->mpNode) {
        gLowestClearance = 0.0f;
        modelNodeTreeWalk(vehicle->mpModel->mpNode, airVehicleProbeNodeCorners, 0, reinterpret_cast<sNodeTagQuery*>(vehicle));
        if (gLowestClearance < 0.0f) {
            psCopyVec4(normal, &gGroundClearanceNormal);
            *depth = -gLowestClearance;
            psCopyVec4(point, &gGroundClearanceCorner);
            return vehicle->cUnit::mSpeed;
        }
    }
    f32 floor = vehicle->cUnit::mGroundHeight;
    if (vehicle->mPosition.y < floor) {
        sVector4 away;
        psNeg3(&away, vehicle->cMovementController::mProbe.mAim);
        psCopyVec4(normal, &away);
        *depth = vehicle->cUnit::mGroundHeight - vehicle->mPosition.y;
        psCopyVec4(point, &vehicle->mPosition);
        return vehicle->cUnit::mSpeed;
    }
    return 0.0f;
}

f32 gLowestClearance;                     // the lowest clearance found (below 0: under the ground)
sVector4 gGroundClearanceNormal;               // its probe's normal
sVector4 gGroundClearanceCorner;               // and its corner

// the probe's colour read back through a volatile pointer
static inline void probeColourReread(const cGroundProbe& probe) {
    const volatile u8* colour = probe.mHit.mColour;
    colour[0];
    colour[1];
    colour[2];
    colour[3];
}

// modelNodeTreeWalk's callback: the four corners of a 0x1F node's box (the third one's x is the box's
// far z), turned by the node's matrix; each probed down, the lowest clearance kept with its probe's normal and corner
extern "C" void airVehicleProbeNodeCorners(cModelNode* __restrict node, cModelNode*, sNodeTagQuery*) {
    cPolynode* poly = (cPolynode*)node->mpPolynode;
    if (poly && poly->mId == 0x1F) {
        sVector4 b;
        sVector4 a;
        a = poly->mBoxA;
        b = poly->mBoxB;
        sVector4 corners[4];
        psCopyVec4Pairs(corners[0], &a);
        psCopyVec4(&corners[1], &a);
        corners[1].x = b.x;
        psCopyVec4(&corners[2], &a);
        corners[2].x = b.z;
        psCopyVec4(&corners[3], &b);
        corners[3].y = a.y;
        for (u32 i = 0; i < 4; i++) {
            psXformDir3(&corners[i], &corners[i], &node->mRight);
            psAddVec3ToA(&corners[i], &node->mPosition);
            cGroundProbe probe;
            probeColourReread(probe);
            psCopyVec4(&probe.mStart, &corners[i]);
            f32 clearance = corners[i].y - probe.trace(0);
            if (clearance < gLowestClearance) {
                gLowestClearance = clearance;
                psCopyVec4(&gGroundClearanceNormal, &probe.mAim);
                psCopyVec4(&gGroundClearanceCorner, &corners[i]);
            }
        }
    }
}

// leaves the world: the handle stopped, the sound state's voices let go, then cUnitCarrier's onRemoveFromWorld
void cAirVehicle::onRemoveFromWorld() {
    mGroundDust.stop(0);
    mpGroundDustEffect = 0;
    if (mpSounds) {
        mpSounds->release();
    }
    cUnitCarrier::onRemoveFromWorld();
}

// mFireAnimEndTime, the weapon's hold time (the weapon sets it two seconds ahead when it fires and clears it when it stops)
extern "C" void airVehicleStartFireAnimTimer(cAirVehicle* vehicle) {
    f32 now = gGameTime;
    vehicle->mFireAnimEndTime = now + 2.0f;
}

extern "C" void airVehicleClearFireAnimTimer(cAirVehicle* vehicle) {
    vehicle->mFireAnimEndTime = 0.0f;
}

int cAirVehicle::getTargetClassMask() {
    return 2;
}

// the implicit destructor (see CAIRVEHICLE_COPIES_LATE)
inline cUnitCarrierBase::~cUnitCarrierBase() {}

// cUnitCarrier's seat queries
sSeat* cUnitCarrier::getSeat(u32 index) {
    if (index < 10) {
        return &mSeatArray[index];
    }
    return 0;
}

int cUnitCarrier::getVehicleSeatCount() {
    return mVehicleSeatCount;
}

bool cUnitCarrier::hasPassengers() {
    bool result = false;
    if (getCount() && getPassengerCount()) {
        result = true;
    }
    return result;
}

bool cUnitCarrier::isEmpty() {
    bool result = false;
    if (getCount() && !getPassengerCount() && !mAutomaticSeatCount) {
        result = true;
    }
    return result;
}

bool cUnitCarrier::hasNoPassengers() {
    bool result = false;
    if (getCount() && !getPassengerCount()) {
        result = true;
    }
    return result;
}

// the carrier is full, every seat taken
bool cUnitCarrier::isFull() {
    return getPassengerCount() >= getSeatCount();
}

// the first seat is taken, automatic or a phantom
bool cUnitCarrier::isDriverSeatOccupied() {
    bool result;
    sSeat* seat = getSeat(0);
    if (seat) {
        result = false;
        if (seat->mpUnit || seatIsAutomatic(seat) || seatIsPhantom(seat)) {
            result = true;
        }
    } else {
        result = false;
    }
    return result;
}

bool cUnitCarrier::hasDriver() {
    bool result;
    sSeat* seat = getSeat(0);
    if (seat) {
        result = false;
        if (seat->mpUnit || seatIsAutomatic(seat) || seatIsPhantom(seat)) {
            result = true;
        }
    } else {
        result = false;
    }
    return result;
}

bool cUnitCarrier::isTransferable() {
    return isManned();
}

cSeatBase* cUnitCarrier::getSeatBase(int seat) {
    return mpSeatBases[seat];
}

void cUnitCarrier::releaseUnseatedPlayer() {
}

// 1 while the health is at or below the type data's catch-fire level
int cUnitCarrier::isCatchingFire() {
    return getHealthPercent() <= getCarrierBase()->mCatchFireHealth;
}

int cUnitCarrier::chooseSeatForUnit(cUnit*, int) {
    return -1;
}

// the first seat's weapon
cAttachedWeapon* cUnitCarrier::getPrimaryWeapon() {
    return reinterpret_cast<cAttachedWeapon*>(mSeatArray[0].mpData);
}

bool cUnitCarrier::isSeatTaken(int index) {
    bool result;
    sSeat* seat = getSeat(index);
    if (seat) {
        result = false;
        if (seat->mpUnit || seatIsAutomatic(seat) || seatIsPhantom(seat)) {
            result = true;
        }
    } else {
        result = false;
    }
    return result;
}

// cAirVehicle's short virtuals (the type data's values, the bases' upcasts, constants)
u32 cAirVehicle::getTypeFlags() {
    return mBase->mCollideType;
}

cUnitCarrierBase* cAirVehicle::getCarrierBase() {
    return mBase;
}

cUnitBase* cAirVehicle::getInfo() {
    return mBase;
}

cAirVehicleController* cAirVehicle::getAirController() {
    return this;
}

// cUnitSensor (cMovingUnit.h) is the callers' view of the movement controller cMovementController
cUnitSensor* cAirVehicle::getMoveController() {
    return reinterpret_cast<cUnitSensor*>(static_cast<cAirVehicleController*>(this));
}

f32 cAirVehicle::getMass() {
    return mpFlightPhysics->mpPhysics->mMass;
}

// the camera points: the multiplayer ones with more than one view
sVector4Copy* cAirVehicle::getCamPos() {
    if (gNumLocalViews > 1) {
        return &mBase->mMultiplayerCamPos;
    }
    return &mBase->mCamPos;
}

sVector4Copy* cAirVehicle::getCamLookPos() {
    if (gNumLocalViews > 1) {
        return &mBase->mMultiplayerCamLookPos;
    }
    return &mBase->mCamLookPos;
}

sVector4Copy* cAirVehicle::getCamPos2() {
    return &mBase->mCamPos2;
}

sVector4Copy* cAirVehicle::getCamLookPos2() {
    if (gNumLocalViews > 1) {
        return &mBase->mMultiplayerCamLookPos;
    }
    return &mBase->mCamLookPos2;
}

sVector4Copy* cAirVehicle::getCamFocusOffset() const {
    return &mBase->mCamFocusOffset;
}

sVector4Copy* cAirVehicle::getPivotOffset() {
    return &mBase->mPivotOffset;
}

u16 cAirVehicle::getMaxHealth() {
    return getInfo()->mMaxHealth;
}

const u32* cAirVehicle::getDamageTypes(int) {
    return mBase->mDamageType;
}

const f32* cAirVehicle::getDamageFactors(int) {
    return mBase->mDamageFactor;
}

f32 cAirVehicle::getDefaultDamageFactor(int) {
    return mBase->mDefaultDamageFactor;
}

cNodeHierarchy* cAirVehicle::getDeadModel() {
    return mBase->deadModel;
}

int cAirVehicle::getUpdateKey() {
    return 0x30000000;
}

int cAirVehicle::getDrawKey() {
    return 0x30000000;
}

void cAirVehicle::teleport(cUnit* unit, sVector3* position, f32 heading, int flag) {
    placeAt(unit, const_cast<sVector3*>(position), heading, flag);
}

// values of the physics data
f32 cAirVehicle::getPatrolSpeed() {
    return mpFlightPhysics->mpPhysics->mFlightMode->mCruiseSpeed;
}

f32 cAirVehicle::getMaxTurnRate() {
    return mpFlightPhysics->mpPhysics->mFlightMode->mMaxRotnRate;
}

f32 cAirVehicle::getStrafeSpeed() {
    return mpFlightPhysics->mpPhysics->mFlightMode->mStrafeTopSpeed;
}

f32 cAirVehicle::getBackwardSpeed() {
    return mpFlightPhysics->mpPhysics->mFlightMode->mBackwardMaxSpeed;
}

f32 cAirVehicle::getForwardSpeed() {
    return mpFlightPhysics->mpPhysics->mFlightMode->mForwardMaxSpeed;
}

f32 cAirVehicle::getTurnDamping() {
    return 0.0f;
}

cSeatBase** cAirVehicle::getSeatData() {
    return getCarrierBase()->mSeatData;
}

cNodeHierarchy* cAirVehicle::getModelResource() {
    return mBase->model;
}

u32 cAirVehicle::getTouchShapeMask() {
    return mBase->mCollideWith;
}

int cAirVehicle::getUnitCategory() {
    return 2;
}

f32 cAirVehicle::getDefaultHoverHeight() {
    return 50.0f;
}

f32 cAirVehicle::getPitch() {
    return mpFlightPhysics->mPitch;
}

f32 cAirVehicle::getHeading() {
    return angleHistoryGetOldest(&mYawHistory);
}

f32 cAirVehicle::getSightCone() {
    return getInfo()->mSightCone;
}

f32 cAirVehicle::getSightRange() {
    return getInfo()->mSightRange;
}

cAirVehicleControls* cAirVehicle::getAirControls() {
    return this;
}

cVehicleController* cAirVehicle::getVehicleController() {
    return this;
}

cUnitSensor* cAirVehicle::getNavigationController() {
    return reinterpret_cast<cUnitSensor*>(static_cast<cAirVehicleController*>(this));
}

void* cAirVehicle::getPartB8() {
    return static_cast<cMassInterface*>(this);
}

// the camera data base, null stays null
cUnitPartB4* cAirVehicle::getCameraData() {
    return this;
}

int cAirVehicle::getUnitSortKey() {
    return 0x10000000;
}

// cVehicle's seat list upcasts and empty seat hooks
cSeatList* cVehicle::getSeats() {
    return this;
}

void cVehicle::onSeatVacated(sSeat*) {
}

void cVehicle::onSeatTaken(sSeat*) {
}

cSeatList* cVehicle::getVehicleSeats() {
    return this;
}

// empty
extern "C" void modelInstanceStartAnimationDelayed() {
}

// three inline destructors (see CAIRVEHICLE_COPIES_LATE)
inline cUnitNetSender::~cUnitNetSender() {}

inline cVehicle::~cVehicle() {}

inline cAirVehicleControls::~cAirVehicleControls() {}

// cUnit's short virtuals
u8 cUnit::getLifeState() {
    return State;
}

sProbeMaterial* cUnit::getMaterial() {
    return this;
}

void cUnit::exitCarrier(cUnit*, u8, const sVector3*, f32) {
}

const sVector4* cUnit::getVelocity() {
    return &mVelocity;
}

u32 cUnit::getNumLeftBehindCollisionNodes() {
    return getInfo()->mNumLeftBehindCollisionNodes;
}

void* cUnit::getClassId() {
    return &gUnitMsgClassId;
}

bool cUnit::isIndestructible() {
    return false;
}

cUnitHolder* cUnit::getUnitHolder() {
    return 0;
}

int cUnit::goVisible() {
    mbInvisible = 0;
    return 1;
}

int cUnit::goInvisible() {
    mbInvisible = 1;
    return 1;
}

bool cUnit::canTransferControl() {
    return false;
}

void cUnit::clearRemote() {
    mRemote = false;
}

int cUnit::isTeleporting() {
    return 0;
}

bool cUnit::isMovingInFormation() {
    return false;
}

// the type data's ghost army, else the unit's own
int cUnit::getEffectiveArmy() {
    if (getInfo()->mGhostArmy == -1) {
        return mOwnerArmy;
    }
    return getInfo()->mGhostArmy;
}

int cUnit::boardCarrier(cUnit*, int) {
    return 0;
}

int cUnit::toggleDive() {
    return 1;
}

int cUnit::canBeTargeted() {
    return 1;
}

int cUnit::isHiddenFromRadar() {
    return 0;
}

sVector4Ret cUnit::getFacing() {
    sVector4Ret forward;
    f32 w;
    f32 z;
    f32 y;
    f32 x;
    x = mForward.x;
    y = mForward.y;
    z = mForward.z;
    w = mForward.w;
    forward.x = x;
    forward.y = y;
    forward.z = z;
    forward.w = w;
    return forward;
}

f32 cUnit::getHearingRange() {
    return getInfo()->mHearingRange;
}

f32 cUnit::getEngageRange() {
    return getSightRange();
}

f32 cUnit::getSightRange() {
    return 100.0f;
}

f32 cUnit::getRetargetTime() {
    return 3.0f;
}

int cUnit::getPickupType() {
    return -1;
}

int cUnit::getPathFindingMaxWaterDepth() {
    return getInfo()->mPathFindingMaxWaterDepth;
}

int cUnit::getPathFindingMinWaterDepth() {
    return getInfo()->mPathFindingMinWaterDepth;
}

int cUnit::getPathFindingMaxGradient() {
    return getInfo()->mPathFindingMaxGradient;
}

void cUnit::setScriptedFlag(int) {
}

void cUnit::setState(s32 value) {
    State = value;
}

cUnit* cUnit::findUnitForObject(cReflect*) {
    return 0;
}

int cUnit::hasTurretWeapon() {
    return 0;
}

f32 cUnit::getCollisionDamage() {
    return 0.0f;
}

int cUnit::getHelmetModel() {
    return 0;
}

void cUnit::drawCarried(int, f32) {
    draw();
}

f32 cUnit::getDrownFraction() {
    return 0.0f;
}

f32 cUnit::getAir() {
    return 1.0f;
}

bool cUnit::isOutOfAir() {
    return false;
}

sU8Color cUnit::adjustArmyColour(sU8Color colour) {
    return colour;
}

int cUnit::getTargetGroupType(cWorldObject*) {
    return getGroupType();
}

int cUnit::getUnitIcon() {
    return getInfo()->unitIcon;
}

void cUnit::applyRamForce(cUnit*, const sVector4*, f32, sVector4*) {
}

void cUnit::applyBlast(cReflect*, f32, sVector4*) {
}

f32 cUnit::getExtraRadius() {
    return 1.5f;
}

f32 cUnit::getFollowDistance() {
    return 10.0f;
}

int cUnit::getSpecialState() {
    return 0;
}

cTroopAnimationStateMachine* cUnit::getAnimationStateMachine() {
    return 0;
}

void* cUnit::getVelocityInterface() {
    return static_cast<cVelocityInterface*>(this);
}

// see CAIRVEHICLE_COPIES_LATE
inline void cDamagedMessage::send(void* queue) {
    msgQueueDispatch(queue, this, typeId());
}

// the movement controllers' default virtuals (cMovementController, cAirVehicleController)
void cMovementController::goalChanged() {
}

f32 cMovementController::getPushLengthSq() {
    return 0.0f;
}

int cMovementController::hasArrivedAtTarget() {
    return 1;
}

f32 cMovementController::getMinSlopeNormalY() {
    return 0.0f;
}

void cMovementController::onMoveQueryHit(sVector4*, sContactRecord*) {
}

int cMovementController::isJumping() {
    return 0;
}

int cMovementController::isSwimming() {
    return 0;
}

f32 cMovementController::stepTurnRate(f32) {
    return 0.0f;
}

void cAirVehicleController::stopMotion() {
    stop();
}

void cAirVehicleController::stop() {
    clearInputs(1);
}

f32 cAirVehicleController::getSpeed() {
    return 0.0f;
}

void cAirVehicleController::turnTowardsPosition(const sVector4*) {
}
