// cUnitBase and cUnit (the base of every unit: troops, vehicles, buildings).
#include "game/cDestroyableMaterial.h"
#include "game/cVelocityInterface.h"
#include "game/cUnitPartB4.h"
#include "game/cMassInterface.h"
#include "game/net/cNetObjectMessage.h"
#include "game/cUnitBase.h"
#include "game/cUnit.h"
#include "game/sPageEntry.h"
#include "game/ReflectClass.h"
#include "game/cSurfaceVehicleSounds.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cSurfaceVehicleSoundBase.h"
#include "game/cGroundVehicleEngineSoundBase.h"
#include "game/cSoundBase.h"
#include "game/cGroundProbe.h"
#include "game/cWorld.h"
#include "game/frame_time.h"
#include "game/ReflectBoilerplate.h"
#include "game/cPoolVisitor.h"
#include "game/cCapturePoint.h"
#include "game/sUnitScanQuery.h"
#include "game/cUnitBrain.h"
#include "game/cWeaponTable.h"
#include "game/cAnimatedModel.h"
#include "game/cKeptDecal.h"
#include "game/net/sRenderSettings.h"
#include "game/sVectorXZ.h"
#include "game/cDestroyableObject.h"
#include "game/cReflectionManager.h"
#include "game/cPhysicsObject.h"
#include "game/net/cMissionData.h"
#include "game/net/cMsgNode.h"
// The handlers' nodes.
struct cUnitHandlerNodes {
    MSG_HANDLER(cUnit, cSpawnMessage, onSpawn)
    MSG_HANDLER(cUnit, cDespawnMessage, onDespawn)
    MSG_HANDLER(cUnit, cAIAttackStyleMessage, onAIAttackStyle)
    MSG_HANDLER(cUnit, cAIMoveStyleMessage, onAIMoveStyle)
    MSG_HANDLER(cUnit, cCapturePointTakenMessage, onCapturePointTaken)
    MSG_HANDLER(cUnit, cNetDamageMessage, onNetDamage)
    MSG_HANDLER(cUnit, const cNetProjectileShotMessage, onNetProjectileShot)
    MSG_HANDLER(cUnit, cNetScatterShotMessage, onNetScatterShot)
};
// The message headers and the type ids this file defines.
#include "game/net/cExitCarrierMessage.h"
s32 gWaitOrderMessageTypeId;                               // the type id of the event cWaitOrderMessage (event_ids.h)
s8 gWaitOrderMessageTypeIdGuard;                                // its guard
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetScatterShotMessage.h"
s32 gPassengerLeftMessageTypeId;                               // the type id of cPassengerLeftMessage (event_ids.h)
s8 gPassengerLeftMessageTypeIdGuard;                                // its guard
#include "game/net/cSpawnMessage.h"
#include "game/net/cDespawnMessage.h"
#include "game/net/cAIAttackStyleMessage.h"
#include "game/net/cAIMoveStyleMessage.h"
s32 gPlacedOnGroundMessageTypeId;                               // the type id of cPlacedOnGroundMessage
s8 gPlacedOnGroundMessageTypeIdGuard;                                // its guard
s32 gCapturePointTakenMessageTypeId;                               // the type id of cCapturePointTakenMessage
s8 gCapturePointTakenMessageTypeIdGuard;                                // its guard
s32 gOutOfBoundsMessageTypeId;                               // the type id of cOutOfBoundsMessage
s8 gOutOfBoundsMessageTypeIdGuard;                                // its guard
#include "game/net/cNetObjectTable.h"
#include "game/cLevelSettings.h"
#include "game/cUnitNetSender.h"
#include "game/cNetDamageSender.h"
#include "game/sActionData.h"
#include "game/net/cSaveData.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/cTaggedEffectList.h"
#include "game/net/cObjectPoolList.h"
#include "game/cMemTag.h"
#include "game/cSprite.h"
#include "game/cHUD.h"
#include "game/cCamera.h"
#include "game/cCharacter.h"
#include "game/cSeatList.h"
#include "game/cNodeHierarchy.h"
#include "game/cRadarBlipList.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cPlayerControllers.h"
#include "game/cEffectManager.h"
#include "game/cEffectHandle.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/relation_calls.h"
#include "game/net/cPageManager.h"
#include "game/cUnitObjectTable.h"
#include "game/cSceneRenderer.h"
#include "game/cViewer.h"
#include "game/cCompoundFileLoader.h"
#include "game/cMovingUnit.h"
#include "game/cGrowPoolLists.h"
#include "game/cInstallationPoolEntry.h"
#include "game/cStrategicInstallation.h"
#include "game/cBailOutData.h"
#include "game/cAirVehicle.h"
#include "game/cDamageableBase.h"
#include "game/cDamagedMessage.h"
#include "game/net/cPassengerLeftMessage.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPlayerController.h"
#include "game/cWeapon.h"
#include "game/net/cNetObject.h"
#include "game/msl_math_calls.h"
#include "game/cWaterVehicle.h"
#include "game/sDestroyBase.h"
#include "game/sReviveSpot.h"
#include "game/cFxString8.h"
#include "game/cLuaScriptThread.h"
#include "game/fastSqrt.h"
#include "game/cProjectile.h"
#include "game/cExplosion.h"
#include "game/cBuildingImp.h"
#include "game/cBuildingImpBase.h"
#include "game/cDamageArmourBonus.h"
#include "game/radio_messages.h"
#include "game/sRadioId.h"
#include "game/cDestroyableMaterial.h"
#include "game/sProjectileBase.h"
#include "game/cCheatCodeReaderBase.h"
#include "game/net/cWaitOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/sSegmentQuery.h"
#include "game/collision_tests.h"
#include "game/tree_walks.h"
#include "game/cAimTargetSearch.h"
#include "game/net/cControlTransferMessage.h"
#include "game/net/cUnitRevivedMessage.h"
#include "game/cUnitGroupSelector.h"
#include "game/cArmyAllegiance.h"
#include "game/cPickup.h"
#include "game/sPickupBase.h"
#include "game/sAreaCylinder.h"
#include "game/cCapturePointTakenMessage.h"
#include "game/net/sNetVec4.h"
#include "game/cShotPower.h"
#include "game/cCharacterBase.h"
#include "game/cZonePoolEntry.h"
#include "game/cDamageZone.h"
#include "game/net/cActionStack.h"
#include "game/net/cPlacedOnGroundMessage.h"
#include "game/net/cOutOfBoundsMessage.h"
#include "game/net/cPathWorld.h"
#include "game/cFollowerList.h"
#include "game/cBuilding.h"
#include "game/cUnitCarrier.h"
#include "game/sCollideGroups.h"
#include "game/net/cAttackOrder.h"
#include "game/cEnumDescriptor.h"
#include "game/cFlagsDescriptor.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSInt16PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSUInt16PropertyDef.h"
#include "game/cMatrix4x4PropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cTextureResource.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroup.h"
#include "game/ReflectObject.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "game/hudUnitIcons.h"
#include "game/drawState.h"
#include "game/sSprite.h"
#include "game/cCubicCurve.h"
#include "game/fxMath.h"
#include "game/cPlayerAim.h"
#include "game/cWorldObject.h"
#include "game/cWorldQuadtree.h"
#include "game/cShoreGrids.h"
#include "game/cInteractionState.h"
#include "game/cModelInstance.h"

// Helpers as inlines of their own
static inline void scaleColour(void* rg, void* ba, f32 strength, f32 alpha) {
    psScaleColourRGB(rg, ba, strength * alpha);
}
static inline f32 dotXyz(const void* a, const void* b) {
    return psDot3(a, b);
}

f32 gUnitShadowDistance = 75.0f;                       // the unit shadow distance
f32 gHudMarkerSwingAmplitude = 0.1f;                        // the marker's swing amplitude
extern f32 kHudMarkerRotation;
extern f32 kCameraSlideThreshold;                        // the camera's mCameraSlide threshold (cCamera)
extern s8 gAlphaTestMode;                         // alpha test mode last set
extern u8 gAlphaCompareReference;                         // alpha compare function last set
extern s32 gCurrentViewIndex;                        // the view being drawn
extern const sVector3 kVec3Zero;             // a unit's starting mFlightAngles
extern cLevelSettings* gLevelSettings;            // the current level settings
extern u32 gDrawnPlayerIndex;                        // the local player being drawn
extern f32 gNoPauseTime;                        // the unpaused time
extern cMemTag gLevelTag;
extern s8 gControlTransferMessageTypeIdGuard;                         // cControlTransferMessage's type id: set
extern s32 gControlTransferMessageTypeId;
extern u8 gMaterialColour[4];                      // the colour the draw uses
extern cInstallationPoolList gInstallationPoolList;               // the installations
extern cDamageZonePoolList gDamageZonePoolList;               // the damage zones
extern u8 kColourByteGrey[4];                      // the default colour (cWorldObject::getGroundLightColour's)
extern "C" void* __ct__10cUnitBrainFP10cOrderUnit(void* object, cOrderUnit* owner);   // on raw storage

struct sMatrixXZ;

extern "C" {
// defined below
int unitIsActive(cUnit* unit);
int unitIsCommandable(cUnit* unit);
cActionStack* unitGetActions(cUnit* unit);
cWeaponTable* unitGetWeapons(cUnit* unit);
// other units
void* animatedModelConstruct(void* memory, cNodeHierarchy* resource, void* owner, int flag);
int playerGetArmy(int player);
f32 unitSignedAngleToXZ(cUnit* unit, const sVectorXZ* to);
void* unitFindCoverAgainst(cUnit* unit, const sVector4* position);
int unitIsInvulnerable(cUnit* unit);
int unitCanFireSelectedWeapon(cUnit* unit);
int unitHasLocalPlayer(cUnit* unit);                                         // cPlayerSettings: unitFindLocalPlayer(unit) != 0
int unitTransferPlayer(cUnit* unit, cUnit* other, int keepOrder, int mode, int flags);
int unitFindFirstActionAnswer(cUnit* unit, cReflect** target, s8 fromBottom);
void controllerStartTransfer(void* player, int what);
void controllerSetOwnUnit(cPlayerController* controller, cUnit* unit);
void unitBindController(cUnit* unit, cPlayerController* controller);
void unitReleaseController(cUnit* unit);
u32 unitGetArmyMask(cUnit* unit);
int unitNoticeInvisUnit(cUnit* unit, cUnit* other, f32 distanceSq);
u32 unitGetAllegianceMask(cUnit* unit);
u32 unitGetAllegianceKinds(const cUnit* unit, int withArmy);
bool weaponTurnTowardTarget(cWeapon* weapon, cReflect* target);   // cWeapon
void weaponFireFromMuzzle(cWeapon* weapon, cObjectId target, const sVector4* direction, u32 muzzle, const sVector3* scale,
                          int hasAim, sVector4 aim, f32 scatterX, f32 scatterY);   // cWeapon (the target and the aim by value: stack copies)
void cameraStartStep(cCamera* camera, f32 scale, cWorldObject* target, int restart);
int unitHasBuildingGroupType(cUnit* unit);
void controllerStartInvulnerable(void* player);                                         // the player's protection ends mTransferInvulnerableTime from now
void controllerForceLookModifier(void* player);                                         // sets the player's byte
void controllerUpdate(void* player);
int sprintf(char*, const char*, ...);
char* strcpy(char*, const char*);
int unitIsHostileTo(cUnit* unit, cUnit* other);
void weaponTableAllowAllFiring(void* weapons);                          // cWeaponTable (script_calls.h)
void weaponTableBlockAllFiring(void* weapons);
void objectSetLightColourFromColour(cWorldObject* object, f32 strength, f32 blend, const u8* colour);   // cWorldObject
f32 objectQueryGroundHeight(cWorldObject* object);
void interactionForwardToBottomActions(sInteraction* self, cOrderUnit* first, cOrderUnit* second, int flag);
int worldQueryIsClearOrTargetHit(cAimTargetSearch* query, sSegment line, cOrderUnit* object, cOrderUnit* owner, cOrderUnit* target,
                                 u32 mask);                              // (the line by value)
int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit);
f32 controllerGetInvulnerableTime(void* player);                                         // the player's protection time left
int unitQueryBottomAction(cUnit* unit);
int unitIsCommandedByLocalPlayer(cPlayerControllers* root, cNetObject* entity);
int pickupDrop(cUnit* unit, sPickupBase* pickup, const f32* position, const sVector4Copy* velocity, u16 flags);   // drops the pickup
cPlayerController* unitFindLocalPlayer(void* unit);
void playerStartRumble(void* player, u8 port, u8 amount, f32 duration);
int moveIsObjectPickable(cUnitSensor* controller);
int unitCanDetectInvisOf(cUnit* unit, cUnit* other);
void unitReleaseShadow(cUnit* unit);
void flatQuadFromPlacement(sMatrixXZ* out, f32 a, f32 b, const sMatrix* placement);
cKeptDecal* decalCreateOnPoints(void* owner, cWorld* world, u16 sprite, const sMatrix* corners, const f32* uv, int, const sVector4* normals,
                    int lifted, int flat, int, int);
}

// a quarter, read by name
extern const f32 kInvisMinAlpha[1] = {0.25f};

// ---- static data: cUnit's message handlers, the unit enums and flags, the reflection statics, the globals ----
template <class M> inline int msgTypeId() { return M::typeId(); }
template <> inline int msgTypeId<cCapturePointTakenMessage>() { return getMsgTypeId(gCapturePointTakenMessageTypeIdGuard, gCapturePointTakenMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cMsgClassId gUnitMsgClassId(&gMsgQueueMsgClassId);       // cUnit's handler list; its parent is cMsgTarget's
static cMsgNode<cUnit, cSpawnMessage> sSpawnMessageNode(gUnitMsgClassId, &cUnit::onSpawn);
static cMsgNode<cUnit, cDespawnMessage> sDespawnMessageNode(gUnitMsgClassId, &cUnit::onDespawn);
static cMsgNode<cUnit, cAIAttackStyleMessage> sAIAttackStyleMessageNode(gUnitMsgClassId, &cUnit::onAIAttackStyle);
static cMsgNode<cUnit, cAIMoveStyleMessage> sAIMoveStyleMessageNode(gUnitMsgClassId, &cUnit::onAIMoveStyle);
static cMsgNode<cUnit, cCapturePointTakenMessage> sCapturePointTakenMessageNode(gUnitMsgClassId, &cUnit::onCapturePointTaken);
static cMsgNode<cUnit, cNetDamageMessage> sNetDamageMessageNode(gUnitMsgClassId, &cUnit::onNetDamage);
static cMsgNode<cUnit, const cNetProjectileShotMessage> sNetProjectileShotMessageNode(gUnitMsgClassId, &cUnit::onNetProjectileShot);
static cMsgNode<cUnit, cNetScatterShotMessage> sNetScatterShotMessageNode(gUnitMsgClassId, &cUnit::onNetScatterShot);

#define FLAG(name, value) cFlagValue(name, value)
#define ENUM_VALUE(name, value) cEnumValue(name, value)

// The enum and flags types the unit data refer to by name.
static cEnumDescriptor sInvisType("eInvisType",
    ENUM_VALUE("INVIS_NONE", -1) | ENUM_VALUE("INVIS_SUBMERGE", 0) | ENUM_VALUE("INVIS_TYPE_1", 1)
    | ENUM_VALUE("INVIS_TYPE_2", 2) | ENUM_VALUE("INVIS_TYPE_3", 3) | ENUM_VALUE("INVIS_TYPE_4", 4)
    | ENUM_VALUE("INVIS_TYPE_5", 5) | ENUM_VALUE("INVIS_TYPE_6", 6) | ENUM_VALUE("INVIS_TYPE_7", 7));

static cFlagsDescriptor sDetectInvisType("eDetectInvisType",
    FLAG("DETECTINVIS_SUBMERGED", 1) | FLAG("DETECTINVIS_TYPE_1", 2) | FLAG("DETECTINVIS_TYPE_2", 4)
    | FLAG("DETECTINVIS_TYPE_3", 8) | FLAG("DETECTINVIS_TYPE_4", 0x10) | FLAG("DETECTINVIS_TYPE_5", 0x20)
    | FLAG("DETECTINVIS_TYPE_6", 0x40) | FLAG("DETECTINVIS_TYPE_7", 0x80));

static cFlagsDescriptor sFreeAttackType("eFreeAttackType",
    FLAG("FREEATTACK_LAND", 1) | FLAG("FREEATTACK_AIR", 2) | FLAG("FREEATTACK_SEA", 4) | FLAG("FREEATTACK_TROOP", 8));

static cEnumDescriptor sPathingGradient("ePathingGradient",
    ENUM_VALUE("ePFGradient_Flat", 0) | ENUM_VALUE("ePFGradient_Gentle", 1) | ENUM_VALUE("ePFGradient_Steep", 2)
    | ENUM_VALUE("ePFGradient_Extreme", 3) | ENUM_VALUE("ePFGradient_Infinite", 4));

static cEnumDescriptor sPathingWaterDepth("ePathingWaterDepth",
    ENUM_VALUE("ePFWater_Dry", 0) | ENUM_VALUE("ePFWater_Shallow", 1) | ENUM_VALUE("ePFWater_Deep", 2)
    | ENUM_VALUE("ePFWater_VeryDeep", 3) | ENUM_VALUE("ePFWater_Infinite", 4));

static cEnumDescriptor sUnitClass("eUnitClass",
    ENUM_VALUE("UNIT_MAN_GRUNT", 0x18) | ENUM_VALUE("UNIT_MAN_CHAINGUN", 0x17) | ENUM_VALUE("UNIT_MAN_BAZOOKA", 0x16)
    | ENUM_VALUE("UNIT_MAN_FLAMER", 0x15) | ENUM_VALUE("UNIT_MAN_MORTAR", 0x14) | ENUM_VALUE("UNIT_MAN_ANTI_AIR", 0x13)
    | ENUM_VALUE("UNIT_MAN_SHOTGUN", 0x12) | ENUM_VALUE("UNIT_VEH_RECON", 0x11)
    | ENUM_VALUE("UNIT_VEH_LIGHT_TRANSPORT", 0x10) | ENUM_VALUE("UNIT_VEH_HEAVY_TRANSPORT", 15)
    | ENUM_VALUE("UNIT_VEH_LIGHT_TANK", 14) | ENUM_VALUE("UNIT_VEH_HEAVY_TANK", 13)
    | ENUM_VALUE("UNIT_VEH_ARTILLARY", 12) | ENUM_VALUE("UNIT_VEH_ANTI_AIR", 11)
    | ENUM_VALUE("UNIT_VEH_BATTLESTATION", 10) | ENUM_VALUE("UNIT_AIR_FIGHTER", 4) | ENUM_VALUE("UNIT_AIR_GUNSHIP", 3)
    | ENUM_VALUE("UNIT_AIR_TRANSPORT", 2) | ENUM_VALUE("UNIT_AIR_BOMBER", 1) | ENUM_VALUE("UNIT_AIR_STRATOFORTRESS", 0)
    | ENUM_VALUE("UNIT_BUILDING", 0x19) | ENUM_VALUE("UNIT_SEA_BATTLESHIP", 6) | ENUM_VALUE("UNIT_SEA_FRIGATE", 7)
    | ENUM_VALUE("UNIT_SEA_SUBMARINE", 8) | ENUM_VALUE("UNIT_SEA_GUNBOAT", 9) | ENUM_VALUE("UNIT_SEA_DREADNAUGHT", 5)
    | ENUM_VALUE("UNIT_INVALID", -1));

static cEnumDescriptor sKWUnitClass("eKWUnitClass",
    ENUM_VALUE("KW_UNIT_UNDEFINED", 0) | ENUM_VALUE("KW_UNIT_PEASANT", 1) | ENUM_VALUE("KW_UNIT_CAVALRY", 2)
    | ENUM_VALUE("KW_UNIT_KNIGHT", 3) | ENUM_VALUE("KW_UNIT_ARCHER", 4) | ENUM_VALUE("KW_UNIT_SPEARMAN", 5)
    | ENUM_VALUE("KW_UNIT_HERO", 6) | ENUM_VALUE("KW_UNIT_OGRE", 7) | ENUM_VALUE("KW_UNIT_GIANT", 8)
    | ENUM_VALUE("KW_UNIT_DRAGON", 9) | ENUM_VALUE("KW_UNIT_TREBUCHET", 10) | ENUM_VALUE("KW_UNIT_BALLISTA", 11)
    | ENUM_VALUE("KW_UNIT_SIEGE_TOWER", 12) | ENUM_VALUE("KW_UNIT_BATTERING_RAM", 13)
    | ENUM_VALUE("KW_UNIT_OILER_STATION", 14) | ENUM_VALUE("KW_UNIT_MOUNTED_TREBUCHET", 15));

REFLECT_STATICS(cUnitBase, cDamageableBase, 0, cTypeLink(0))

// The resource members' definitions.
inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

REFLECT_REGISTRAR(cUnitBaseRegistrar, sUnitBaseRegistrar)

inline cUnitBaseRegistrar::cUnitBaseRegistrar() {
    REFLECT_PROPERTY(cSInt32PropertyDef, cUnitBase, "sInt32", mDisplayNameStringID, 1, 4);
    REFLECT_PROPERTY(cSInt32PropertyDef, cUnitBase, "sInt32", mDisplayFullNameStringID, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mNoMap, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mNoRadar, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mAppearNeutral, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mDontUseNeutralColour, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mNonTargetable, 1, 4);
    static cPropertyGroup sSpawnEffect(cFxString("SpawnEffect"), DESCRIPTION("Spawn Effects"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cUnitBase, "cSoundBase", mSpawningSound, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cUnitBase, "cTequilaEffect", mSpawningEffect, 1, 4);
    static cPropertyGroupEnd sSpawnEffectEnd;
    static cPropertyGroup sReviveData(cFxString("ReviveData"), DESCRIPTION("Revive Data"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mReviveTime, 1, 4);
    REFLECT_PROPERTY(cSInt32PropertyDef, cUnitBase, "sInt32", mReviveCost, 1, 4);
    static cPropertyGroupEnd sReviveDataEnd;
    static cPropertyGroup sUnitCombatData(cFxString("UnitCombatData"), DESCRIPTION("Unit Combat Data"),
                                          &cUnitBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mDefensiveRadius, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mRetargetRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mPersonalSpaceRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mAllyRegroupRadius, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mAllySupportRadius, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mHearingRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mEnemyNotificationRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mIgnoreNotificationRange, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cUnitBase, "sUInt32", mMaxAttackers, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mTargetingDistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mRadarRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mAlternateTargetRange, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mCanDoPassingAttacks, 1, 4);
    static cPropertyGroupEnd sUnitCombatDataEnd;
    static cPropertyGroup slag(cFxString("lag"), DESCRIPTION("Lag data"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cSVector4PropertyDef, cUnitBase, "sVector4", lagFactor, 1, 16);
    REFLECT_PROPERTY(cSVector4PropertyDef, cUnitBase, "sVector4", initialLagFactor, 1, 16);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", lagInterpolationTime, 1, 4);
    static cPropertyGroupEnd slagEnd;
    static cPropertyGroup sPickupSpawnData(cFxString("PickupSpawnData"),
                                           DESCRIPTION("Pickup information associated with the unit"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cUnitBase, "sPickupBase", mPickupDropped, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mDefaultPickupLaunchVelocity, 1, 4);
    REFLECT_PROPERTY(cSVector4PropertyDef, cUnitBase, "sVector4", mPickupLaunchVelocity, 1, 16);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mConsiderPickupRange, 1, 4);
    static cPropertyGroupEnd sPickupSpawnDataEnd;
    static cPropertyGroup sHealthAndDamage(cFxString("Health_And_Damage"), DESCRIPTION("Collision and Health"),
                                           &cUnitBase::sClass);
    REFLECT_PROPERTY(cSInt16PropertyDef, cUnitBase, "sInt16", mMaxHealth, 1, 2);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eDamageType", mDamageType, 10, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mDamageFactor, 10, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eBoolean", mPlayerDamageOnly, 1, 4);
    static cPropertyGroupEnd sHealthAndDamageEnd;
    static cPropertyGroup sINVIS(cFxString("INVIS"), DESCRIPTION("Special Detection Modes"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eInvisType", mInvisType, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cUnitBase, "sUInt8", mDetectInvisType, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mInvisDetectedTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mAttackInvisDistance, 1, 4);
    static cPropertyGroupEnd sINVISEnd;
    static cPropertyGroup sAI(cFxString("AI"), DESCRIPTION("Ai related states and timers"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mRetargetTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mSightRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mMovementSightRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mSightCone, 1, 4);
    static cPropertyGroupEnd sAIEnd;
    static cPropertyGroup sShadow(cFxString("Shadow"), DESCRIPTION("Shadow Information"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cTextureResource, cUnitBase, "cTexture", mShadowTexture, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mShadowScaleFactor, 1, 4);
    static cPropertyGroupEnd sShadowEnd;
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eArmy", mArmy, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eArmy", mGhostArmy, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cUnitBase, "sUInt8", mIdleTurnProbabilityPcent, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cUnitBase, "sUInt8", mBanterChance, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mBanterFrequency, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mBlurSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mBlurAmount, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eSpriteIndex", unitIcon, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eUnitClass", mUnitSubType, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnitBase, "eKWUnitClass", mKWUnitClass, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mSteeringClampAngle, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mSteeringClampAngleLocked, 1, 4);
    static cPropertyGroup sScore(cFxString("Score"), DESCRIPTION("Scoring Information"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cSUInt16PropertyDef, cUnitBase, "sUInt16", mScore, 1, 2);
    REFLECT_PROPERTY(cTequilaEffectResource, cUnitBase, "cTequilaEffect", mDeathScoreEffect, 1, 4);
    static cPropertyGroupEnd sScoreEnd;
    static cPropertyGroup sDamageRumble(cFxString("DamageRumble"), DESCRIPTION("Damage Rumble"), &cUnitBase::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cUnitBase, "sUInt8", mMaxDamageRumble, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mMaxDamageRumbleTime, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cUnitBase, "sUInt8", mMinDamageRumble, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitBase, "sFloat", mMinDamageRumbleTime, 1, 4);
    static cPropertyGroupEnd sDamageRumbleEnd;
}

static cFlagsDescriptor sInitiallyDontIdleTurn("eInitiallyDontIdleTurn",
    FLAG("INITIALLY_DONT_IDLE_TURN", 1));

static cFlagsDescriptor sNeverIdleTurn("eNeverIdleTurn",
    FLAG("NEVER_IDLE_TURN", 1));

REFLECT_STATICS(cUnit, cScriptable, 0, cTypeLink(0))

REFLECT_REGISTRAR(cUnitRegistrar, sUnitRegistrar)

inline cUnitRegistrar::cUnitRegistrar() {
    REFLECT_PROPERTY(cMatrix4x4PropertyDef, cUnit, "cMatrix4x4", spawnMatrix, 1, 64);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eAiUnitState", State, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eAttackStyle", mAttackStyle, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eMoveStyle", mMoveStyle, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cUnit, "cWaypoint", mStartWaypoint, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eBoolean", mPlaceOnPlatform, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cUnit, "sUInt32", mUnitInstanceFlags, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eBoolean", mVehicleOccupant, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eBoolean", mRevivable, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eBoolean", mDontRegisterBirth, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cUnit, "eBoolean", mEnemyTargetableOnly, 1, 4);
}

static cFlagsDescriptor sAiUnitFlags("eAiUnitFlags",
    FLAG("AIUNIT_ORGANIC", 1) | FLAG("AIUNIT_MELEE_INVINCIBLE", 4) | FLAG("AIUNIT_UPRIGHT", 8)
    | FLAG("AIUNIT_UPRIGHT_Z", 0x10) | FLAG("AIUNIT_CANNOT_BE_SHOT_LED", 0x20) | FLAG("AIUNIT_ALWAYS_STATIC", 0x80)
    | FLAG("AIUNIT_NO_COL_REACTION", 0x100) | FLAG("AIUNIT_DETAILED_BULLET_COL", 0x1000)
    | FLAG("AIUNIT_EXPLODE_LAUNCH", 0x2000) | FLAG("AIUNIT_REACT_TO_BULLET_HIT", 0x8000)
    | FLAG("AIUNIT_NO_TARGET_AIM_ROTX", 0x80000) | FLAG("AIUNIT_ENEMIES_CAN_GET_IN", 0x100000)
    | FLAG("AIUNIT_PLAYER_CRUSH_ONLY", 0x400000));

static cFlagsDescriptor sAiUnitInstanceFlags("eAiUnitInstanceFlags",
    FLAG("AIUNIT_INITIALLY_DONT_IDLE_TURN", 1) | FLAG("AIUNIT_NEVER_IDLE_TURN", 2) | FLAG("AIUNIT_INACTIVE", 4)
    | FLAG("AIUNIT_NOT_SCORED", 8) | FLAG("AIUNIT_NOT_COMMANDABLE", 0x10) | FLAG("AIUNIT_CAN_IGNORE_BOUNDARY", 0x20)
    | FLAG("AIUNIT_STARTS_AS_POW", 0x40));

static cEnumDescriptor sAiUnitState("eAiUnitState",
    ENUM_VALUE("AI_STATE_NONE", -1) | ENUM_VALUE("AI_STATE_UNSPAWNED", 0) | ENUM_VALUE("AI_STATE_NORMAL", 1)
    | ENUM_VALUE("AI_STATE_DYING", 2) | ENUM_VALUE("AI_STATE_DEAD", 3) | ENUM_VALUE("AI_STATE_PERMANENTLY_DEAD", 4)
    | ENUM_VALUE("AI_STATE_IN_LIMBO", 5));

static cEnumDescriptor sArmy("eArmy",
    ENUM_VALUE("eNoArmy", -1) | ENUM_VALUE("eWesternFrontier", 0) | ENUM_VALUE("eXylvanian", 1)
    | ENUM_VALUE("eTundranTerritories", 2) | ENUM_VALUE("eSolarEmpire", 3) | ENUM_VALUE("eUnderWorld", 4)
    | ENUM_VALUE("eNeutral", 5) | ENUM_VALUE("eAngloIsles", 6));

static cEnumDescriptor sAttackStyle("eAttackStyle",
    ENUM_VALUE("ATTACKSTYLE_FROM_DEFENSIVE_AREA", 0) | ENUM_VALUE("ATTACKSTYLE_HUNT_AND_DESTROY", 1));

static cEnumDescriptor sMoveStyle("eMoveStyle",
    ENUM_VALUE("MOVESTYLE_RESPOND_TO_ATTACKS", 0) | ENUM_VALUE("MOVESTYLE_ATTACK_ON_SIGHT", 1));

s32 gArmyPlayer[7];                              // the player id of each army, -1 none
s32 gPlayerArmies[4];                            // the army of each player, -1 none
f32 gLastBanterTime;
u8 gArmyInvulnerable[7];
s32 gLoadedUnitCount;                            // units started (cUnit::onLevelLoaded)
s32 gStartedMapUnitCount;                        // units started that are not hidden from the map (onLevelStart)
u8 gSkipDamageRules;                             // damage rules off (the unit takes damage like any object; cAirVehicleController sets it)

REFLECT_SUPER_RESOLVE(cUnitBase)
REFLECT_REGISTER_PROPERTY(cUnitBase)
REFLECT_SUPER_PROPERTIES(cUnitBase)

REFLECT_SAVE(cUnitBase)

REFLECT_ISKINDOF(cUnitBase, cDamageableBase)

REFLECT_RESOLVE(cUnitBase, cDamageableBase)

REFLECT_GET_CLASS(cUnitBase)

REFLECT_PROPERTIES(cUnitBase, cDamageableBase)

REFLECT_SUPER_RESOLVE(cUnit)
REFLECT_REGISTER_PROPERTY(cUnit)
REFLECT_SUPER_PROPERTIES(cUnit)

REFLECT_SAVE(cUnit)

REFLECT_ISKINDOF(cUnit, cScriptable)

REFLECT_RESOLVE(cUnit, cScriptable)

REFLECT_GET_CLASS(cUnit)

REFLECT_PROPERTIES(cUnit, cScriptable)

// The visitor of unitFindNearestTransferable: the nearest unit the army may take over.
class cNearestTransferableVisitor : public cPoolVisitor {
public:
    cNearestTransferableVisitor(const sVector4* position, int army)
        : mPosition(*position), mpNearest(0), mNearestDistSq(3.402823466e+38f), mArmy(army) {}
    virtual void visit(void* unit);

  u8 pad_04[4];
  sVector4 mPosition;
  cUnit* mpNearest;
  f32 mDistSq;
  f32 mNearestDistSq;
  u8 pad_24[4];
  sVector4 mOffset;                        // the last unit's offset from the position
  int mArmy;
};

void cNearestTransferableVisitor::visit(void* object) {
    cUnit* unit = static_cast<cUnit*>(object);
    if (unitCanTransferToArmy(unit, mArmy, 0)) {
        assignVec4(&mOffset, psSub3(mPosition, unit->mPosition));
        mDistSq = vecLengthSq(&mOffset);
        if (mDistSq < mNearestDistSq) {
            mNearestDistSq = mDistSq;
            mpNearest = unit;
        }
    }
}

extern "C" void unitSetShadowDistance(f32 distance) {
    gUnitShadowDistance = distance;
}

// whether the army's player may take the unit over (ForceUnitTransfer); the reason is not filled in this build
extern "C" int unitCanTransferToArmy(cUnit* unit, int army, const char** reason) {
    bool busy = false;
    if (unitGetActions(unit)->mpCurrent->getOrderType() == 0x13 && unitGetActions(unit)->mpCurrent->mTarget.mpObject) {
        busy = true;
    }
    if (objectIsLive(unit) && unit->State && unitIsCommandable(unit) && army == unit->mOwnerArmy &&
        (unit->getHealth() > 0.0f || unit->isKindOf(&cCapturePoint::sClass)) && !(unit->mFlags2E8 & 1) &&
        (unitIsActive(unit) || unit->mbOutOfBoundsReturning) && unitGetActions(unit)->mpCurrent && unit->isTransferable() &&
        (!unit->isKindOf(&cCapturePoint::sClass) || capturePointHasActiveEnemyOccupant(static_cast<cCapturePoint*>(unit))) && !busy) {
        return 1;
    }
    return 0;
}

extern "C" sUnitScanQuery* nearbyUnitQueryInit(sUnitScanQuery* query, cUnit* unit, const sVector4* position, cUnit** listA, u32 capacityA,
                                     cUnit** listB, u32 capacityB, cUnit** listC, u32 capacityC, cUnit** listD, u32 capacityD,
                                     u32 flags) {
    query->mpUnit = unit;
    query->mFacing = gOrigin;
    query->mSightRange = 0.0f;
    query->mSightCone = 0.0f;
    query->mHearingRange = 0.0f;
    query->mpListA = listA;
    query->mpListB = listB;
    query->mpListC = listC;
    query->mpListD = listD;
    query->mCountA = 0;
    query->mCountB = 0;
    query->mCountC = 0;
    query->mCountD = 0;
    query->mCapacityA = capacityA;
    query->mCapacityB = capacityB;
    query->mCapacityC = capacityC;
    query->mCapacityD = capacityD;
    query->mFlags = flags;
    query->mbIgnoreCone = 0;
    query->mSightRange = weaponTableGetLongestRange(unitGetWeapons(unit));
    if (query->mpUnit->getSightRange() > query->mSightRange) {
        query->mSightRange = query->mpUnit->getSightRange();
    }
    query->mSightCone = query->mpUnit->getSightCone();
    query->mHearingRange = query->mpUnit->getHearingRange();
    if (position) {
        psCopyVec4(&query->mPosition, position);
    } else {
        psCopyVec4(&query->mPosition, &unit->mPosition);
    }
    return query;
}

f32 unitDefaultSightCone() {
    return 0.707f;
}

cUnitBase::cUnitBase() {
    lagInterpolationTime = 3.0f;
    mIdleTurnProbabilityPcent = 10;
    mBanterChance = 10;
    mBanterFrequency = 10.0f;
    mDefensiveRadius = 20.0f;
    mRetargetRange = 30.0f;
    mPersonalSpaceRange = 5.0f;
    mAllyRegroupRadius = 64.0f;
    mAllySupportRadius = 10.0f;
    mHearingRange = 10.0f;
    mEnemyNotificationRange = 50.0f;
    mIgnoreNotificationRange = 50.0f;
    mPickupDropped = 0;
    mPickupLaunchVelocity = gOrigin;
    mDefaultPickupLaunchVelocity = 1;
    mConsiderPickupRange = 30.0f;
    mArmy = -1;
    mGhostArmy = -1;
    mMaxAttackers = 3;
    unitIcon = 0x7A;
    mUnitSubType = -1;
    mKWUnitClass = 0;
    mMaxHealth = 0;
    mShadowTexture = 0;
    mpShadowSprite = 0;
    mShadowScaleFactor = 1.0f;
    mShadowFlags = 0;
    mUnitFlags = 0;
    mFreeAttackFlags = 0xFF;
    mRetargetTime = 0.0f;
    mSightRange = 0.0f;
    mSightCone = 0.0f;
    mInvisType = -1;
    mDetectInvisType = 0;
    mInvisDetectedTime = 1.0f;
    mAttackInvisDistance = 100.0f;
    mMovementSightRange = 20.0f;
    mUnitSprite = 0;
    mBlurSpeed = 1.0f;
    mBlurAmount = 1.0f;
    mTargetingDistance = 350.0f;
    mRadarRange = 85.0f;
    mReviveTime = 0.0f;
    mReviveCost = 0;
    mNonTargetable = 0;
    mAlternateTargetRange = 0.0f;
    mCanDoPassingAttacks = 1;
    mPathFindingMaxGradient = 3;
    mPathFindingMinWaterDepth = 0;
    mPathFindingMaxWaterDepth = 0;
    mIgnoreNogo = 0;
    mSpawningEffect = 0;
    mSpawningSound = 0;
    mDeathScoreEffect = 0;
    mRevConScrollRegion = 0;
    mRevConScrollRegionUp = 0;
    mRevConScrollRegionDown = 0;
    mRevConCameraAngleUp = 45.0f;
    mRevConCameraAngleDown = -45.0f;
    mRevConScrollRegionAdvanced = 0;
    mRevConScrollRegionUpAdvanced = 0;
    mRevConScrollRegionDownAdvanced = 0;
    mRevConCameraAngleUpAdvanced = 45.0f;
    mRevConCameraAngleDownAdvanced = -45.0f;
    mSteeringClampAngle = 90.0f;
    mSteeringClampAngleLocked = 90.0f;
    mDisableStrafeWhenNotLocked = 0;
    mScore = 0;
    mPlayerDamageOnly = 0;
    mMaxDamageRumble = 0xFF;
    mMinDamageRumble = 0x7D;
    mMaxDamageRumbleTime = 0.5f;
    mMinDamageRumbleTime = 0.125f;
    lagFactor.x = 1.0f;
    lagFactor.y = 1.0f;
    lagFactor.z = 1.0f;
    lagFactor.w = 1.0f;
    initialLagFactor.x = 0.01f;
    initialLagFactor.y = 0.01f;
    initialLagFactor.z = 0.01f;
    initialLagFactor.w = 0.01f;
    mDisplayNameStringID = -1;
    mDisplayFullNameStringID = -1;
    mNoRadar = 0;
    mNoMap = 0;
    mAppearNeutral = 0;
    for (int i = 0; i < 10; i++) {
        mDamageType[i] = 0;
        mDamageFactor[i] = 1.0f;
    }
}

extern "C" u32 unitGetKindMask(cUnit* unit) {
    if (unit->mpModel) {
        return unit->mpModel->mShapeFlags;
    }
    return 0;
}

extern "C" void unitSetShapeFlags(cUnit* unit, u32 flags) {
    if (unit->mpModel) {
        modelSetShapeFlags(unit->mpModel, flags);
    }
}

// max as one difference with the bound an argument
static inline f32 atLeastT(f32 x, f32 lo) {
    f32 d = x - lo;
    return d >= 0.0f ? x : lo;
}

// the camera's mCameraSlide, the player's transfer time and the game time, read through inlines
static inline f32 cameraSlideOf(const cCamera* camera) {
    return camera->mCameraSlide;
}
static inline f32 currentTime() {
    return gGameTime;
}
static inline f32 playerTransferTime(const cPlayerController* player) {
    return player->mLastTransferTime;
}

// the unit's HUD marker for the player viewing it: shown while a camera is ready, the unit lives, is active
// and of the player's army (or another player's unit in a network game); a unit a player commands fades its marker
// while the camera's mCameraSlide is up or for 2.5 s after a transfer, and out after; the alpha falls off with the squared
// distance from the camera, the sprite is drawn grey at the projected scale and its colour put back
extern "C" void unitDrawHudMarker(cUnit* unit) {
    static f32 sMarkerSize = 11.0f;   // the marker's size at the projected scale
    f32 scale = 1.0f;
    int fadingIn = 0;
    int hidden = 1;
    cCamera* camera;
    if ((camera = gLocalCameras[0]) && !(camera->mFlags & 4)) {
        hidden = 0;
    }
    if ((camera = gLocalCameras[1]) && !(camera->mFlags & 4)) {
        hidden = 0;
    }
    if (hidden) {
        return;
    }
    cPlayerController* player = unitFindLocalPlayer(unit);
    if (!unit->State) {
        return;
    }
    if (!objectIsLive(unit)) {
        return;
    }
    if (unitDrawFlaggedMarker(unit)) {
        return;
    }
    if (unitDrawRemotePlayerMarker(unit)) {
        return;
    }
    if (!unitIsCommandable(unit)) {
        return;
    }
    if (!unitIsActive(unit)) {
        return;
    }
    if (player) {
        if (player && player->mArmy != unit->mOwnerArmy) {
            return;
        }
        if (unit->mContainerId != gNoObject[0]) {
            return;
        }
        if (!actionStackFindBottomAction(unitGetActions(unit))) {
            return;
        }
        if (unit->getPrimaryActionState() != 0xF && unitIsActive(unit) &&
            unit != reinterpret_cast<cUnit*>(player->mpOwnUnit)) {
            if (!(s8)reinterpret_cast<cUnitGroupSelector*>(player->mpCursorState)->mCount) {
                return;
            }
            if (reinterpret_cast<cUnitGroupSelector*>(player->mpCursorState)->getMode() != 2 &&
                unit->getGroupType() != reinterpret_cast<cUnitGroupSelector*>(player->mpCursorState)->getKind()) {
                return;
            }
        }
        if ((u32)player->mPlayerIndex != (u32)gCurrentViewIndex) {
            return;
        }
    } else if (gGame.mIsNetworkGame && gGame.mpSession->mpPlayerUnits->isPlayerObject(reinterpret_cast<cNetObject*>(unit))) {
        player = reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayer[0]);
    } else {
        return;
    }
    cSprite* sprite = hudGetUnitElement(unit, hudGetByPlayerIndex(player->mPlayerIndex));
    if (unit->mpPlayer) {
        if (cameraSlideOf(reinterpret_cast<cCamera*>(player->mpCamera)) > kCameraSlideThreshold ||
            currentTime() < 2.5f + playerTransferTime(player)) {
            f32 frame = gFrameTime;
            fadingIn = 1;
            f32 fade = unit->mMarkerFadeTimer + frame;
            f32 headroom = 0.3f - fade;
            unit->mMarkerFadeTimer = headroom >= 0.0f ? fade : 0.3f;
        } else {
            f32 frame = gFrameTime;
            unit->mMarkerFadeTimer = atLeastT(unit->mMarkerFadeTimer - frame, 0.0f);
        }
    } else {
        unit->mMarkerFadeTimer = 0.3f;
        if (sprite) {
            if (unitIsSelectedByLocalPlayer(unit)) {
                scale = 1.0f;
                sprite->mFlags |= 0x40;
            } else {
                sprite->mFlags &= ~0x40;
            }
        }
    }
    if (!sprite) {
        return;
    }
    sVector4 position;
    unitComputeMarkerPosition(unit, &position);
    f32 swing = hudCalcUnitSwing(unit, gHudMarkerSwingAmplitude);
    position.y = 2.0f * gHudMarkerSwingAmplitude + position.y - swing;
    sU8Color saved;
    sU8Color colour;
    sU8Color original;
    *reinterpret_cast<u32*>(&original) = *reinterpret_cast<const u32*>(&sprite->mColour);   // one word
    colour = original;
    saved = colour;
    colour.a = (u8)(180.0f * (unit->mMarkerFadeTimer / 0.3f));
    if (gAlphaTestMode != 1 || gAlphaCompareReference != 1) {
        gxSetAlphaCompareMode(1, 1);
    }
    f32 perspective = sprite->setPosition(position, gCurrentViewIndex);
    if (!fadingIn && player) {
        cCamera* camera = reinterpret_cast<cCamera*>(player->mpCamera);
        if (camera) {
            sVector4 offset = psSub3(unit->mPosition, camera->mPosition);
            f32 t = (psLengthSq3(&offset) - 20.0f) / 100.0f;
            t = clampByOd(t, 0.0f, 1.0f);
            colour.a = (u8)((f32)colour.a * t);
        }
    }
    colour.a = (u8)((f32)colour.a * scale);
    f32 size = sMarkerSize * perspective;
    colour.r = 0x80;
    colour.g = 0x80;
    colour.b = 0x80;
    sprite->setColour(colour);
    sVec2 spriteScale;
    spriteScale.x = size;
    spriteScale.y = size;
    if (unit->mpPlayer && reinterpret_cast<cCamera*>(player->mpCamera)->mCameraSlide > kCameraSlideThreshold) {
        f32 grown = size * (3.0f * cameraSlideOf(reinterpret_cast<cCamera*>(player->mpCamera)));
        spriteScale.x = grown;
        spriteScale.y = grown;
    }
    sprite->setScale(spriteScale);
    drawStateSetDepthTest(1);
    sprite->draw(0, 1, 0);
    sprite->setColour(saved);
    sVec2 rotation;
    rotation.x = (f32)sin(kHudMarkerRotation);
    rotation.y = (f32)cos(kHudMarkerRotation);
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~1;
    } else {
        sprite->mFlags |= 1;
    }
    sprite->mFlags &= ~0x40;
}

#pragma explicit_zero_data on
f32 kHudMarkerRotation = 0.0f;                  // the HUD marker's rotation angle (never set)
#pragma explicit_zero_data reset
f32 gMarkerSpriteScale = 11.0f;                 // the marker sprites' scale

// the point above the unit where its HUD marker goes
extern "C" void unitComputeMarkerPosition(cUnit* unit, sVector4* position) {
    psCopyVec4(position, &unit->mPosition);
    cNodeHierarchy* resource = unit->getModel()->mpResource;
    position->y += 0.25f + resource->mMax.y;
    if (unit->isKindOf(&cCharacter::sClass)) {
        position->y += 0.375f;
    }
}

// the marker of a unit another player of the network game commands
extern "C" int unitDrawRemotePlayerMarker(cUnit* unit) {
    if (reinterpret_cast<cUnit*>(gPlayerControllers->mpPlayer[0]->mpLocalUnit) != unit &&
        gGame.mpSession->mpPlayerUnits->isPlayerObject(reinterpret_cast<cNetObject*>(unit))) {
        unitDrawMarkerSprite(unit, hudGetUnitElement(unit, hudGetByPlayerIndex(0)));
        return 1;
    }
    return 0;
}

extern "C" int unitDrawFlaggedMarker(cUnit* unit) {
    if (unit->mDrawFlags & 0x1000) {
        cSprite* sprite = hudGetByPlayerIndex(0)->getWidget(0x13);
        sU8Color colour;
        *reinterpret_cast<u32*>(&colour) = *reinterpret_cast<const u32*>(&unit->mMarkerColour);   // one word
        unitDrawMarkerSpriteColoured(unit, sprite, colour);
        return 1;
    }
    return 0;
}

extern "C" void unitDrawMarkerSprite(cUnit* unit, cSprite* sprite) {
    sU8Color colour;
    *reinterpret_cast<u32*>(&colour) = *reinterpret_cast<const u32*>(gProbeColour);   // one word
    unitDrawMarkerSpriteColoured(unit, sprite, colour);
}

// the larger of a value and a bound, as a double
static inline double atLeast(f32 x, f32 low) {
    return x - low >= 0.0f ? x : low;
}

// the sprite at the unit's marker point, lifted with the squared distance from the first camera and scaled by
// the projection
extern "C" void unitDrawMarkerSpriteColoured(cUnit* unit, cSprite* sprite, sU8Color colour) {
    if (sprite) {
        sVec2 scale;
        scale.x = gMarkerSpriteScale;
        scale.y = gMarkerSpriteScale;
        sVector4 position;
        unitComputeMarkerPosition(unit, &position);
        sVector4 offset = psSub3Pairs(position, gLocalCameras[0]->mPosition);
        position.y = 2.5f * (psLengthSq3(&offset) / 22500.0f) + position.y;
        f32 perspective = sprite->setPosition(position, gCurrentViewIndex);
        scale.x *= perspective;
        scale.y *= perspective;
        scale.x = maxByDifference(scale.x, 0.7f);
        scale.y = maxByDifference(scale.y, 0.7f);
        sprite->setScale(scale);
        drawStateSetDepthTest(1);
        sU8Color copy;
        *reinterpret_cast<u32*>(&copy) = *reinterpret_cast<const u32*>(&colour);   // one word
        sprite->setColour(copy);
        sprite->draw(0, 1, 0);
    }
}

// worldQuerySphere's callback of unitTouchUnitsInRadius: every other shape is touched (slot 287), a unit the
// controller does not push against is marked instead
extern "C" bool unitTouchQueryCallback(sRadarShapeHit* hit, cUnit* unit) {
    cUnit* other = hit->mpUnit;
    if (unit == other) {
        return true;
    }
    if (unit->mpExitedCarrier == other) {
        unit->mbExitedCarrierTouched = 1;
        return true;
    }
    unit->onTouchObject(other, reinterpret_cast<sVector4*>(hit));   // the hit record starts with the shape's sphere
    return true;
}

// the shadow sprite of the unit's type and its scale
extern "C" sSprite* unitGetShadowSprite(cUnit* unit, f32* scale) {
    cUnitBase* info = unit->getInfo();
    *scale = info->mShadowScaleFactor;
    return info->mpShadowSprite;
}

// the unit's model from slot 200's resource (kind 3: the dead model); 2 when the model is already that one
extern "C" int unitSetModel(cUnit* unit, int kind, u32 shapeFlags, int animated) {
    cNodeHierarchy* resource;
    if (kind == 3) {
        resource = unit->getDeadModel();
    } else {
        resource = unit->getModelResource();
    }
    if (!resource) {
        return 0;
    }
    if (!unit->mpModel || unit->mpModel->mpResource != resource) {
        cAnimatedModel* model;
        if (animated || resource->mAnimationCount) {
            void* memory = animatedModelAllocate(0xE0);
            if (memory) {
                memory = animatedModelConstruct(memory, resource, unit, animated);
            }
            model = static_cast<cAnimatedModel*>(memory);
        } else {
            model = static_cast<cAnimatedModel*>(new cModelInstance(resource, unit, animated));
        }
        if (unit->mpModel) {
            delete unit->mpModel;
        }
        unit->mpModel = model;
        modelSetShapeFlags(model, shapeFlags);
        unit->onModelSet();
        if (kind == 3) {
            for (u32 i = 0; i < 10; i++) {
                sSeat* seat = unit->getSeats()->getSeat(i);
                seat->mpView = 0;
                seat->mpViewParent = 0;
            }
        }
        return 1;
    }
    modelSetShapeFlags(unit->mpModel, shapeFlags);
    return 2;
}

// touches the units in the sphere of the model grown by the distance
extern "C" void unitTouchUnitsInRadius(cUnit* unit, f32 distance) {
    if (!(unit->mUnitFlags & 0x80)) {
        unit->mContactCount = 0;
        unit->mbExitedCarrierTouched = 0;
        if (unit->getTouchShapeMask()) {
            cAnimatedModel* model = unit->mpModel;
            cWorld* world = gWorld;
            sVector4 sphere;
            sphere.x = model->mWorldEntry[0];
            sphere.y = model->mWorldEntry[1];
            sphere.z = model->mWorldEntry[2];
            sphere.w = model->mBoundingRadius + distance;
            worldQuerySphere(world, &sphere, unit->getTouchShapeMask(), (bool (*)(sVector4*, void*))unitTouchQueryCallback, unit, 3);
        }
    }
}

// (inlined): the probe-material base's data
inline sProbeMaterial::sProbeMaterial()
    : mAlpha(255.0f), mFadeTimer(0.0f), mHeat(0.0f), mFireLevel(0.0f), mCurrentHealth(0.0f), mMaterialFlags(0), mbOnFire(0) {
}

// (inlined): the vptr, then the radius and the list head
inline cTaggedEffectList::cTaggedEffectList() : mRadius(0.0f), mpHead(0) {
}

// (inlined)
inline cDestroyableMaterial::cDestroyableMaterial() {
}

// (inlined)
inline sPageEntry::sPageEntry(cPageItem* item) : mpItem(item), mSortKey(0) {
}

cUnit::cUnit()
    : mRemote(false), spawnMatrix(gIdentityMatrix), mLockY(0.0f), mpShadowDecal(0), mDrawAlpha(0xFF), mRadioVoiceDelay(0), mRadioVoice(-1),
      mStartWaypoint(0), mUpdateLod(0), mLifePhase(-1), mpExitedCarrier(0), mPromptSelected(0), mBottomActionTime(0.0f), mOrderLink(this), mCameraDistance(0.0f),
      mpBrain(0), mAttackStyle(0), mMoveStyle(0), mLastAttackTime(0.0f), mSpawnCounter(0), mpLastAttacker(0), mLocalVelocity(gOrigin),
      mVelocity(gOrigin), mAngularVelocity(gOrigin), mAcceleration(gOrigin), mFlightAngles(kVec3Zero), mGroundHeight(0.0f), mSpeed(0.0f),
      mContactCount(0), mContactRadius(2.0f), mBlockedPoint(gOrigin), mLastContactNormal(gOrigin), mPlaceOnPlatform(0), mDamageFlashStart(-10.0f),
      mDamageFlashLength(0.0f), mRecentHitTimer(0.0f), mInvulnerable(false), mKillerId(gNoObject[0]), mCaptorId(gNoObject[0]),
      mContainerId(gNoObject[0]), mFlags2E8(0), mUnitFlags(0), mStateFlags(0), mDrawFlags(0), State(0),
      mUnitInstanceFlags(0), mpPlayer(0), mDeathScore(0), mbDeathScoreShown(0), mDeathScoreFlags(0), mOwnerArmy(-1), mpPlayerWeapon(0),
      mPlayerDistanceSq(3.402823466e+38f), mMarkerFadeTimer(0.0f), mpZone(0), mOutOfBoundsTimer(0.0f), mbOutOfBoundsReturning(0), mOutOfBoundsWarnTime(0.0f), mbRemovedFromPage(0),
      mVehicleOccupant(0), mEnemyTargetableOnly(0), mTickScriptWhenDead(false), mTickScriptWhenDespawned(false),
      mArmy(1), mCheckpointPosition(gOrigin), mpNetSender(0), mpDamageSender(0), mNextReviveTime(0.0f), mRevivable(0), mDontRegisterBirth(0),
      mOrderPointKind(0), mpOrderPointObject(0), mOrderPointPosition(gOrigin), mbPOW(0), mbKeepOnMap(0), mCollidable(1), mKeptLightScale(-1.0f),
      mNextDespawnResendTime(0.0f), mDespawnResendCount(0)
#if BUILD_VERSION >= BW2_EU
      , mbRevivePending(false), mReviveRetryTime(0.0f), mpReviveSpot(0), mReviveCount(0)
#endif
{
    void* brain = operator new(sizeof(cUnitBrain), gLevelTag, 0);   // cUnitBrain is abstract here: its constructor by name
    if (brain) {
        brain = __ct__10cUnitBrainFP10cOrderUnit(brain, reinterpret_cast<cOrderUnit*>(this));
    }
    mpBrain = static_cast<sUnitBrainData*>(brain);
    worldObjectSetPoolItem(this, 1);
    static_cast<cHandleOwner&>(*this).setHandle(1);    // no null test
    mSeatIndex = -1;
    cObjectPoolList& list = gUnitPoolList;   // through a reference: the alloc stays a virtual call
    mpPageEntry = new (list.alloc(sizeof(sPageEntry))) sPageEntry(reinterpret_cast<cPageItem*>(this));
}

// no army has a player yet (loadMission)
extern "C" void unitResetArmyTables() {
    for (int i = 0; i < 7; i++) {
        gArmyInvulnerable[i] = 0;
        gArmyPlayer[i] = -1;
    }
    for (int i = 0; i < 4; i++) {
        gPlayerArmies[i] = -1;
    }
    gLastBanterTime = 0.0f;
    gLoadedUnitCount = 0;
    gStartedMapUnitCount = 0;
}

void cUnitBase::onLevelLoaded() {
    cDamageableBase::onLevelLoaded();
    if (mShadowTexture) {
        void* sprite = spriteFreelistTake(0x4C);
        if (sprite) {
            sprite = spriteConstructFromTexture(sprite, mShadowTexture);
        }
        mpShadowSprite = static_cast<sSprite*>(sprite);
        if (sprite) {
            spriteSetKind(mpShadowSprite, 0, 3);
            spriteSetLayerWrap(mpShadowSprite, 0, 5);
        }
    }
    if (mGhostArmy == -1) {
        mGhostArmy = mArmy;
    }
}

// the unit changes sides (SetUnitAllegiance): the net owner, the army and the army bits of the shape flags
extern "C" void unitSetArmy(cUnit* unit, int army) {
    if (unit->getInfo()) {
        gMissionData->transfer(reinterpret_cast<cNetObject*>(unit), army);
    }
    unit->mOwnerArmy = army;
    u32 flags = unitGetKindMask(unit);
    u32 mask = armyGetMask(army);
    unitSetShapeFlags(unit, (flags & ~0x21C23) | mask);
}

void cUnit::onLevelLoaded() {
    psCopyMtx44(&spawnMatrix, &mRight);
    mFlags |= 0x8000000;
    getMaterial()->setFullHealth();
    getInfo();
    if (gGame.mIsNetworkGame || gGame.mNumPlayers > 1) {
        mObjectId = gGame.mpSession->mpMessages->addObject(reinterpret_cast<cNetObject*>(this));
    }
    if (mpNetSender) {
        mpNetSender->fillMotionMessage();
    }
    mRemote = false;
    mbPOW = (mUnitInstanceFlags >> 6) & 1;
    mbInvisible = 0;
    mpNearestHostile = 0;
    mNearestHostileDistSq = 0.0f;
    for (int i = 0; i < 7; i++) {
        mInvisDetectedAt[i] = 0.0f;
    }
    mLastDetectTime = 0.0f;
    gLoadedUnitCount++;
    getInfo();
}

void cUnit::onLevelStart() {
    if (!(mFlags2E8 & 1)) {
        gStartedMapUnitCount++;
    }
    if (gGame.mIsNetworkGame) {
        int army = mOwnerArmy;
        if (army == 5) {
            if (!gGame.isLocalPlayerFirst()) {
                becomeRemote();
            }
        } else if (gLevelSettings->mAI[army]) {
            if (!gGame.isLocalPlayerFirst()) {
                becomeRemote();
            }
        } else if (army != playerGetArmy(gGame.mpSession->getLocalPlayer())) {
            becomeRemote();
        }
        if (mUnitFlags & 0x100000) {
            unitCreateDamageSender(this);
        }
    }
    if (!mDontRegisterBirth) {
        gMissionData->add(reinterpret_cast<cNetObject*>(this));
    }
}

void cUnit::becomeRemote() {
    if (!mRemote) {
        mRemote = true;
        unitRestartActionsForRemote(reinterpret_cast<cUnitBrain*>(mpBrain));
        unitCreateDamageSender(this);
    }
}

void cUnit::becomeLocal() {
    if (mRemote) {
        mRemote = false;
        unitRestartActions(reinterpret_cast<cUnitBrain*>(mpBrain));
    }
}

cUnit::~cUnit() {
    unitDeactivate(this);
    if (mpBrain) {
        delete reinterpret_cast<cUnitBrain*>(mpBrain);
    }
    if (mpPageEntry) {
        delete mpPageEntry;
    }
    if (mpNetSender) {
        delete mpNetSender;
    }
    if (mpDamageSender) {
        delete mpDamageSender;
        mpDamageSender = 0;
    }
}

// the distances between which the unit's shadow fades out (the near one where it is gone)
extern "C" void unitGetShadowFadeRange(cUnit* unit, f32* fadeEnd, f32* fadeStart, int always, int forced, cWorldObject* camera) {
    if (always) {
        *fadeStart = 100.0f;
        bool inFront;
        if (forced) {
            inFront = true;
        } else {
            sVector4 offset = unit->mPosition;
            psSubVec3From(&offset, &camera->mPosition);
            inFront = psDot3(&offset, &camera->mForward) > 0.0f;
        }
        if (inFront) {
            *fadeEnd = 150.0f;
        } else {
            *fadeEnd = 50.0f;
        }
    } else {
        *fadeEnd = gUnitShadowDistance;
        f32 shadowDistance = gUnitShadowDistance;
        *fadeStart = 0.7f * shadowDistance;
    }
}

// the 2D turn of flatQuadFromPlacement (cBloomEffect): four xz rows
struct sMatrixXZ {
  sVectorXZ mRow[4];
};

// the matrix rows (x, 0, z, 0) of a 2D one
static inline void setRowsXZ(sMatrix& m, const sMatrixXZ& turn) {
    for (int i = 0; i < 4; i++) {
        m.mRow[i].x = turn.mRow[i].x;
        m.mRow[i].z = turn.mRow[i].z;
        m.mRow[i].y = 0.0f;
        m.mRow[i].w = 0.0f;
    }
}

// slot 198, the xz turn of the unit's matrix as the rows of a matrix
sMatrix cUnit::getShadowQuad(f32 a, f32 b) {
    sMatrix result;
    sMatrixXZ turn;
    flatQuadFromPlacement(&turn, a, b, reinterpret_cast<const sMatrix*>(&mRight));
    setRowsXZ(result, turn);
    return result;
}

// the half height of the unit's model at the sprite's scale
static inline f32 unitShadowSize(cUnit* unit, f32 scale) {
    cNodeHierarchy* resource = unit->mpModel->mpResource;
    f32 size = resource->mMax.z - resource->mMin.z;
    size *= 0.5f * scale;
    return size;
}

// the unit's shadow may lie on buildings (its info's flag 2)
static inline int unitShadowOnBuildings(cUnit* unit) { return (unit->getInfo()->mShadowFlags >> 1) & 1; }
static inline cWorld* currentWorld() { return gWorld; }

// why a unit has a shadow
struct sShadowKind {
    int mAlways;        // the unit's flag 0x200000: a shadow at any distance
    int mDynamic;       // draw flag 1
};

// the shadow decal under the unit, faded by the distance from the nearest camera and the height above the ground
extern "C" void unitUpdateShadow(cUnit* unit) {
    f32 fadeScale;
    f32 alpha;
    sShadowKind kind;
    kind.mAlways = (unit->mUnitFlags >> 21) & 1;
    kind.mDynamic = unit->mDrawFlags & 1;
    if (!kind.mDynamic && !kind.mAlways) {
        unitReleaseShadow(unit);
        return;
    }
    if (unit->mContainerId != gNoObject[0]) {
        unitReleaseShadow(unit);
        return;
    }
    int rebuild = (unit->mDrawFlags >> 2) & 1;
    if (!unit->mpShadowDecal && kind.mDynamic && !rebuild) {
        rebuild = 1;
    }
    f32 scale;
    sSprite* sprite = unitGetShadowSprite(unit, &scale);
    if (sprite) {
        cCamera* camera = cameraFindNearestToPosition(&unit->mPosition, 1);
        if (!camera) {
            unitReleaseShadow(unit);
            return;
        }
        f32 shadowRange = unit->mCameraDistance;
        f32 distance = camera->mpView->mFov * shadowRange;
        f32 fadeEnd;
        f32 fadeStart;
        unitGetShadowFadeRange(unit, &fadeEnd, &fadeStart, kind.mAlways, kind.mDynamic, camera);
        f32 size = unitShadowSize(unit, scale);
        f32 grow = minByDifference(size, 3.0f);   // scalar_ops' select by difference
        f32 d = grow - 1.0f;
        if (d < 0.0f) {
            grow = 1.0f;
        }
        fadeEnd *= grow;
        fadeStart *= grow;
        if (distance > fadeEnd) {
            unitReleaseShadow(unit);
            return;
        }
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, &unit->mPosition);
        probe.trace(unit);
        f32 height = unit->mPosition.y - probe.mStart.y;
        f32 lift = height / 45.0f;
        if (height > 45.0f) {
            unitReleaseShadow(unit);
            return;
        }
        fadeScale = 1.0f / (fadeEnd - (f32)fadeStart);
        alpha = 0.003921569f * unit->mDrawAlpha;
        if (distance > fadeStart) {
            alpha = 1.0f - fadeScale * (distance - fadeStart);
            clampMinInPlace(alpha, 0.0f);
        }
        if (alpha < 0.005f) {
            fadeScale = 0.0f;
        } else {
            f32 none = 0.0f;
            if (lift > none) {
                alpha *= 1.0f - lift;
                alpha = alpha < none ? none : alpha;
            }
            alpha *= 4.0f;
        }
        if (alpha < 0.005f && rebuild) {
            unitReleaseShadow(unit);
            return;
        }
        if (!probe.mHit.isHit() || (probe.mHit.mFlags & 0x10)) {
            unitReleaseShadow(unit);
            return;
        }
        if (rebuild) {
            unitReleaseShadow(unit);
            sMatrix corners = unit->getShadowQuad(height, size);
            f32 uv[4];
            uv[0] = 0.0f;
            uv[1] = 0.0f;
            uv[2] = 1.0f;
            uv[3] = 1.0f;
            u32 onObjects = 0;
            sVector4 normals[5];                    // the four corners' and the centre's (decalCreateOnPoints reads five)
            psCopyVec4(&normals[4], &probe.mAim);
            int onBuildings = unitShadowOnBuildings(unit);
            u8 onObject[4];
            for (int i = 0; i < 4; i++) {
                psCopyVec4(&probe.mStart, &unit->mPosition);
                probe.mStart.x = corners.mRow[i].x;
                probe.mStart.z = corners.mRow[i].z;
                probe.trace(unit);
                onObject[i] = 0;
                if (onBuildings && probe.mObjectId != gNoObject[0]) {
                    cObjectHeader* found = cReflectionManager::get().findObject(*reinterpret_cast<cObjectId*>(&probe.mObjectId));
                    cWorldObject* object = found ? static_cast<cWorldObject*>(found) : 0;
                    cAnimatedModel* model;
                    if (object && object->isKindOf(&cDestroyableObject::sClass) && (model = object->getModel()) != 0) {
                        cNodeHierarchy* shape = model->mpResource;
                        f32 width = shape->mMax.x - shape->mMin.x;
                        f32 depth = __fabsf(shape->mMax.z - shape->mMin.z);
                        if (__fabsf(width) >= 5.0f && depth >= 5.0f) {
                            onObject[i] = 1;
                            onObjects++;
                        }
                    }
                }
                psCopyVec4(&normals[i], &probe.mAim);
                corners.mRow[i].y = probe.mStart.y;
            }
            if (onBuildings && onObjects) {
                f32 lowest = 100000.0f;
                int index = 0;
                if (onObject[0] && lowest > corners.mRow[0].y) {
                    lowest = corners.mRow[0].y;
                    index = 0;
                }
                if (onObject[1] && lowest > corners.mRow[1].y) {
                    lowest = corners.mRow[1].y;
                    index = 1;
                }
                if (onObject[2] && lowest > corners.mRow[2].y) {
                    lowest = corners.mRow[2].y;
                    index = 2;
                }
                if (onObject[3] && lowest > corners.mRow[3].y) {
                    index = 3;
                }
                for (int i = 0; i < 4; i++) {
                    corners.mRow[i].y = 0.05f + corners.mRow[index].y;
                    psCopyVec4(&normals[i], &normals[index]);
                }
            }
            int flat = onBuildings && onObjects >= 2;
            int lifted = onBuildings && onObjects;
            cWorld* world = currentWorld();
            unit->mpShadowDecal = decalCreateOnPoints(unit, world, spriteToIndex(sprite), &corners, uv, 0, normals, lifted, flat, 0, 0);
        }
        if (unit->mpShadowDecal) {
            sU8Color colour = gRenderParams->mShadowColour;
            scaleColour(&colour.r, &colour.b, alpha, gRenderParams->mShadowAlpha);
            colour.a = 0xFF;
            decalSetColourOfOwner(unit->mpShadowDecal, unit, &colour.r);
            spriteSetColour(sprite, reinterpret_cast<const sU8Color*>(gProbeColour));
        }
        return;
    }
    unitReleaseShadow(unit);
}

extern "C" void unitReleaseShadow(cUnit* unit) {
    cKeptDecal* decal = unit->mpShadowDecal;
    if (decal) {
        if (decal->mpOwner == unit) {
            decal->release();
        }
        unit->mpShadowDecal = 0;
    }
}

// the alpha of an invisible unit as the local army sees it: whole for its own army, faded in over the detection time
// when it has been detected, else the least (none while a view is not ready)
extern "C" f32 unitGetInvisAlpha(cUnit* unit) {
    int army = unit->mOwnerArmy;
    int localArmy;
    if (gGame.mIsNetworkGame) {
        int player = gGame.mpSession->getLocalPlayer();
        localArmy = playerGetArmy(player);
    } else {
        localArmy = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : gDrawnPlayerIndex]->mLocalSide;
    }
    if (army != localArmy) {
        if (unitIsInvisDetectedByArmy(unit, localArmy)) {
            f32 detectedAt = unit->mInvisDetectedAt[localArmy];
            f32 now = gNoPauseTime;
            f32 invisDetectedTime = unit->getInfo()->mInvisDetectedTime;
            f32 t = invisDetectedTime - (now - detectedAt);
            t /= unit->getInfo()->mInvisDetectedTime;
            f32 least = gGame.anyViewNotReady() ? 0.0f : kInvisMinAlpha[0];
            t = minByDifference(t, 1.0f);
            return t < least ? least : t;
        }
        return gGame.anyViewNotReady() ? 0.0f : kInvisMinAlpha[0];
    }
    return 1.0f;
}

// slot 197, the draw alpha of an invisible unit
f32 cUnit::getInvisibilityAlpha() {
    if (mbInvisible && objectIsLive(this)) {
        return unitGetInvisAlpha(this);
    }
    return 1.0f;
}

// as cWorldObject's
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

static inline bool isDrawn(cUnit* unit) {
    if (!unit->State || (unit->mFlags & 0x1000)) {
        return false;
    }
    return isSeenInView(unit->getCollisionModel()->mFlags, gCurrentView->mId);
}

// slot 65, drawn only when it is started and seen in the view
void cUnit::draw() {
    if (isDrawn(this)) {
        cWorldObject::draw();
    }
}

static inline bool unitStarted(const cUnit* unit) {
    return unit->State != 0;
}

extern "C" int unitActivateUnlessStarted(cUnit* unit) {
    if (unitStarted(unit)) {
        return 0;
    }
    if ((unit->State == 3 || unit->State == 4) && (unit->mDrawFlags & 1)) {
        unit->mLifePhase = 5;
        return 1;
    }
    return unitActivate(unit);
}

// starts the unit: its model made and placed in the world, listed as active
extern "C" int unitActivate(cUnit* unit) {
    if (!objectIsLive(unit)) {
        return 0;
    }
    unit->mPickedByPlayerMask = 0;
    unit->State = 1;
    unit->mLifePhase = -1;
    unit->mUnitFlags &= ~0x200000;
    if ((unit->isDestroyed() || (unit->mFlags & 0x100000)) && unit->mpModel) {
        delete unit->mpModel;
        unit->mpModel = 0;
    }
    unit->mFlags &= ~0x181000;
    unit->clearMaterialFlags(0xFF);
    unit->mStateFlags = 0;
    unitSetModel(unit, 1, unit->getTypeFlags(), 0);
    unit->getSpawnPlacement(&unit->mRight);
    if ((unit->mFlags2E8 & 3) != 1) {
        worldPlaceModel(gWorld, unit->mpModel, &unit->mRight, !(unit->mUnitFlags & 0x80));
    } else {
        modelPlaceAtMatrix(unit->mpModel, reinterpret_cast<const sMatrix*>(&unit->mRight));
    }
    unit->mpModel->mFlags &= ~0x3C;
    unit->mCameraDistance = 0.0f;
    unit->mDrawFlags &= ~1;
    unit->mUpdateLod = 0;
    unit->refreshModelPlacement(1);
    if (unitIsActive(unit) && unitIsCommandable(unit) && !unit->mVehicleOccupant) {
        gGame.mpPageManager->addItem(reinterpret_cast<cPageItem*>(unit));
    }
    unit->mFadeTimer = 0.0f;
    unit->mAlpha = 255.0f;
    unit->onAddToWorld();
    unit->mCollidable = 1;
    return 1;
}

// the unit's spawning effect and sound
extern "C" void unitPlaySpawnEffect(cUnit* unit) {
    if ((unit->mFlags2E8 & 3) != 1) {
        if (unit->getInfo()->mSpawningEffect) {
            cEffectManager* effects = gEffectManager;
            effects->start(reinterpret_cast<const cEffectDef*>(unit->getInfo()->mSpawningEffect),
                                  reinterpret_cast<cEffectHandle*>(&unit->mSpawnEffectHandle), 0, 0, 0);
            unit->mSpawnEffectHandle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&unit->mRight));
        }
        if (unit->getInfo()->mSpawningSound && !unit->getInfo()->mSpawningSound->mHasLoop) {
            soundPlay(unit->getInfo()->mSpawningSound, 'UNI0', 0, &unit->mPosition, 0, 0, 0, 0);
        }
    }
}

// stops the unit: out of the world and the active list, its placement kept as the spawn matrix
extern "C" void unitDeactivate(cUnit* unit) {
    if (unit->State) {
        unit->State = 0;
        unit->mLifePhase = -1;
        if (unit->getMoveController()) {
            unit->getMoveController()->stop();
        }
        worldRemoveEntry(gWorld, unit->mpModel->mWorldEntry);
        if (unitIsActive(unit) && unitIsCommandable(unit)) {
            gGame.mpPageManager->removeItem(reinterpret_cast<cPageItem*>(unit));
        }
        copyMatrix(&unit->spawnMatrix, &unit->mRight);
        unit->onRemoveFromWorld();
        unitStopWeapons(unit);
        modelSetShapeFlags(unit->mpModel, 0);
        if (unit->mDrawFlags & 0x1000) {
            gCoopMarkers.clearForUnit(reinterpret_cast<cNetObject*>(unit));
        }
    }
}

// the death score effect, as strong as the score, shown to the local player of a level of type 3 when not allied
extern "C" void unitStartDeathScoreEffect(cUnit* unit, u32 score) {
    cUnitBase* info = unit->getInfo();
    unit->mbDeathScoreShown = 1;
    if (!info->mDeathScoreEffect || !score || unit->mDeathScoreEffectHandle.isActive()) {
        return;
    }
    if (gLevelSettings->mLevelType != 3) {
        return;
    }
    cNetObject* local = gPlayerControllers->mpPlayer[0]->mpLocalUnit;
    if (!local || unitOwnersAreAllied(reinterpret_cast<cNetObject*>(unit), local)) {
        return;
    }
    cEffectManager* effects = gEffectManager;
    effects->start(reinterpret_cast<const cEffectDef*>(unit->getInfo()->mDeathScoreEffect),
                   reinterpret_cast<cEffectHandle*>(&unit->mDeathScoreEffectHandle), 0, 0, 1);
    unit->mDeathScoreEffectHandle.setIntensity(reinterpret_cast<const void*>(1), 0.001f * score + 0.0001f);
    effectHandleSetPositionXyz(&unit->mDeathScoreEffectHandle, reinterpret_cast<const sVector4*>(unit->getModel()->mWorldEntry));
    unitUpdateDeathScoreEffect(unit);
}

// turns the death score effect to the local player's camera
extern "C" void unitUpdateDeathScoreEffect(cUnit* unit) {
    if (gLevelSettings->mLevelType == 3 && unit->getInfo()->mDeathScoreEffect && unit->mDeathScoreEffectHandle.isActive()) {
        cCamera* camera = gPlayerControllers->mpPlayer[0]->mpCamera;
        if (camera) {
            effectHandleSetRotationRowsTransposed(&unit->mDeathScoreEffectHandle, &camera->mRight);
        }
    }
}

// forgets the registered objects and both timed unit tables
extern "C" void unitClearTargetTables(cUnit* unit) {
    objectTableClear(unitGetObjectTable(reinterpret_cast<cOrderUnit*>(unit)));
    timedUnitTableClear(&unit->mAttackers);
    timedUnitTableClear(&unit->mTargetedUnits);
}

// as cCharacter's (cCharacter::onUpdate)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15)
    : mAmount(0.0f), mpSource(source), mFlag14(flag14), mFlag15(flag15), mFlag16(1) {}

// with the amount (cUnit::takeDamage)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15, f32 amount)
    : mAmount(amount), mpSource(source), mFlag14(flag14), mFlag15(flag15), mFlag16(1) {}

// slot 227, the unit dies: its pickup dropped, the killer told, the crew thrown out (burning or smouldering by the
// level's bail-out data), the weapons let go, the container told, and the revive time set from the installations that revive it
void cUnit::onKilled(cUnit* killer, int fromContainer, int flag) {
    int count;
    cUnit* occupant;
    f32 multiplier;
    cUnit* killerUnit = 0;
    if (getInfo()->mPickupDropped) {
        bool air = isKindOf(&cAirVehicle::sClass);
        int flags = (air ? 0x10 : 0) | (getInfo()->mDefaultPickupLaunchVelocity ? 0x100 : 0);
        const f32* position = mpModel->mWorldEntry;
        pickupDrop(this, getInfo()->mPickupDropped, position, &getInfo()->mPickupLaunchVelocity, flags);
    }
    if (killer) {
        mKillerId = killer->mId;
        if (killer->isKindOf(&cUnit::sClass)) {
            killerUnit = killer;
            if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(this), reinterpret_cast<cNetObject*>(killer))) {
                killer->queueVoice(8);
            }
        }
    }
    if (mFlags & 0x100000) {
        return;
    }
    if (gGame.mIsNetworkGame && !mRemote && (!fromContainer || (mFlags2E8 & 2))) {
        gGame.mpSession->mpMessages->sendUnitKilled(reinterpret_cast<cNetObject*>(this),
                                                     reinterpret_cast<cNetObject*>(killerUnit), flag);
    }
    if (getMoveController()) {
        getMoveController()->stop();
    }
    setBlastFlag();
    setNetworkFlag();
    if (getSeats()) {
        for (u32 i = 0; i < 10; i++) {
            sSeat* seat = getSeats()->getSeat(i);
            occupant = seat->mpUnit;
            if (occupant) {
                cExitCarrierMessage thrown(&occupant->mForward.x, 1.0f, true, 0.0f, 1);
                thrown.send(&static_cast<cMsgQueue&>(*occupant));
                cDamagedMessage hit(reinterpret_cast<cNetObject*>(killer), true, !occupant->mRemote);
                hit.send(&static_cast<cMsgQueue&>(*occupant));
                gGame.mpPageManager->removeItem(reinterpret_cast<cPageItem*>(occupant));
                occupant->mbRemovedFromPage = 1;
                getSeats()->removeUnitFromSeat(i);
                if (occupant->isKindOf(&cCharacter::sClass)) {
                    cBailOutData* bailOut = gLevelSettings->mBailOutData;
                    if (bailOut) {
                        if (bailOut->rollBurn(this)) {
                            cCharacter* character = static_cast<cCharacter*>(occupant);
                            occupant->mHeat = 1.5f * reinterpret_cast<cDamageableBase*>(character->getTypeData())->mBurningThreshold;
                        } else if (bailOut->rollSmoulder(this)) {
                            cCharacter* character = static_cast<cCharacter*>(occupant);
                            // the smouldering threshold first
                            f32 smoulder = reinterpret_cast<cDamageableBase*>(character->getTypeData())->mSmoulderingThreshold;
                            f32 burning = reinterpret_cast<cDamageableBase*>(character->getTypeData())->mBurningThreshold;
                            occupant->mHeat = 0.5f * (burning + smoulder);
                        }
                    }
                }
            }
            if (seat->mpData) {
                seat->mpData->stopFiringEffects();
            }
            if (seat->mpPlayerWeapon) {
                seat->mpPlayerWeapon->stopFiringEffects();
            }
            weaponTableRemoveWeapon(unitGetWeapons(this), reinterpret_cast<cAttachedWeapon*>(seat->mpData),
                                    reinterpret_cast<sWeaponSlotMount*>(seat));
        }
    } else {
        cAttachedWeapon* weapon = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1);
        if (weapon) {
            weapon->stopEffects();
        }
    }
    cWeaponTable* weapons = unitGetWeapons(this);
    weapons->mTargetBits = 0;
    weapons->mbAnyTargetClass = 0;
    mFlags |= 0x100000;
    if (fromContainer) {
        cObjectId id;
        id.mValue = mContainerId;
        cObjectHeader* found = cReflectionManager::get().findObject(id);
        if (found ? static_cast<cObject*>(found) : 0) {
            cObjectId containerId;
            containerId.mValue = mContainerId;
            cObjectHeader* header = cReflectionManager::get().findObject(containerId);
            cNetObject* container = header ? reinterpret_cast<cNetObject*>(static_cast<cObject*>(header)) : 0;
            container->seatListRemoveUnitFromSeat(mSeatIndex);
            cPassengerLeftMessage left(reinterpret_cast<cOrderUnit*>(this));
            msgQueueDispatch(&container->mQueue, &left, getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId));
        }
    }
    gGame.mpPageManager->removeItem(reinterpret_cast<cPageItem*>(this));
    cPlayerController* player = unitFindLocalPlayer(this);
    if (player && !(reinterpret_cast<cCamera*>(player->mpCamera)->mFlags & 4) && player->mpHUD) {
        hudSetStateOfMultiCountWidgets(player->mpHUD, this);
    }
    multiplier = 0.0f;
    count = 0;
    for (cInstallationPoolEntry* it = (cInstallationPoolEntry*)gInstallationPoolList.mRing.mpBegin; it != (cInstallationPoolEntry*)gInstallationPoolList.mRing.mpEnd;
         it = (cInstallationPoolEntry*)(sPoolRing::nodeOf(it)->mpNext + 1)) {
        cStrategicInstallation* installation = static_cast<cStrategicInstallation*>(it->mpOwner);
        if (installation->mOwner == mOwnerArmy && installation->mType != 4 && installationCanRevive(installation, this)) {
            count++;
            multiplier += installation->mMultiFacilityReviveTimeMultiplier;
        }
    }
    if (count > 1) {
        multiplier = multiplier / count;
    } else {
        multiplier = 1.0f;
    }
    f32 now = gGameTime;
    mNextReviveTime = multiplier * getInfo()->mReviveTime + now;
    unitClearTargetTables(this);
    mCollidable = 1;
}

// a dead unit (mFlags 0x100000 without 0x4) whose current action allows it, outside a challenge
extern "C" int unitCanRevive(cUnit* unit) {
    if (gGame.mVictoryArmy == -1 && (unit->mFlags & 0x100004) == 0x100000) {
        cOrder* current = unitGetActions(unit)->mpCurrent;
        if (current && current->allowsRevive()) {
            return 1;
        }
    }
    return 0;
}

// the first revivable dead unit of the army and group type with no player, scripted or not as asked
extern "C" cUnit* unitFindDeadOfArmy(int army, u8 type, int scripted, u32 occupant) {
    for (sPageEntry* entry = (sPageEntry*)gUnitPoolList.mpFirst; entry != (sPageEntry*)gUnitPoolList.mpEnd;
         entry = (sPageEntry*)(sPoolRing::nodeOf(entry)->mpNext + 1)) {
        cUnit* unit = reinterpret_cast<cUnit*>(entry->mpItem);
        if (army == unit->mOwnerArmy && type == unit->getGroupType() && occupant == (unit->mVehicleOccupant != 0) &&
            unitCanRevive(unit) && !unit->mpPlayer) {
            if (unit->mpScript) {
                if (scripted) {
                    return unit;
                }
            } else if (!scripted) {
                return unit;
            }
        }
    }
    return 0;
}

// the first unit of the army and group type
extern "C" cUnit* unitFindOfArmy(int army, u8 type, u32 occupant) {
    for (sPageEntry* entry = (sPageEntry*)gUnitPoolList.mpFirst; entry != (sPageEntry*)gUnitPoolList.mpEnd;
         entry = (sPageEntry*)(sPoolRing::nodeOf(entry)->mpNext + 1)) {
        cUnit* unit = reinterpret_cast<cUnit*>(entry->mpItem);
        if (army == unit->mOwnerArmy && type == unit->getGroupType() && occupant == (unit->mVehicleOccupant != 0)) {
            return unit;
        }
    }
    return 0;
}

// up to count revivable dead units of the army and group type with no player
extern "C" u32 unitFindDeadOfArmyMany(int army, u8 type, u32 occupant, cUnit** units, u32 count) {
    sPageEntry* entry;
    cUnit** out;
    u32 found = 0;
    if (count) {
        out = units;
        for (entry = (sPageEntry*)gUnitPoolList.mpFirst; entry != (sPageEntry*)gUnitPoolList.mpEnd;
             entry = (sPageEntry*)(sPoolRing::nodeOf(entry)->mpNext + 1)) {
            cUnit* unit = reinterpret_cast<cUnit*>(entry->mpItem);
            if (unitCanRevive(unit) && !unit->mpPlayer && army == unit->mOwnerArmy && type == unit->getGroupType() &&
                occupant == (unit->mVehicleOccupant != 0)) {
                found++;
                *out++ = unit;
                if (found >= count) {
                    return found;
                }
            }
        }
    }
    return found;
}

// slot 228, revives a dead unit
void cUnit::revive(int revive) {
    if (mFlags & 0x100000) {
        mFlags &= ~0x100000;
        mFlags &= ~0x4;
        mFlags &= ~0x400000;
        setHealthPercent(100);
        mpLastAttacker = 0;
        clearMaterialFlags(0xFF);
        mStateFlags = 0;
        mFadeTimer = 0.0f;
        mDeathScore = 0;
        mbDeathScoreShown = 0;
        mFlags &= ~0x1000;
        mFlags &= ~0x200;
        mbRemovedFromPage = 0;
        if (unitIsActive(this) && unitIsCommandable(this)) {
            gGame.mpPageManager->addItem(reinterpret_cast<cPageItem*>(this));
        }
        State = 1;
        mLifePhase = -1;
        if (revive) {
            unitPlaySpawnEffect(this);
        }
        gMissionData->add(reinterpret_cast<cNetObject*>(this));
        mSpawnCounter = (mSpawnCounter + 1) & 0xF;
    }
}

// stops every weapon of the unit (its seats' or its own), its effects and its shadow
extern "C" void unitStopWeapons(cUnit* unit) {
    if (unit->getSeats()) {
        for (int i = 0; i < 10; i++) {
            if (unit->getSeats()->getSeat(i)->mpData) {
                unit->getSeats()->getSeat(i)->mpData->stopFiringEffects();
            }
            if (unit->getSeats()->getSeat(i)->mpPlayerWeapon) {
                unit->getSeats()->getSeat(i)->mpPlayerWeapon->stopFiringEffects();
            }
        }
    } else {
        if (unit->mpPlayerWeapon) {
            reinterpret_cast<cAttachedWeapon*>(unit->mpPlayerWeapon)->stopEffects();
        }
        cAttachedWeapon* weapon = unit->getPrimaryWeapon();
        if (weapon) {
            weapon->stopEffects();
        }
    }
    unit->clearTaggedEffects();
    unitReleaseShadow(unit);
}

// slot 268's search for a free place: the unit, the shapes that block a candidate, the candidate sphere and whether it is
// on a platform (a destroyable object with cover)
struct sPlaceQuery {
  cUnit* mpUnit;
  int mBlocked;
  sVector4 mSphere;
  u8 mOnPlatform;
};

// worldQuerySphere's callback of slot 268: another object's shape blocks the place unless it is a platform
// (counted apart) or reports no contact
extern "C" bool unitPlaceQueryCallback(sRadarShapeHit* hit, sPlaceQuery* query) {
    cUnit* object = hit->mpUnit;
    if (object != query->mpUnit) {
        if (object->isKindOf(&cDestroyableObject::sClass) &&
            (reinterpret_cast<cDestroyableObject*>(object)->mpShape->CollideType & 8)) {
            query->mOnPlatform = 1;
            return true;
        }
        if (reinterpret_cast<sVector4*>(hit)->w < 10.0f ||
            object->getHitTestInterface()->touchesSphere(reinterpret_cast<const sSphere*>(&query->mSphere), reinterpret_cast<const sVector4*>(hit))) {
            query->mBlocked++;
        }
    }
    return true;
}

// the cosine of the angle
static inline f32 cosine(f32 angle) { return (f32)cos(angle); }

// the vector turned about y by the angle
static inline void turnAboutY(sVector4& v, f32 angle) {
    f32 s = sin(angle);
    f32 c = cosine(angle);
    f32 x = v.x;
    f32 z = v.z;
    v.z = c * z - s * x;
    v.x = s * z + c * x;
}

// slot 268, a free place for the unit at or around the position (Teleport): a water vehicle needs water all around
// its radius; then the place and up to twelve around it (on two rings) are tried against the world's shapes; 0 when none
// is free or the first is not and only it was asked for
int cUnit::findFreePlace(sVector3* position, f32 distance, int checkWater, int exact) {
    cGroundProbe probe;
    if (mpModel && isKindOf(&cWaterVehicle::sClass) && checkWater) {
        sVector4 offset;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = mpModel->mBoundingRadius;
        offset.w = 0.0f;
        for (f32 angle = 0.0f; angle < 6.2831855f; angle += 1.0471976f) {
            sVector4 point = offset;
            turnAboutY(point, angle);
            psAddVec3(&point, &point, position);
            psCopyVec4Pairs(probe.mStart, &point);
            if (probe.trace(this) > gWorld->mWaterLevel - 1.0f) {
                return 0;
            }
        }
    }
    if (mpModel && getTypeFlags() && getTouchShapeMask()) {
        sPlaceQuery query;
        query.mpUnit = this;
        psCopyVec4(&query.mSphere, reinterpret_cast<const sVector4*>(position));
        u32 i = 0;
        f32 start = randomFloatBelow(6.2831855f);
        do {
            query.mBlocked = 0;
            query.mOnPlatform = 0;
            query.mSphere.w = mpModel->mBoundingRadius;
            psCopyVec4(&probe.mStart, &query.mSphere);
            query.mSphere.y = probe.trace(this);
            worldQuerySphere(gWorld, &query.mSphere, 0xA1621FEB, (bool (*)(sVector4*, void*))unitPlaceQueryCallback, &query, 3);
            if (!query.mBlocked) {
                psCopyVec4(position, &query.mSphere);
                if (query.mOnPlatform) {
                    mPlaceOnPlatform = 1;
                }
                return 1;
            }
            if (exact) {
                return 0;
            }
            sVector4 offset = gOrigin;
            f32 angle = 0.5235988f * (2.0f * i) + start;
            if (i < 6) {
                angle += 0.5235988f;
                offset.z = 0.5f * distance + 2.2f * mpModel->mBoundingRadius;
            } else {
                offset.z = 4.4f * mpModel->mBoundingRadius + distance;
            }
            turnAboutY(offset, angle);
            sVector4 sum = psAdd3(offset, *reinterpret_cast<sVector4*>(position));
            psCopyVec4(&query.mSphere, &sum);
        } while (i++ < 12);
        return 0;
    }
    return 1;
}

// revives the unit at the spot (the network game is told)
extern "C" void unitReviveAtSpot(cUnit* unit, const sReviveSpot* spot) {
    if (spot) {
        unit->teleport(unit, const_cast<sVector3*>(&spot->mPosition), spot->mHeading, 1);   // the spot is read-only; teleport takes sVector3*
    }
    if (spot && unit->getMoveController()) {
        unit->getMoveController()->stop();
    }
    cUnitRevivedMessage revived;
    revived.dispatch(&static_cast<cMsgQueue&>(*unit));
    if (gGame.mIsNetworkGame && !unit->mRemote) {
        gGame.mpSession->mpMessages->sendUnitRevive(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<const sNetVec4*>(spot));
    }
}

// the unit spawned at the spot, its script restarted at the function (stopped without one)
extern "C" void unitSpawnAtSpot(cUnit* unit, const sReviveSpot* __restrict spot, const char* function) {
    unit->teleport(unit, const_cast<sVector3*>(&spot->mPosition), spot->mHeading, 0);   // the spot is read-only; teleport takes sVector3*
    cUnitRevivedMessage spawned;
    spawned.dispatch(&static_cast<cMsgQueue&>(*unit));
    if (unit->mpScript) {
        if (function) {
            unit->mpScript->restart(cFxString8(function));
        } else {
            unit->mpScript->stop();
        }
    }
    if (gGame.mIsNetworkGame && !unit->mRemote) {
        gGame.mpSession->mpMessages->sendUnitSpawnAt(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<const sNetVec4*>(spot),
                                                     0, 0, 0);
    }
}

// the unit revived into the carrier (slot 265), its script restarted at the function (stopped without one)
extern "C" int unitSpawnInCarrier(cUnit* unit, cUnit* carrier, const char* function) {
    unit->revive(0);
    int seated = unit->boardCarrier(carrier, -1);
    if (unit->mpScript) {
        if (function) {
            unit->mpScript->restart(cFxString8(function));
        } else {
            unit->mpScript->stop();
        }
    }
    if (gGame.mIsNetworkGame && !unit->mRemote) {
        gGame.mpSession->mpMessages->sendUnitSpawnInCarrier(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(carrier));
    }
    return seated;
}

extern "C" f32 unitSignedAngleTo(cUnit* unit, const sVector4* direction) {
    sVectorXZ xz;
    xz.x = direction->x;
    xz.z = direction->z;
    return unitSignedAngleToXZ(unit, &xz);
}

// scales an xz vector to length 1 (0 when it has none)
static inline void normalizeXZ(sVectorXZ* v) {
    f32 length = squareRoot(v->x * v->x + v->z * v->z);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v->x *= scale;
        v->z *= scale;
    } else {
        v->z = 0.0f;
        v->x = 0.0f;
    }
}

// the angle from the unit's xz heading to the direction, negative to its left
extern "C" f32 unitSignedAngleToXZ(cUnit* __restrict unit, const sVectorXZ* to) {
    sVectorXZ forward;
    forward.z = unit->mForward.z;
    forward.x = unit->mForward.x;
    f32 result = 0.0f;
    if (forward.x != result || forward.z != result) {
        if (to->x || to->z) {
            sVectorXZ target;
            target.x = to->x;
            target.z = to->z;
            normalizeXZ(&target);
            normalizeXZ(&forward);
            f32 angle = mathAcosClamped(forward.x * target.x + forward.z * target.z);
            sVectorXZ side;
            side.set(unit->mRight.x, unit->mRight.z);
            result = side.x * target.x + side.z * target.z >= 0.0f ? angle : -angle;
        }
    }
    return result;
}

// slot 206, the current action's scale of a damage of the type (1 without an action)
f32 cUnit::getActionDamageScale(int type) {
    cOrder* current = unitGetActionStack(this)->mpCurrent;
    if (current) {
        return current->getDamageScale(type);
    }
    return 1.0f;
}

// the object of an id, or 0
static inline cObject* objectOf(cObjectId& id) {
    cObjectHeader* found = cReflectionManager::get().findObject(id);
    return found ? static_cast<cObject*>(found) : 0;
}

// the result of damage that was applied: 0, or 7 when it came from the front
static inline int appliedDamageResult(int fromFront) {
    int result = 0;
    if (fromFront) {
        result = 7;
    }
    return result;
}

// slot 203, damage from an attacker (a projectile or explosion counts for its owner): scaled by the damage
// tables (the side hit), the action, the level's armour and damage bonuses; 0 when applied (7 from the front), 1 or 2 when
// the unit is not hurt; the fraction of the health taken (or given back) through the ratio; the radio and the killer follow
int cUnit::takeDamage(f32 damage, cObject* attacker, int type, int amount, f32* ratio) {
    cObjectId killer;
    u32 unitFlags;
    killer.mValue = gNoObject[0];
    int result = 2;
    s8 healthBefore = getHealthPercent();
    f32 scaled = 0.0f;
    f32 unused;
    ratio = ratio ? ratio : &unused;
    *ratio = 0.0f;
    if (!unitCanTakeDamage(this)) {
        return 2;
    }
    if ((mFlags & 0x100000) || getHealth() <= 0.0f) {
        return 2;
    }
    cUnit* attackerUnit = 0;
    if (attacker) {
        cObject* source;
        if (attacker->isKindOf(&cProjectile::sClass)) {
            cObjectId owner = static_cast<cProjectile*>(attacker)->mSourceId;
            cObjectHeader* found = cReflectionManager::get().findObject(owner);
            source = found ? static_cast<cObject*>(found) : 0;
        } else if (attacker->isKindOf(&sClass__10cExplosion)) {
            cObjectId owner = static_cast<cExplosion*>(attacker)->mSourceId;
            cObjectHeader* found = cReflectionManager::get().findObject(owner);
            source = found ? static_cast<cObject*>(found) : 0;
        } else {
            source = attacker;
        }
        if (source && source->isKindOf(&cUnit::sClass)) {
            attackerUnit = static_cast<cUnit*>(source);
        }
    }
    if (!gSkipDamageRules) {
        if (isKindOf(&cCharacter::sClass)) {
            if ((mFlags2E8 & 3) == 1) {
                return 1;
            }
            if (attacker && attacker->isKindOf(&cProjectile::sClass) &&
                characterCanBlockProjectile(static_cast<cCharacter*>(this), static_cast<cProjectile*>(attacker))) {
                return 2;
            }
            if (!unitIsActive(this) && unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1) &&
                unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1)->mbFiringBlocked && type != 0xC) {
                return 1;
            }
        }
        if (isKindOf(&cBuildingImp::sClass) && static_cast<cBuildingImp*>(this)->getBase()->mIndestructible) {
            return 2;
        }
    }
    int fromFront = 0;
    if (attacker) {
        if (type && amount) {
            scaled = damage * scaleDamage((f32)amount, mUnitFlags & 1, type);
        } else if (attacker->getDamageSource()) {
            sVector4 position;
            attacker->getDamageSource()->getPosition(&position);
            fromFront = unitFindCoverAgainst(this, &position) != 0;
            unitFlags = mUnitFlags;
            scaled = damage * attacker->getDamageSource()->getDamageFactor(unitFlags & 1, getDamageTypes(fromFront), getDamageFactors(fromFront), 10,
                                                        getDefaultDamageFactor(fromFront));
        }
        if (attacker->isKindOf(&cProjectile::sClass)) {
            killer = static_cast<cProjectile*>(attacker)->mSourceId;
        } else if (attacker->isKindOf(&sClass__10cExplosion)) {
            killer = static_cast<cExplosion*>(attacker)->mSourceId;
        } else {
            killer.mValue = attacker->mId;
        }
    } else {
        scaled = 0.0f;
        killer.mValue = gNoObject[0];
    }
    if (getInfo()->mPlayerDamageOnly) {
        if ((s32)killer.mValue != gNoObject[0]) {
            cObject* source = objectOf(killer);
            if (!source || !source->isKindOf(&cUnit::sClass)) {
                return 2;
            }
            if (!source || !static_cast<cUnit*>(source)->mpPlayer) {
                return 2;
            }
        } else {
            return 2;
        }
    }
    if (type == 99) {
        scaled = damage;
    } else {
        scaled *= getActionDamageScale(type);
        if (scaled > 0.0f && type != 7 && type != 11 && gLevelSettings->mDamageArmourBonus) {
            scaled *= gLevelSettings->mDamageArmourBonus->getArmourBonus(this);
            if ((s32)killer.mValue != gNoObject[0]) {
                cObjectHeader* found = cReflectionManager::get().findObject(killer);
                cObject* source = found ? static_cast<cObject*>(found) : 0;
                if (source->isKindOf(&cUnit::sClass)) {
                    scaled *= gLevelSettings->mDamageArmourBonus->getDamageBonus(source);
                }
            }
        }
    }
    if (!gSkipDamageRules && unitIsInvulnerable(this)) {
        scaled = scaled > 0.0f ? 0.0f : scaled;
    }
    if (gGame.mIsNetworkGame && mRemote) {
        u8 attackerId = 0xFF;
        if (attackerUnit) {
            attackerId = attackerUnit->mObjectId;
        }
        mpDamageSender->sendDamage(attackerId, scaled);
        return 2;
    }
    if (attacker && attacker->isKindOf(&cProjectile::sClass) && isKindOf(&cCharacter::sClass)) {
        sUnitTypeData* data = static_cast<cCharacter*>(this)->getTypeData();
        if (static_cast<cProjectile*>(attacker)->mpBullet->mObjFlags & 0x20) {
            burningHeatByFlames(&static_cast<cDestroyableMaterial&>(*this), reinterpret_cast<sDestroyBase*>(data), scaled);
        }
    }
    f32 health = getMaterial()->addHealth(-scaled);
    mpLastAttacker = static_cast<cUnit*>(objectOf(killer));
    if (health < 0.0f || unitIsInvulnerable(this)) {
        result = appliedDamageResult(fromFront);
    } else if (0.0f == health) {
        scaled = 0.0f;
        result = 2;
    }
    if (0.0f != scaled && (mDrawFlags & 1)) {
        sVector4 matrix[4];
        matrix[0] = mRight;
        matrix[1] = mUp;
        matrix[2] = mForward;
        matrix[3] = mPosition;
        sVector4 offset = gOrigin;
        if (mpModel && mpModel->mpResource) {
            cNodeHierarchy* resource = mpModel->mpResource;
            offset.y = (resource->mMax.y - resource->mMin.y) / 2.0f;
            psXformDirWAfterHigh(&offset, &offset, matrix);
        }
        f32 fraction = health / (f32)getMaxHealth();
        if (isKindOf(&cCharacter::sClass)) {
            if (isOutOfAir()) {
                psAddVec3(&matrix[3], &matrix[3], &offset);
                healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 1, 0);
            } else if (getMoveController()->isSwimming()) {
                healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 0, 0);
            } else {
                psAddVec3(&matrix[3], &matrix[3], &offset);
                healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 0, fromFront);
            }
        } else {
            psAddVec3(&matrix[3], &matrix[3], &offset);
            healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 0, 0);
        }
    }
    if (!gSkipDamageRules && attackerUnit &&
        unitArmiesAreEqualOrArmy5(reinterpret_cast<cOrderUnit*>(attackerUnit), reinterpret_cast<cOrderUnit*>(this), 1)) {
        scaled = 0.0f;
    }
    onDamaged(scaled, attacker, type);
    cNetObject* source = reinterpret_cast<cNetObject*>(objectOf(killer));
    cDamagedMessage hit(source, false, !mRemote, scaled);
    hit.send(&static_cast<cMsgQueue&>(*this));
    if (!(u8)result && mRadioVoice >= 0) {
        if (getMaterial()->getHealth() <= 0.0f) {
            sRadioId speaker;
            speaker.mValue = mId;
            radioQueueRandomLine(mRadioVoice, 3, speaker);
        } else if (healthBefore >= 50 && getHealthPercent() < 50) {
            sRadioId speaker;
            speaker.mValue = mId;
            radioQueueRandomLine(mRadioVoice, 6, speaker);
        } else if (attacker && attacker->isKindOf(&cProjectile::sClass)) {
            if (unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cNetObject*>(objectOf(killer)))) {
                sRadioId speaker;
                speaker.mValue = mId;
                radioQueueRandomLine(mRadioVoice, 5, speaker);
            } else {
                sRadioId speaker;
                speaker.mValue = mId;
                radioQueueRandomLine(mRadioVoice, 2, speaker);
            }
        }
    }
    if (health < 0.0f && mRecentHitTimer <= 0.0f &&
        (!attackerUnit || !unitArmiesAreEqualOrArmy5(reinterpret_cast<cOrderUnit*>(attackerUnit), reinterpret_cast<cOrderUnit*>(this), 1))) {
        mRecentHitTimer = 0.5f;
    }
    if (health < 0.0f) {
        *ratio = -health / (-health + getHealth());
    } else if (health > 0.0f) {
        *ratio = health / getHealth();
    }
    return result;
}

// the player's camera has no time left
static inline bool cameraTimeUp(const cCamera* camera) {
    return camera->mTransitionTime <= camera->mTransitionDuration;
}

// the unit takes no damage: its own flag, its army's, the cheat for its army, or its player's camera
// (out of time, or a protection time left)
extern "C" int unitIsInvulnerable(cUnit* unit) {
    if (unit->mInvulnerable) {
        return 1;
    }
    if (gArmyInvulnerable[unit->mOwnerArmy]) {
        return 1;
    }
    if (cCheatCodeReaderBase::sInstance->isArmyInvulnerable() && armyHasLocalPlayer(unit->mOwnerArmy)) {
        return 1;
    }
    if (!unit->mpPlayer) {
        return 0;
    }
    if (cCheatCodeReaderBase::sInstance->isPlayerInvulnerable()) {
        return 1;
    }
    if (unit->mpPlayer) {
        if (cameraTimeUp(reinterpret_cast<cPlayerControllerView*>(unit->mpPlayer)->mpCamera)) {
            return 1;
        }
        return controllerGetInvulnerableTime(unit->mpPlayer) > 0.0f;
    }
    return 0;
}

// b added to a's position
static inline void addPositionDown(sVector4* a, const sVector4* b) {
    psAddVec3ToPairsCz(a, b);
}

// this test's query (its last 0x10 bytes never touched here)
struct sUnitSegmentQuery : sSegmentQuery {
  u8 pad_20[0x10];
};

// slot 98, the segment hits the unit: through the collision tree with flag 0x1000, else its bounds (the hit taken
// to the model node's frame); the segment ends at the hit, which also goes to the out vector
bool cUnit::hitsSegment(const sSegment* __restrict segment, const void*, bool, sVector4* hit) {
    sUnitSegmentQuery query;
    query.mpSegment = segment;
    query.mHitCount = 0;
    query.mpNode = 0;
    query.mpParent = 0;
    if (!isDestroyed()) {
        if (mUnitFlags & 0x1000) {
            u16 kind;
            sContactNode* node = collisionShapeGetTree(reinterpret_cast<sCollisionShape*>(mpModel), &kind);
            if (!node) {
                node = reinterpret_cast<sContactNode*>(mpModel->mpNode);
            }
            treeWalk(reinterpret_cast<sTreeNode*>(node), (void (*)(sTreeNode*, sTreeNode*, void*))collisionSegmentWalkCallback, 0,
                     &query);
            if (query.mpNode) {
                const sVector4* point = &query.mPoint;
                psCopyVec4HiSplit(const_cast<sVector4*>(&segment->mEnd), point);
                if (hit) {
                    psCopyVec4HiSplit(hit, point);
                }
                return true;
            }
        } else {
            if (boundsIntersectSegment(reinterpret_cast<const sBounds*>(&mpModel->mpResource->mMin), segment,
                                       reinterpret_cast<const sMatrix*>(&mRight), &query.mPoint)) {
                sVector4* point = &query.mPoint;
                psXformDirInPlace(&query.mPoint, point, &mpModel->mpNode->mRight);
                addPositionDown(point, &mpModel->mpNode->mPosition);
                psCopyVec4HiSplit(const_cast<sVector4*>(&segment->mEnd), point);
                if (hit) {
                    psCopyVec4HiSplit(hit, point);
                }
                return true;
            }
        }
    }
    return false;
}

// slot 175
void cUnit::receiveImpulse(const sVector4*, f32, const sVector4*) {
}

// slot 177
void cUnit::avoidApproachingUnit(cUnit*) {
}

// the bottom action told to stop, the unit's link to it cleared
extern "C" void unitStopBottomAction(cUnit* unit) {
    if (unitQueryBottomAction(unit)) {
        cWaitOrderMessage event;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &event, getEventTypeId(gWaitOrderMessageTypeIdGuard, gWaitOrderMessageTypeId));
    }
    unit->mBottomActionTime = 0.0f;
}

// the larger of two values through the comparison's truth value
static inline f32 greaterOf(f32 a, f32 b) {
    bool more = a > b;
    return more ? a : b;
}

// the slope ahead of the player's view: the ground (and objects on it, not more than 1 above the start when the
// unit stands on one) at seven distances along the camera's level heading, the mean rise over the distance, as an angle
extern "C" f32 unitGetSlopeAhead(cUnit* unit) {
    f32 water = gWorld->mWaterLevel;
    f32 distances[7] = {1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f, 64.0f};
    int onObject = 0;
    cGroundProbe probe;
    cProbeHit terrain;
    f32 heights[7];
    cWorldObject* view = reinterpret_cast<cWorldObject*>(reinterpret_cast<cPlayerControllerView*>(unit->mpPlayer)->mpCamera->getBody());
    sVector4 heading;
    heading.x = view->mForward.x;
    heading.y = view->mForward.y;
    heading.z = view->mForward.z;
    heading.y = 0.0f;
    heading.w = 0.0f;
    f32 length = psSqrtNewton(psLengthSq3(&heading));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        heading.x *= scale;
        heading.y *= scale;
        heading.z *= scale;
    } else {
        heading.z = 0.0f;
        heading.y = 0.0f;
        heading.x = 0.0f;
    }
    psCopyVec4Pairs(probe.mStart, &unit->mPosition);
    f32 start = probe.trace(unit);
    f32 xz[2];
    xz[0] = unit->mPosition.x;
    xz[1] = unit->mPosition.z;
    worldProbeTerrainAt(gWorld, xz, &terrain);
    f32 ground = greaterOf(terrain.mPosition.y, -1.0f);
    if (start > 0.001f + ground) {
        onObject = 1;
    }
    f32 base = start;
    if (start < water) {
        base = water;
    }
    for (u32 i = 0; i < 7; i++) {
        sVector4 point = psAdd3(unit->mPosition, psScale4XyFirst(heading, distances[i]));
        psCopyVec4(&probe.mStart, &point);
        probe.mStart.y += 40.0f;
        probe.mStart.w = 0.0f;
        heights[i] = probe.trace(unit);
        xz[0] = heading.x * distances[i] + unit->mPosition.x;
        xz[1] = heading.z * distances[i] + unit->mPosition.z;
        worldProbeTerrainAt(gWorld, xz, &terrain);
        f32 height = greaterOf(terrain.mPosition.y, -1.0f);
        if (heights[i] > 0.001f + height && heights[i] > 1.0f + base) {
            heights[i] = height;
        }
        if (heights[i] < water) {
            heights[i] = water;
        }
    }
    f32 sum = 0.0f;
    f32 lowest = -1.0f;
    for (int i = 0; i < 7; i++) {
        f32 slope = (heights[i] - base) / distances[i];
        if (onObject) {
            if (slope < lowest) {
                sum += lowest;
            } else {
                sum += slope;
                if (slope > 0.0f) {
                    lowest = 0.0f;
                } else {
                    lowest = slope;
                }
            }
        } else {
            sum += slope;
        }
    }
    sum /= 7.0f;
    return 0.75f * (f32)atan(-sum);
}

// the player can aim at the unit: always with the flag (when asked), or with an alternate target range,
// or a weapon that needs no line (flag 0x200); else the line from the camera to the unit's aim point must be clear (of the
// world query and the terrain)
extern "C" int unitIsAimableByPlayer(cUnit* unit, cPlayerController* player, int checkFlag) {
    if (checkFlag && player->interaction().mbCanUseCursor) {
        return 1;
    }
    cUnit* local = reinterpret_cast<cUnit*>(player->mpOwnUnit);
    cWorldObject* camera = reinterpret_cast<cWorldObject*>(player->mpCamera);
    if (local && camera) {
        if (0.0f != unit->getInfo()->mAlternateTargetRange) {
            return 1;
        }
        if (unitCanFireSelectedWeapon(local) && (unitSelectWeapon(reinterpret_cast<cOrderUnit*>(local), 1)->mpInfo->mFlagsF4 & 0x200)) {
            return 1;
        }
        sSegment line;
        psCopyVec4Pairs(line.mStart, &reinterpret_cast<cWorldObject*>(camera->getBody())->mPosition);
        line.mStart.w = 0.0f;
        unit->getAimPoint(&line.mEnd, unitSelectWeapon(reinterpret_cast<cOrderUnit*>(local), 1), 0);
        cAimTargetSearch query;
        if (!worldQueryIsClearOrTargetHit(&query, line, reinterpret_cast<cOrderUnit*>(camera), reinterpret_cast<cOrderUnit*>(local),
                                          reinterpret_cast<cOrderUnit*>(unit),
                                          COL_SOLID | COL_BLOCKSPATHFINDING | COL_BACKGROUND | COL_INFANTRY | COL_AIRCRAFT | COL_VEHICLE)) {
            return 0;
        }
        cProbeHit hit;
        if (worldIntersectSegment(gWorld, &line, &hit)) {
            bool above = hit.mPosition.y > -1.0f;
            if (above) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

// scales xyz to length 1 (0 when shorter than 1e-6)
static inline void normalizeXyz(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// normalizeXyz for the aim scores and unitQueryCallback's cone test
static inline void normalizeOffset(sVector4& v) {
    normalizeXyz(v);
}

// the aim's angle score of the search's offset: 1 - the cosine to the aim direction (1e12 behind it), the cosine clamped
// to [0, 1] by two difference tests
static inline f32 aimAngleScore(cAimTargetSearch* search) {
    sVector4 offset = search->mOffsetToCandidate;
    normalizeXyz(offset);
    f32 cosine = dotXyz(&search->mAimDirection, &offset);
    if (cosine < 0.0f) {
        return 1e12f;
    }
    f32 zero = 0.0f;
    f32 d = 1.0f - cosine;
    if (d < 0.0f) {
        cosine = 1.0f;
    }
    d = cosine - zero;
    if (d < 0.0f) {
        cosine = zero;
    }
    return 1.0f - cosine;
}

// the kinds the player's aim prefers
static inline u32 aimPreferredKinds(cAimTargetSearch* search) {
    return controllerPortGetPreferredKinds(&search->mpPlayerController->port());
}

// the aim search's score of the unit by angle
f32 cUnit::aimScoreAngle(cAimTargetSearch* search) {
    return aimAngleScore(search);
}

// the angle score, five times for a unit of the kinds the player prefers
f32 cUnit::aimScoreAnglePreferred(cAimTargetSearch* search) {
    sVector4 offset = search->mOffsetToCandidate;
    normalizeOffset(offset);
    f32 cosine = psDot3(&search->mAimDirection, &offset);
    if (cosine < 0.0f) {
        return 1e12f;
    }
    f32 zero = 0.0f;
    cosine = clampInPlace(cosine, zero, 1.0f);
    f32 score = 1.0f - cosine;
    if (unitGetKindMask(this) & aimPreferredKinds(search)) {
        score *= 5.0f;
    }
    return score;
}

// the score by the distance from the viewer over the unit's targeting distance, five times for a preferred kind
f32 cUnit::aimScoreDistance(cAimTargetSearch* search) {
    cWorldObject* viewer = reinterpret_cast<cWorldObject*>(
        reinterpret_cast<cWorldObject*>(search->mpPrimaryTarget)->getBody());
    sVector4 offset = psSub3(mPosition, viewer->mPosition);
    f32 score = vecLength(&offset);
    score /= getInfo()->mTargetingDistance;
    if (unitGetKindMask(this) & aimPreferredKinds(search)) {
        score *= 5.0f;
    }
    return score;
}

// with the unit of the id (0 when there is none)
extern "C" int unitTransferPlayerById(cUnit* unit, cObjectId* id, int a, int b, int c) {
    if ((s32)id->mValue == gNoObject[0]) {
        return 0;
    }
    cObjectHeader* found = cReflectionManager::get().findObject(*id);
    cObject* object = found ? static_cast<cObject*>(found) : 0;
    if (!object || !object->isKindOf(&cUnit::sClass)) {
        return 0;
    }
    return unitTransferPlayer(unit, static_cast<cUnit*>(object), a, b, c);
}

// the object of a container id, or 0
static inline cObject* containerOf(cUnit* unit) {
    cObjectId id;
    id.mValue = unit->mContainerId;
    cObjectHeader* found = cReflectionManager::get().findObject(id);
    return found ? static_cast<cObject*>(found) : 0;
}

// the player commanding the unit moves to the other unit (a seat's unit goes to its container): the camera
// follows, both units are told, the interaction, heading, cursor, carriers and HUD follow; 0 when it may not
extern "C" int unitTransferPlayer(cUnit* unit, cUnit* other, int keepOrder, int mode, int flags) {
    if (!other) {
        return 0;
    }
    if (other->isKindOf(&cCapturePoint::sClass) && !capturePointHasActiveEnemyOccupant(static_cast<cCapturePoint*>(other))) {
        return 0;
    }
    if (unitFindFirstActionAnswer(other, 0, 0) == 0x12) {
        other = static_cast<cUnit*>(containerOf(other));
        if (!other) {
            return 0;
        }
    }
    if (other->mContainerId == unit->mId) {
        return 0;
    }
    if (other->getMoveController()) {
        other->getMoveController()->endOrder();
    }
    if (other->mFlags2E8 & 1) {
        other = static_cast<cUnit*>(containerOf(other));
    }
    if (unitCanTransferToArmy(other, reinterpret_cast<cPlayerController*>(unit->mpPlayer)->mArmy, 0)) {
        other->clearOrderPoint();
        cPlayerController* player = reinterpret_cast<cPlayerController*>(unit->mpPlayer);
        if (mode != 3) {
            controllerClearTransfer(player);
        }
        int bottom = unitQueryBottomAction(other);
        controlsSetTransferFlag(0);
        if (mode == 3) {
            keepOrder = 1;
        }
        cCamera* camera = reinterpret_cast<cCamera*>(reinterpret_cast<cPlayerController*>(unit->mpPlayer)->mpCamera);
        cameraSetTarget(camera, reinterpret_cast<cReflect*>(other), 1, flags);
        cameraStartStep(camera, 2.0f, other, 1);
        other->mbTransferAllowed = 0;
        cControlTransferMessage moved;
        moved.mpReleased = reinterpret_cast<cOrderUnit*>(unit);
        moved.mpUnit = reinterpret_cast<cOrderUnit*>(other);
        moved.mpController = player;
        moved.mMode = mode;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &moved, getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId));
        msgQueueDispatch(&static_cast<cMsgQueue&>(*other), &moved, getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId));
        if (!(flags & 0x10)) {
            hudPlayEventSound(&player->self200(), 8);
        }
        unitUpdatePlayerDistance(unit);
        unitUpdatePlayerDistance(other);
        if (unit->getMoveController()) {
            unit->getMoveController()->stop();
        }
        cPlayerController* local = unitFindLocalPlayer(other);
        if (bottom) {
            interactionForwardToBottomActions(&local->interaction(), reinterpret_cast<cOrderUnit*>(unit), reinterpret_cast<cOrderUnit*>(other), 1);
            if (!unit->isKindOf(&cBuildingImp::sClass)) {
                cObjectId id;
                id.mValue = unit->mId;
                interactionCallObjectById(&local->interaction(), &id, 0, 0);
            }
        } else {
            interactionForwardToBottomActions(&local->interaction(), reinterpret_cast<cOrderUnit*>(unit), reinterpret_cast<cOrderUnit*>(other), keepOrder);
        }
        if (other->isKindOf(&cCharacter::sClass)) {
            matrixLayOnSurface(&other->mRight, &gAxisY);
        } else {
            f32 z = reinterpret_cast<cWorldObject*>(other->getBody())->mForward.z;
            f32 heading = atan2(reinterpret_cast<cWorldObject*>(other->getBody())->mForward.x, z);
            other->mRotationAngles.y = heading;
            other->mAimAngles.y = heading;
            other->onPlayerEntered();
        }
        cPlayerController* viewer = unitFindLocalPlayer(other);
        if (viewer) {
            if (unitIsSelectedByLocalPlayer(other)) {
                reinterpret_cast<cUnitGroupSelector*>(viewer->mpCursorState)->setSelected(unit, true);
            }
            reinterpret_cast<cUnitGroupSelector*>(viewer->mpCursorState)->showCurrent();
        }
        viewer->mLastTransferTime = gGameTime;
        if (containerOf(other)) {
            static_cast<cUnitCarrier*>(containerOf(other))->updateLocalPlayerSeat();
        }
        if (containerOf(unit)) {
            static_cast<cUnitCarrier*>(containerOf(unit))->updateLocalPlayerSeat();
        }
        if (player->mpCamera) {
            reinterpret_cast<cCamera*>(player->mpCamera)->mFlags &= ~8;
        }
        if (player->mpHUD && gLevelSettings->mLevelType == 4) {
            hudSkipPromptSetShowCursor(player->mpHUD, 0);
        }
        return 1;
    }
    return 0;
}

// the empty test through an inline
static inline bool listIsEmpty(const cObjectPoolList& l) { return l.mpFirst == l.mpEnd; }

// the unit of the list nearest to the position that the army may take over (unitCanTransferToArmy)
extern "C" cUnit* unitFindNearestTransferable(sVector4* position, int army) {
    cNearestTransferableVisitor visitor(position, army);
    cListedObject* end;
    cListedObject* object;
    object = gUnitPoolList.mpFirst;
    end = gUnitPoolList.mpEnd;
    if (!listIsEmpty(gUnitPoolList)) {
        do {
            cListedObject* current = object;
            object = linkOf(object)->mNext->object();
            current->accept(&visitor);
        } while (object != end);
    }
    return visitor.mpNearest;
}

// the unit's player is told; 0 without a player
extern "C" int unitNotifyPlayer(cUnit* unit) {
    if (unit->mpPlayer) {
        controllerStartTransfer(unit->mpPlayer, 3);
        return 1;
    }
    return 0;
}

// a damage flash: its length (0.25 to 2 seconds) and strength by the damage against half the health, unless a
// longer one runs; the flash colour (250, 50, 50) mixed into the unit's colour
extern "C" void unitStartDamageFlash(cUnit* unit, f32 damage) {
    if (damage > 0.0f) {
        if (0.0f == unit->mDamageFlashLength) {
            unit->mDamageFlashEndColour.r = unit->mLightColour[0];
            unit->mDamageFlashEndColour.g = unit->mLightColour[1];
            unit->mDamageFlashEndColour.b = unit->mLightColour[2];
            unit->mDamageFlashEndColour.a = 0xFF;
        }
        f32 now;
        f32 strength = damage / (0.5f * (f32)unit->getMaxHealth());
        strength = clampInPlace(strength, 0.0f, 1.0f);
        f32 length = lerpf(0.25f, 2.0f, strength);
        now = gGameTime;
        if (now + length > unit->mDamageFlashStart + unit->mDamageFlashLength) {
            unit->mDamageFlashLength = length;
            unit->mDamageFlashStart = now;
            static sU8ColorInit sFlash(250, 50, 50, 0xFF);
            psLerpColour(&unit->mDamageFlashColour.r, &unit->mDamageFlashColour.b, &unit->mDamageFlashEndColour.r, &unit->mDamageFlashEndColour.b, &sFlash.r, &sFlash.b,
                         lerpf(0.25f, 1.0f, strength));
        }
    }
}

// the colour the unit is drawn with: the colour given (or its light colour), the running damage flash fading
// back from its colour
extern "C" void unitSetDrawColour(cUnit* unit, const u8* colour) {
    sU8Color flash;
    if (unit->mDamageFlashLength > 0.0f) {
        f32 now = gGameTime;
        if (now < unit->mDamageFlashStart + unit->mDamageFlashLength) {
            f32 t = (now - unit->mDamageFlashStart) / unit->mDamageFlashLength;
            psLerpColour(&flash.r, &flash.b, &unit->mDamageFlashColour.r, &unit->mDamageFlashColour.b, &unit->mDamageFlashEndColour.r, &unit->mDamageFlashEndColour.b,
                         clampInPlace(t, 0.0f, 1.0f));
            colour = &flash.r;
        } else {
            unit->mDamageFlashLength = 0.0f;
        }
    }
    if (colour) {
        gMaterialColour[0] = colour[0];
        gMaterialColour[1] = colour[1];
        gMaterialColour[2] = colour[2];
        gMaterialColour[3] = colour[3];
    } else {
        gMaterialColour[0] = unit->mLightColour[0];
        gMaterialColour[1] = unit->mLightColour[1];
        gMaterialColour[2] = unit->mLightColour[2];
        gMaterialColour[3] = unit->mLightColour[3];
    }
}

// the selected weapon's muzzle effect follows it
extern "C" void unitMoveMuzzleEffect(cUnit* unit) {
    cAttachedWeapon* weapon = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(unit), 1);
    if (weapon) {
        weaponMoveMuzzleEffect(reinterpret_cast<cWeapon*>(weapon));
    }
}

// the unit with the id comes under the player's controller (its container for a seat's unit), told by the
// control message (mode 7); 0 when the id names no unit
extern "C" cUnit* unitGivePlayerControl(int index, const cObjectId* id) {
    cObjectHeader* found = cReflectionManager::get().findObject(*id);
    cUnit* unit = found ? static_cast<cUnit*>(static_cast<cObject*>(found)) : 0;
    if (unit->isKindOf(&cUnit::sClass)) {
        cPlayerController* controller =
            reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : index]);
        if (unit->mFlags2E8 & 1) {
            unit = static_cast<cUnit*>(containerOf(unit));
        }
        if (unit->getSeats()) {
            unit->getSeats()->hasDriver();
        }
        unitBindController(unit, controller);
        cControlTransferMessage moved;
        moved.mpReleased = 0;
        moved.mpUnit = reinterpret_cast<cOrderUnit*>(unit);
        moved.mpController = controller;
        moved.mMode = 7;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &moved, getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId));
        return unit;
    }
    return 0;
}

// the controller commands the unit (its former unit let go)
extern "C" void unitBindController(cUnit* unit, cPlayerController* controller) {
    if (controller->mpOwnUnit) {
        unitReleaseController(reinterpret_cast<cUnit*>(controller->mpOwnUnit));
    }
    controllerSetOwnUnit(controller, unit);
    unit->mpPlayer = reinterpret_cast<sScriptPlayerController*>(controller);
}

// the unit's controller lets it go
extern "C" void unitReleaseController(cUnit* unit) {
    cPlayerController* controller = reinterpret_cast<cPlayerController*>(unit->mpPlayer);
    if (controller) {
        controller->mpOwnUnit = 0;
        unit->mpPlayer = 0;
    }
}

// the allegiance of the unit's army in the level, or 0
static inline cArmyAllegiance* allegianceOf(cLevelSettings* level, int army) {
    if (army >= 0 && army < 7) {
        return level->mAllegiance[army];
    }
    return 0;
}

// the mask of the unit's army (armyGetMask)
extern "C" u32 unitGetArmyMask(cUnit* unit) {
    cArmyAllegiance* allegiance = allegianceOf(gLevelSettings, unit->mOwnerArmy);
    if (allegiance) {
        return armyGetMask(allegiance->mArmy);
    }
    return 0;
}

// the allegiance's mask of the unit's army
extern "C" u32 unitGetAllegianceMask(cUnit* unit) {
    cArmyAllegiance* allegiance = allegianceOf(gLevelSettings, unit->mOwnerArmy);
    if (allegiance) {
        return allegiance->mMask;
    }
    return 0;
}

// the allegiance's third mask, with the army's mask when asked
extern "C" u32 unitGetAllegianceKinds(const cUnit* unit, int withArmy) {
    cArmyAllegiance* allegiance = allegianceOf(gLevelSettings, unit->mOwnerArmy);
    if (allegiance) {
        u32 kinds = withArmy ? unitGetArmyMask(const_cast<cUnit*>(unit)) : 0;
        return kinds | allegiance->mMask38;
    }
    return 0;
}

// slot 286, the model's joints placed again (slot 1) when flagged (mFlags 0x20000) or forced; the flag cleared
void cUnit::refreshModelPlacement(int force) {
    if ((mFlags & 0x20000) || force) {
        if (mpModel) {
            mpModel->placeJoints();
        }
        mFlags &= ~0x20000;
    }
}

// slot 217, the order link hands over and the muzzle effect follows the weapon
void cUnit::postPhysicsUpdate() {
    mOrderLink.handOver();
    if (objectIsLive(this)) {
        unitMoveMuzzleEffect(this);
    }
}

extern "C" void unitSetVelocity(cUnit* unit, const sVector4* velocity) {
    psCopyVec4(&unit->mVelocity, velocity);
}

extern "C" void unitSetRotationAngles(cUnit* unit, const sVector4* angles) {
    psCopyVec4(&unit->mRotationAngles, angles);
}

extern "C" void unitSetAngularVelocity(cUnit* unit, const sVector4* velocity) {
    psCopyVec4(&unit->mAngularVelocity, velocity);
}

extern "C" void unitSetAcceleration(cUnit* unit, const sVector4* point) {
    psCopyVec4(&unit->mAcceleration, point);
}

// the unit needs the pickup more than the other unit does
extern "C" int unitNeedsPickupMore(cUnit* unit, cPickup* pickup, cUnit* other) {
    u32 need = unitPickupNeed(unit, pickup);
    return need > (u32)unitPickupNeed(other, pickup);
}

// how much the unit needs the pickup: the health it lacks (100 - percent) when it is live, started and takes the
// pickup's type (slot 243); 0 otherwise
extern "C" int unitPickupNeed(cUnit* unit, cPickup* pickup) {
    if (objectIsLive(unit) && unit->State) {
        int type = pickup->mpBase->mType;
        if (type == unit->getPickupType()) {
            return 100 - unit->getHealthPercent();
        }
    }
    return 0;
}

// the unit may take the pickup: its type, not above half health unless the pickup's half would fit, and against
// the unit its army signed up (not the local player's: the one in range that needs it more)
// half the pickup's amount fits under the unit's maximum health; an inline with branch returns, so a refusal joins the
// type test's `return 0` (a bool expression is materialized, mfcr)
static inline bool unitHalfPickupFits(cUnit* unit, cPickup* pickup) {
    s32 amount = pickup->mpBase->mData;
    f32 maximum = (f32)unit->getMaxHealth();
    f32 health = unit->getHealth();
    if (health + (f32)(amount / 2) < maximum) {
        return true;
    }
    return false;
}

extern "C" int unitCanTakePickup(cUnit* unit, cPickup* pickup) {
    int type = unit->getPickupType();
    if (type != -1 && type == pickup->mpBase->mType
        && (unit->getHealthPercent() <= 50 || unitHalfPickupFits(unit, pickup))) {
        int result;
        cUnit* signedUp = reinterpret_cast<cUnit*>(pickup->mpSignedUp[unit->mOwnerArmy]);
        if (signedUp && signedUp != unit) {
            if (unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cNetObject*>(signedUp))) {
                result = 0;
            } else {
                result = 0;
                if (unit->isWithinPickupRange(pickup) && unitNeedsPickupMore(unit, pickup, signedUp)) {
                    result = 1;
                }
            }
            return result;
        }
        return unit->isWithinPickupRange(pickup);
    }
    return 0;
}

// slot 242, the object is within the type data's pickup range
bool cUnit::isWithinPickupRange(cWorldObject* other) {
    f32 range = getInfo()->mConsiderPickupRange;
    sVector4 offset = psSub3(mPosition, other->mPosition);
    return psLengthSq3(&offset) <= range * range;
}

// the callback of slot 252's world query (sUnitScanQuery): a unit in range (the inner range, or the outer one within
// the query's cone, any angle for air units) goes to list A (its kind in the army's allegiance mask) or B (the allegiance's
// kinds), another object of the query's shape flags to list D; any object of the unit's slot 179 shape flags to list C
extern "C" bool unitQueryCallback(f32* entry, sUnitScanQuery* query, f32 distanceSq) {
    cAnimatedModel* model = reinterpret_cast<cAnimatedModel*>(reinterpret_cast<u8*>(entry) - 0x50);
    u32 shapeFlags = model->mShapeFlags;
    if (model) {
        cUnit* unit = query->mpUnit;
        cUnit* other;
        cUnit* found;
        found = 0;
        other = static_cast<cUnit*>(model->mpOwner);
        if (unit == other) {
            return true;
        }
        if (other->isKindOf(&cUnit::sClass)) {
            found = other;
            if (!unitNoticeInvisUnit(unit, other, distanceSq)) {
                return true;
            }
            if (!objectIsLive(other) || !other->State) {
                return true;
            }
        }
        int inRange = 0;
        if (distanceSq < query->mHearingRange * query->mHearingRange) {
            inRange = 1;
        }
        if (!inRange && distanceSq < query->mSightRange * query->mSightRange) {
            if (query->mSightCone >= 3.1415927f || query->mbIgnoreCone || other->isKindOf(&cAirVehicle::sClass)) {
                inRange = 1;
            } else {
                sVector4 direction = psSub3(other->mPosition, unit->mPosition);
                normalizeOffset(direction);
                if ((f32)acos(psDot3(&direction, &query->mFacing)) < query->mSightCone) {
                    inRange = 1;
                }
            }
        }
        if (inRange) {
            if (found && !other->isKindOf(&cCapturePoint::sClass)) {
                if (query->mpListA && (unitGetKindMask(found) & unitGetAllegianceMask(unit))) {
                    if (query->mCountA < query->mCapacityA) {
                        query->mpListA[query->mCountA] = found;
                        query->mCountA++;
                    }
                } else if (query->mpListB && (unitGetKindMask(found) & unitGetAllegianceKinds(unit, 1))) {
                    if (query->mCountB < query->mCapacityB) {
                        query->mpListB[query->mCountB] = found;
                        query->mCountB++;
                    }
                }
            } else if ((shapeFlags & query->mFlags) && query->mCountD < query->mCapacityD && query->mFlags) {
                query->mpListD[query->mCountD] = other;
                query->mCountD++;
            }
            if ((shapeFlags & unit->getTouchShapeMask()) && query->mpListC && query->mCountC < query->mCapacityC) {
                query->mpListC[query->mCountC] = other;
                query->mCountC++;
            }
        }
    }
    return true;
}

// x raised to lo through a conditional assignment
static inline f32 maxIf(f32 x, f32 lo) {
    f32 d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// the unit query's lists are filled: the cylinder of the query's position with the larger of its two radii, the
// kinds of the flags and of the lists asked for (hostile, friendly); the query time is stored
void cUnit::scanForUnits(sUnitScanQuery* query) {
    sAreaCylinder cylinder;
    sVector4Ret direction = getFacing();
    psCopyVec4(&query->mFacing, reinterpret_cast<sVector4*>(&direction));
    query->mCountA = 0;
    query->mCountB = 0;
    query->mCountC = 0;
    query->mCountD = 0;
    mpNearestHostile = 0;
    mNearestHostileDistSq = 0.0f;
    u32 mask = query->mFlags;
    if (query->mCapacityA) {
        mask |= unitGetAllegianceMask(this);
    }
    if (query->mCapacityB) {
        mask |= unitGetAllegianceKinds(this, 1);
    }
    psCopyVec4Pairs(*reinterpret_cast<sVector4*>(&cylinder.mCentre), &query->mPosition);
    cylinder.mBottom = 0.0f;
    cylinder.mHeight = 65536.0f;
    cylinder.mRadius = maxIf(query->mSightRange, query->mHearingRange);
    worldQueryCylinder(gWorld, &cylinder, mask, reinterpret_cast<bool (*)(sVector4*, void*)>(unitQueryCallback), query, 3);
    mLastDetectTime = gGameTime;
}

// the current action of the unit's brain
void* cUnit::getOwner() {
    return reinterpret_cast<cUnitBrain*>(mpBrain)->mActions.mpCurrent;
}

// the selected weapon turns toward the target; 0 without a weapon
int cUnit::turnWeaponToTarget(cWorldObject* target) {
    cAttachedWeapon* weapon = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1);
    if (weapon) {
        return weaponTurnTowardTarget(reinterpret_cast<cWeapon*>(weapon), reinterpret_cast<cReflect*>(target));
    }
    return 0;
}

// the event of's command 0: sent on when this machine has authority, then
bool cUnit::onSpawn(cSpawnMessage* msg) {
    if (gGame.mIsNetworkGame && !mRemote) {
        gGame.mpSession->mpMessages->sendUnitSpawnEvent(reinterpret_cast<cNetObject*>(this));
    }
    unitActivateUnlessStarted(this);
    return true;
}

// the unit is deactivated with the event's byte; with authority the byte is sent on and resent later
// from a time staggered by the object id
bool cUnit::onDespawn(cDespawnMessage* msg) {
    if (gGame.mIsNetworkGame && !mRemote) {
        gGame.mpSession->mpMessages->sendUnitDeactivate(reinterpret_cast<cNetObject*>(this), msg->mbKeepOnMap);
        f32 now = gGameTime;
        f32 delay = 0.1875f * (f32)(mObjectId & 0xF);
        mDespawnResendCount = 0;
        mNextDespawnResendTime = delay + now;
    }
    unitDeactivate(this);
    mbKeepOnMap = msg->mbKeepOnMap;
    return true;
}

// the byte of is sent again every 3 seconds, at most 10 times
extern "C" void unitResendDeactivate(cUnit* unit) {
    if (gGame.mIsNetworkGame && !unit->mRemote && unit->mDespawnResendCount < 10) {
        f32 now = gGameTime;
        if (now > unit->mNextDespawnResendTime) {
            gGame.mpSession->mpMessages->sendUnitDeactivate(reinterpret_cast<cNetObject*>(unit), unit->mbKeepOnMap);
            unit->mDespawnResendCount++;
            unit->mNextDespawnResendTime = 3.0f + now;
        }
    }
}

// the attack style (0 or 1; SetUnitAI)
bool cUnit::onAIAttackStyle(cAIAttackStyleMessage* msg) {
    s32 style = msg->mValue;
    if (style >= 0 && style <= 1) {
        mAttackStyle = style;
    }
    return true;
}

// the move style (0 or 1)
bool cUnit::onAIMoveStyle(cAIMoveStyleMessage* msg) {
    s32 style = msg->mValue;
    if (style >= 0 && style <= 1) {
        mMoveStyle = style;
    }
    return true;
}

// slot 201 with 0x11 when the message's army is hostile to the unit's
bool cUnit::onCapturePointTaken(cCapturePointTakenMessage* __restrict msg) {
    if (armyIsHostile(mOwnerArmy, msg->mArmy)) {
        queueVoice(0x11);
    }
    return true;
}

// the damage of the network message (its amount as an s16, the attacker by its object id) and the health
// change effect at the model's middle, as starts it; nothing while the player's protection time runs
bool cUnit::onNetDamage(cNetDamageMessage* __restrict msg) {
    if (mpPlayer && controllerGetInvulnerableTime(mpPlayer) > 0.0f) {
        return true;
    }
    s16 amount = (s16)msg->mDamage;
    reduceHealth(amount, reinterpret_cast<cUnit*>(gGame.mpSession->mpMessages->getObject(msg->mAttackerId)));
    sVector4 matrix[4];
    matrix[0] = mRight;
    matrix[1] = mUp;
    matrix[2] = mForward;
    matrix[3] = mPosition;
    sVector4 offset = gOrigin;
    if (mpModel && mpModel->mpResource) {
        cNodeHierarchy* resource = mpModel->mpResource;
        offset.y = (resource->mMax.y - resource->mMin.y) / 2.0f;
        psXformDirWAfterHigh(&offset, &offset, matrix);
    }
    f32 fraction = -((f32)amount / (f32)static_cast<sProbeMaterial&>(static_cast<cDestroyableMaterial&>(*this)).getMaxHealth());
    if (isKindOf(&cCharacter::sClass)) {
        if (isOutOfAir()) {
            psAddVec3To(&matrix[3], &offset);
            healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 1, 0);
        } else if (getMoveController()->isSwimming()) {
            healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 0, 0);
        } else {
            psAddVec3To(&matrix[3], &offset);
            healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 0, unitFindCoverAgainst(this, 0) != 0);
        }
    } else {
        psAddVec3To(&matrix[3], &offset);
        healthChangeStartEffect(&static_cast<cDestroyableMaterial&>(*this), fraction, matrix, 0, 0);
    }
    return true;
}

// a remote unit fires the weapon the message names, with its direction, muzzle, scale and aim
bool cUnit::onNetProjectileShot(const cNetProjectileShotMessage* msg) {
    if (mRemote && objectIsLive(this) && !isDestroyed() && !isDying()) {
        u32 targetId = gNoObject[0];
        if (msg->mTargetObjectId != 0xFF) {
            cNetObject* object = gGame.mpSession->mpMessages->getObject(msg->mTargetObjectId);
            if (object) {
                targetId = object->mId;
            }
        }
        cWeapon* weapon = 0;
        if (msg->mSeat == 0xFF) {
            weapon = reinterpret_cast<cWeapon*>(unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1));
        } else if (msg->mSeat < 10) {
            cSeatList* seats = getSeats();
            if (seats) {
                weapon = seats->getSeat(msg->mSeat)->mpData;
            }
        }
        if (weapon) {
            cShotPower scale;
            scale.mChargeScale = msg->mChargeScale;
            scale.mDamageFactor = msg->mDamageFactor;
            scale.mPowerLimit = msg->mPowerLimit;
            cObjectId target;
            target.mValue = targetId;
            weaponFireFromMuzzle(weapon, target, reinterpret_cast<const sVector4*>(&msg->mVelocityX), msg->mMuzzle, reinterpret_cast<const sVector3*>(&scale), msg->mbHasLaunchPosition,
                                 reinterpret_cast<const sVector4&>(msg->mLaunchPosition), 0.0f, 0.0f);
        }
    }
    return true;
}

// a remote unit fires the weapon the message names, with no direction or aim and the message's scatter
bool cUnit::onNetScatterShot(cNetScatterShotMessage* __restrict msg) {
    if (mRemote && objectIsLive(this) && !isDestroyed() && !isDying()) {
        u32 targetId = gNoObject[0];
        if (msg->mTargetObjectId != 0xFF) {
            cNetObject* object = gGame.mpSession->mpMessages->getObject(msg->mTargetObjectId);
            if (object) {
                targetId = object->mId;
            }
        }
        cWeapon* weapon = 0;
        if (msg->mSeat == 0xFF) {
            weapon = reinterpret_cast<cWeapon*>(unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1));
        } else if (msg->mSeat < 10) {
            cSeatList* seats = getSeats();
            if (seats) {
                weapon = seats->getSeat(msg->mSeat)->mpData;
            }
        }
        if (weapon) {
            sVector4 direction(0.0f, 0.0f, 0.0f, 0.0f);
            cShotPower scale;
            cObjectId target;
            target.mValue = targetId;
            weaponFireFromMuzzle(weapon, target, &direction, msg->mMuzzle, reinterpret_cast<const sVector3*>(&scale), 0, gOrigin, msg->mScatterX, msg->mScatterY);
        }
    }
    return true;
}

// the unit's frame: the co-op marker, the spawn effect follows it, the protection blink (or the fade back in),
// the network state, the order link, the timers and tables, the actions, the weapons and the periodic detection
extern "C" void unitUpdate(cUnit* unit) {
    if (unit->mDrawFlags & 0x1000) {
        if (!objectIsLive(unit) || !unit->State) {
            gCoopMarkers.clearForUnit(reinterpret_cast<cNetObject*>(unit));
        }
        if (unit->mpPlayer) {
            gCoopMarkers.setVisibleForUnit(reinterpret_cast<cNetObject*>(unit), 0);
        }
    }
    if (!unit->State) {
        return;
    }
    if (unit->getInfo()->mSpawningEffect && unit->mSpawnEffectHandle.isActive()) {
        unit->mSpawnEffectHandle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&unit->mRight));
    }
    if (objectIsLive(unit)) {
        f32 protection = unit->mpPlayer ? controllerGetInvulnerableTime(unit->mpPlayer) : 0.0f;
        if (protection) {
            f32 left;
            if (cameraTimeUp(reinterpret_cast<cPlayerControllerView*>(unit->mpPlayer)->mpCamera)) {
                controllerStartInvulnerable(unit->mpPlayer);
                left = 0.0f;
            } else {
                left = gLevelSettings->mTransferInvulnerableTime - protection;
            }
            unit->mAlpha = (s32)(2.0f * (left * left)) & 1 ? 255.0f : 128.0f;
        } else if (unit->mAlpha < 255.0f) {
            f32 step = gFrameTime;
            f32 alpha = 255.0f * step / 2.0f + unit->mAlpha;
            unit->mAlpha = 0.025f * alpha + alpha;
        }
        unit->mAlpha = clampInPlace(unit->mAlpha, 0.0f, 255.0f);
    }
    if (gGame.mIsNetworkGame && !unit->mRemote && unit->mpNetSender) {
        stateSendOnTimer(unit->mpNetSender, 0);
    }
    unit->mOrderLink.update();
    f32 frame = gFrameTime;
    unit->mRecentHitTimer = atLeastT(unit->mRecentHitTimer - frame, 0.0f);
    if (objectIsLive(unit)) {
        int seated = 0;
        if (unit->isKindOf(&cCharacter::sClass) || (unit->getSeats() && unit->getSeats()->isDriverSeatOccupied())) {
            seated = 1;
        }
        if (unit->getPrimaryWeapon()) {
            reinterpret_cast<cWeapon*>(unit->getPrimaryWeapon())->update(seated);
        }
        if (unit->mpPlayerWeapon) {
            reinterpret_cast<cWeapon*>(unit->mpPlayerWeapon)->update(seated);
        }
        timedUnitTableRemoveExpired(&unit->mAttackers, 0);
        timedUnitTableRemoveExpired(&unit->mTargetedUnits, 1);
    }
    unit->updateController();
    unitUpdateActions(reinterpret_cast<cUnitBrain*>(unit->mpBrain));
    unitUpdateScript(unit);
    if (objectIsLive(unit)) {
        unitTakeDamageZoneDamage(unit);
        unitUpdatePlayerDistance(unit);
        bool sensed = unit->getNavigationController() != 0;
        if (sensed) {
            unitCheckPathPosition(unit);
        }
        if (unit->mpPlayer && unitHasBuildingGroupType(unit)) {
            controllerForceLookModifier(unit->mpPlayer);
        }
        if (unit->getInfo()->mDetectInvisType) {
            f32 now = gGameTime;
            f32 last = unit->mLastDetectTime;
            if (now > last + unit->getRetargetTime()) {
                unitDetectInvisUnits(unit);
                unit->mLastDetectTime = now;
            }
        }
    }
    if (!objectIsLive(unit) && unit->mRevivable) {
        unitTryRevive(unit);
    }
}

// whether the unit has a script thread
static inline bool unitHasScript(const cUnit* unit) {
    return unit->mpScript != 0;
}

// the unit's script runs where the unit is not remote: while it is in the world (dead too with
// mTickScriptWhenDead), else only with mTickScriptWhenDespawned
extern "C" void unitUpdateScript(cUnit* unit) {
    if (unitHasScript(unit) && (!gGame.mIsNetworkGame || !unit->mRemote)) {
        if (unit->State) {
            if (unit->mTickScriptWhenDead || objectIsLive(unit)) {
                unit->mpScript->update(reinterpret_cast<const sScriptTick*>(unit));
            }
        } else if (unit->mTickScriptWhenDespawned) {
            unit->mpScript->update(reinterpret_cast<const sScriptTick*>(unit));
        }
    }
}

// how the two units' order lists relate: 2 when the unit follows the list the other leads, 1 when the other
// follows the unit's, 3 when both follow one list and both say so (slot 269), else 0
extern "C" int unitGetOrderRelation(const cUnit* unit, const cUnit* other) {
    cFollowerList* follows = unit->mOrderLink.mpFollowing;
    cFollowerList* leads = unit->mOrderLink.mpFollowers;
    cFollowerList* otherFollows = other->mOrderLink.mpFollowing;
    cFollowerList* otherLeads = other->mOrderLink.mpFollowers;
    if (follows && follows == otherLeads) {
        return 2;
    }
    if (otherFollows && otherFollows == leads) {
        return 1;
    }
    if (follows && follows == otherFollows) {
        if (const_cast<cUnit*>(unit)->isMovingInFormation() && const_cast<cUnit*>(other)->isMovingInFormation()) {
            return 3;
        }
        return 0;
    }
    return 0;
}

// the commanding player's when the local player commands the unit
void cUnit::updateController() {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cNetObject*>(this))) {
        controllerUpdate(mpPlayer);
    }
}

// the unit is the one the local player's cursor has selected
extern "C" int unitIsSelectedByLocalPlayer(cUnit* unit) {
    cPlayerController* player = unitFindLocalPlayer(unit);
    if (player) {
        s32 id = unit->mId;
        s32 selected = reinterpret_cast<cUnitGroupSelector*>(player->mpCursorState)->getSelectedId().mValue;
        if (selected == id) {
            return 1;
        }
    }
    return 0;
}

void cUnit::queueVoice(int) {
}

// slot 201 with the code for the kind (0-24) of another unit; nothing for 25 and above
extern "C" void unitQueueVoiceForThreatKind(cUnit* unit, u32 kind) {
    switch (kind) {
    case 0:
    case 2:
    case 4:
        unit->queueVoice(0xB);
        break;
    case 1:
        unit->queueVoice(0x26);
        break;
    case 3:
        unit->queueVoice(0x27);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 16:
    case 17:
        unit->queueVoice(0xA);
        break;
    case 18:
    case 19:
    case 20:
    case 23:
    case 24:
        unit->queueVoice(9);
        break;
    case 21:
        unit->queueVoice(0x29);
        break;
    case 22:
        unit->queueVoice(0x28);
        break;
    case 5:
    case 6:
    case 7:
    case 9:
    case 15:
        unit->queueVoice(0x25);
        break;
    case 8:
        unit->queueVoice(0x24);
        break;
    case 25:
        break;
    }
}

// the matrix of the unit's player's camera, when the unit has a player
extern "C" void unitCopyPlayerCameraMatrix(cUnit* unit, sVector4* matrix) {
    if (unit->mpPlayer) {
        cCamera* camera = reinterpret_cast<cPlayerControllerView*>(unit->mpPlayer)->mpCamera;
        psCopyMtx44(matrix, &camera->mRight);
    }
}

// the weapon without a target: the player's second weapon, else the unit's own (slot 212)
static inline cAttachedWeapon* defaultWeapon(cUnit* unit) {
    if (unit->mpPlayerWeapon && unit->mpPlayer) {
        return reinterpret_cast<cAttachedWeapon*>(unit->mpPlayerWeapon);
    }
    if (unit->getPrimaryWeapon()) {
        return unit->getPrimaryWeapon();
    }
    return 0;
}

// the player has locked on to a target
static inline bool hasLockedTarget(const cPlayerControllerView* player) {
    bool locked = false;
    if (player->mAimTimerTarget && player->mActive) {
        locked = true;
    }
    return locked;
}

// the unit's weapon (with the flag, the one for its player's locked target)
extern "C" cAttachedWeapon* unitSelectWeapon(const cOrderUnit* entity, int flag) {
    cUnit* target;
    cUnit* unit = reinterpret_cast<cUnit*>(const_cast<cOrderUnit*>(entity));
    cPlayerControllerView* player = reinterpret_cast<cPlayerControllerView*>(unit->mpPlayer);
    if (player && flag && hasLockedTarget(player)) {
        target = reinterpret_cast<cUnit*>(player->mAimTimerTarget);
        if (target && unitIsHostileTo(target, unit)) {
            // the table chooses against a level-3 air vehicle seen from a unit of group 0, or a group 8 target of a group 7 unit
            if ((unit->getGroupType() == 0 && target->isKindOf(&cAirVehicle::sClass) &&
                 static_cast<cAirVehicle*>(target)->cAirVehicleController::mFlightState == 3) ||
                (unit->getGroupType() == 7 && target->getGroupType() == 8)) {
                return weaponTableSelectWeaponForTarget(unitGetWeapons(unit), reinterpret_cast<cReflect*>(target));
            }
        }
    }
    return defaultWeapon(unit);
}

// the unit's weapon for the target (with the flag)
extern "C" cAttachedWeapon* unitSelectWeaponForTarget(cUnit* unit, int flag, cUnit* target) {
    if (flag && target && unitIsHostileTo(target, unit)) {
        if ((unit->getGroupType() == 0 && target->isKindOf(&cAirVehicle::sClass) &&
             static_cast<cAirVehicle*>(target)->cAirVehicleController::mFlightState == 3) ||
            (unit->getGroupType() == 7 && target->getGroupType() == 8)) {
            return weaponTableSelectWeaponForTarget(unitGetWeapons(unit), reinterpret_cast<cReflect*>(target));
        }
    }
    return defaultWeapon(unit);
}

// a weapon of the unit is effective against the target
extern "C" int unitHasWeaponEffectiveAgainst(cUnit* unit, void* target) {
    return weaponsAreEffectiveAgainst(unitGetWeapons(unit), target);
}

// the owner may take the unit as its target: it is in the world and not of type 1, a character without
// mbPOW or a unit whose seat list says so (isManned); a unit not played on this machine also needs the target's group
// among its kinds, unless the flag is set; with the flag the current target always is
extern "C" int unitIsTargetableBy(cUnit* target, int flag, cUnit* owner, cUnit* current) {
    if (objectIsLive(target) && (target->mFlags2E8 & 3) != 1) {
        if (flag && current == target) {
            return 1;
        }
        if ((target->isKindOf(&cCharacter::sClass) && !target->mbPOW) ||
            (target->getSeats() && target->getSeats()->isManned() && !target->mbPOW)) {
            if (unitHasLocalPlayer(owner) && !owner->mpPlayer) {
                u8 kinds = owner->getInfo()->mFreeAttackFlags;
                if (flag || (kinds & target->getTargetClassMask())) {
                    return 1;
                }
            } else {
                return 1;
            }
        }
    }
    return 0;
}

// the selected weapon may fire (0 without a weapon)
extern "C" int unitCanFireSelectedWeapon(cUnit* unit) {
    cAttachedWeapon* weapon = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(unit), 1);
    if (weapon == 0) {
        return 0;
    } else {
        return weapon->mbFiringBlocked == 0;
    }
}

extern "C" int unitIsCharacterWithMeleeWeapon(cUnit* unit) {
    if (unit->isKindOf(&cCharacter::sClass)) {
        cCharacterBase* data = reinterpret_cast<cCharacterBase*>(static_cast<cCharacter*>(unit)->getTypeData());
        if (data->mPlayerMeleeWeapon || data->mMeleeWeapon) {
            return 1;
        }
    }
    return 0;
}

// the target of the unit's current action, or 0
extern "C" const sTargetRef* unitGetCurrentActionTarget(cUnit* unit) {
    cOrder* current = unitGetActions(unit)->mpCurrent;
    return current ? &current->mTarget : 0;
}

// a new action of the kind at the object (cAttackOrder)
cOrder* cUnit::createAttackOrder(cReflect* object, int kind, const sVector4* position) {
    return new cAttackOrder(reinterpret_cast<cOrderUnit*>(this), kind, object, position);
}

// the first answer of the unit's action stack (13 while the unit is not active)
extern "C" int unitFindFirstActionAnswer(cUnit* unit, cReflect** target, s8 fromBottom) {
    if (unitIsActive(unit)) {
        return actionStackFindFirstAnswer(unitGetActionStack(unit), target, fromBottom != 0);
    }
    return 13;
}

// the square of the distance to the local player's own unit (0 for that unit)
extern "C" void unitUpdatePlayerDistance(cUnit* unit) {
    cPlayerController* player = unitFindLocalPlayer(unit);
    if (player) {
        cUnit* own = reinterpret_cast<cUnit*>(player->mpOwnUnit);
        if (own) {
            if (own == unit) {
                unit->mPlayerDistanceSq = 0.0f;
            } else {
                sVector4 offset = psSub3(own->mPosition, unit->mPosition);
                unit->mPlayerDistanceSq = psLengthSq3(&offset);
            }
        }
    }
}

// the type's idle turn probability (0 for an instance with flag 1 or 2)
extern "C" u8 unitGetIdleTurnProbability(cUnit* unit) {
    u32 flags = unit->mUnitInstanceFlags;
    if ((flags & 1) || (flags & 2)) {
        return 0;
    }
    return unit->getInfo()->mIdleTurnProbabilityPcent;
}

// the unit becomes active (registered, in the page list) or inactive; with the flag its weapons may fire or
// not, and with the second flag mbPOW follows
extern "C" void unitSetActive(cUnit* unit, int active, int weapons, int marker) {
    if (active) {
        if (!unitIsActive(unit)) {
            if (unit->mDontRegisterBirth) {
                gMissionData->add(reinterpret_cast<cNetObject*>(unit));
                unit->mDontRegisterBirth = 0;
            }
            unit->mUnitInstanceFlags &= ~4;
            if (unitIsCommandable(unit)) {
                gGame.mpPageManager->addItem(reinterpret_cast<cPageItem*>(unit));
            }
        }
        if (weapons) {
            if (unitGetWeapons(unit)) {
                weaponTableAllowAllFiring(unitGetWeapons(unit));
            }
            if (marker) {
                unit->mbPOW = 0;
            }
        }
    } else {
        if (unitIsActive(unit)) {
            unit->mUnitInstanceFlags |= 4;
            if (unitIsCommandable(unit)) {
                gGame.mpPageManager->removeItem(reinterpret_cast<cPageItem*>(unit));
            }
        }
        if (weapons) {
            if (unitGetWeapons(unit)) {
                weaponTableBlockAllFiring(unitGetWeapons(unit));
            }
            if (marker) {
                unit->mbPOW = 1;
            }
        }
    }
}

extern "C" int unitIsActive(cUnit* unit) {
    return !(unit->mUnitInstanceFlags & 4);
}

extern "C" int unitIsCommandable(cUnit* unit) {
    return !(unit->mUnitInstanceFlags & 0x10);
}

extern "C" int unitHasBuildingGroupType(cUnit* unit) {
    return unit->getGroupType() == 0x19;
}

// 1 unless the unit is active (or mbOutOfBoundsReturning), the local player has it and the instance flag 0x20 is clear
extern "C" int unitIgnoresBounds(cUnit* unit) {
    int result = 0;
    if ((!unitIsActive(unit) && !unit->mbOutOfBoundsReturning) || !unitHasLocalPlayer(unit) || (unit->mUnitInstanceFlags & 0x20)) {
        result = 1;
    }
    return result;
}

// the state of the current action (0 without one)
int cUnit::getActionState() {
    cOrder* current = unitGetActionStack(this)->mpCurrent;
    if (current) {
        return current->getOrderType();
    }
    return 0;
}

// the state of the bottom action (0 without one)
int cUnit::getPrimaryActionState() {
    cOrder* bottom = actionStackGetBottomAction(unitGetActionStack(this));
    if (bottom) {
        return bottom->getOrderType();
    }
    return 0;
}

// the first damage zone the unit is in (by its type flags) damages it for this frame
extern "C" void unitTakeDamageZoneDamage(cUnit* unit) {
    u32 damaged;
    for (cZonePoolEntry* item = (cZonePoolEntry*)gDamageZonePoolList.mRing.mpBegin; item != (cZonePoolEntry*)gDamageZonePoolList.mRing.mpEnd;
         item = (cZonePoolEntry*)(sPoolRing::nodeOf(item)->mpNext + 1)) {
        cDamageZone* zone = static_cast<cDamageZone*>(item->mpObject);
        damaged = zone->mUnitsDamagedFlags;
        u32 flags = unit->getTypeFlags();
        if ((flags & damaged) && zoneContainsPoint(zone, &unit->mPosition, 0.0f)) {
            f32 frame = gFrameTime;
            f32 rate = zone->mDamagePerSecond;
            unit->takeDamage(rate * frame, 0, 99, 0, 0);
            return;
        }
    }
}

// the unit is of group 2, 15, 25 or 9
extern "C" int unitIsCarrierGroup(cUnit* unit) {
    if (unit->getGroupType() == 2 || unit->getGroupType() == 0xF || unit->getGroupType() == 0x19 ||
        unit->getGroupType() == 9) {
        return 1;
    }
    return 0;
}

// the unit stands on the ground below it (a platform once with mPlaceOnPlatform, the flag cleared when asked): the
// spawn matrix becomes its placement, the object flag 0x40000 is set and the unit is told
extern "C" void unitPlaceOnGround(cUnit* unit, int once) {
    f32 height;
    if (unit->mPlaceOnPlatform == 1) {
        cGroundProbe probe;
        probe.mScale = 50.0f;
        height = unit->traceGround(&probe);
        if (once) {
            unit->mPlaceOnPlatform = 0;
        }
    } else {
        height = objectProbeGroundHeight(unit);
    }
    if (height > 0.0f) {
        unit->mPosition.y = height + unit->mLockY;
        psCopyMtx44(&unit->spawnMatrix, &unit->mRight);
    }
    unit->mFlags |= 0x40000;
    cPlacedOnGroundMessage placed;
    msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &placed, getMsgTypeId(gPlacedOnGroundMessageTypeIdGuard, gPlacedOnGroundMessageTypeId));
}

// the point is moved to the ground below it (the hit, if it lies above the ground and not 3 above the point),
// then by the selected weapon's node height over the unit; 0 without a weapon node
int cUnit::adjustAimPoint(sVector4* aim) {
    cGroundProbe probe;
    cAttachedWeapon* weapon = unitSelectWeapon(reinterpret_cast<cOrderUnit*>(this), 1);
    if (weapon && weapon->mpNode) {
        psCopyVec4Pairs(probe.mStart, aim);
        probe.trace(0);
        if (probe.mStart.y > 0.0f) {
            if (probe.mStart.y > 3.0f + aim->y && probe.mHit.mPosition.y > 0.0f) {
                psCopyVec4(aim, &probe.mHit.mPosition);
            } else {
                psCopyVec4(aim, &probe.mStart);
            }
            aim->y += weapon->mpNode->mPosition.y - mPosition.y;
        }
        return 1;
    }
    return 0;
}

// the sensor's colour is set
static inline bool sensorHasColour(const cUnitSensor* sensor) {
    return sensor->mGroundHit.isHit();
}

// the colour of the unit's sensor (slot 162) while it has one, else the object's
u8* cUnit::getGroundLightColour() {
    cUnitSensor* sensor = getMoveController();
    if (!sensor) {
        return cWorldObject::getGroundLightColour();
    }
    if (!sensorHasColour(sensor) || (sensor->mGroundHit.mFlags & 0x10)) {
        return kColourByteGrey;
    }
    return sensor->mGroundHit.mColour;
}

// the light scale of the ground height: 0 at the world's lowest light height to 1 at its highest (1 without a world)
extern "C" f32 worldGetHeightLightScale(cProbeHit* hit) {
    cWorld* world = gWorldInstance;
    f32 scale = 1.0f;
    if (world) {
        f32 height = hit->mPosition.y - world->mSeabedHeight;
        f32 factor = world->mInvWaterDepth;
        scale = height * factor;
        scale = clampByOd(scale, 0.0f, 1.0f);
    }
    return scale;
}

// the unit's light colour and strengths from the given colour and the ground below its sensor: on the terrain the
// colour eases from the last one (mKeptLightScale is the last scale, -1 for none) and both are kept; on an object the kept ones stay
extern "C" void unitSetLightColour(cUnit* unit, const u8* colourData, f32 strength, f32 blend) {
    cUnitSensor* sensor = unit->getMoveController();
    sU8Color colour;
    colour.r = colourData[0];
    colour.g = colourData[1];
    colour.b = colourData[2];
    colour.a = colourData[3];
    f32 scale = 1.0f;
    if (sensor) {
        if (sensor->mGroundObjectId == gNoObject[0]) {
            sU8Color last;
            last.r = unit->mKeptLightColour.r;
            last.g = unit->mKeptLightColour.g;
            last.b = unit->mKeptLightColour.b;
            last.a = unit->mKeptLightColour.a;
            if (unit->mKeptLightScale >= 0.0f) {
                psLerpColour(&colour.r, &colour.b, &last.r, &last.b, &colourData[0], &colourData[2], unit->mKeptLightScale);
            }
            unit->mKeptLightColour.r = colour.r;
            unit->mKeptLightColour.g = colour.g;
            unit->mKeptLightColour.b = colour.b;
            unit->mKeptLightColour.a = colour.a;
            scale = worldGetHeightLightScale(&sensor->mGroundHit);
            unit->mKeptLightScale = scale;
        } else {
            f32 kept = unit->mKeptLightScale;
            if (kept < 0.0f) {
                scale = worldGetHeightLightScale(&sensor->mGroundHit);
            } else {
                colour.r = unit->mKeptLightColour.r;
                colour.g = unit->mKeptLightColour.g;
                colour.b = unit->mKeptLightColour.b;
                colour.a = unit->mKeptLightColour.a;
                scale = kept;
            }
        }
    }
    objectSetLightColourFromColour(unit, scale * strength, scale * blend, &colour.r);
}

// the light colour, the strengths scaled by the height of the ground below the sensor
void cUnit::setLightColour(u8* colourData, f32 strength, f32 blend) {
    cUnitSensor* sensor = getMoveController();
    f32 scale = sensor ? worldGetHeightLightScale(&sensor->mGroundHit) : 1.0f;
    objectSetLightColourFromColour(this, scale * strength, scale * blend, colourData);
}

// the light colour of the ground hit, the strengths scaled by its height
extern "C" void unitSetLightColourFromProbeHit(cUnit* unit, cProbeHit* hit, f32 strength, f32 blend) {
    f32 scale = worldGetHeightLightScale(hit);
    objectSetLightColourFromProbeHit(unit, scale * strength, scale * blend, hit);
}

// slot 0x70 of the bottom action
extern "C" int unitSendBottomOrderTo(cUnit* unit, cWorldObject* object) {
    return actionStackGetBottomAction(unitGetActionStack(unit))->sendOrderTo(object);
}

// slot 231, at least the followed list's mGroupSpeed while the unit leads one
f32 cUnit::getGroupSpeed() {
    cFollowerList* followers = mOrderLink.mpFollowers;
    if (followers) {
        f32 value = getForwardSpeed();
        f32 least = followers->mGroupSpeed;
        return value < least ? least : value;
    }
    return getForwardSpeed();
}

// the unit's container (in one: flag 1; a capture point: 2; a building: 4) and its seat there
extern "C" void unitSetContainer(cUnit* unit, const cObjectId* container, s32 seat) {
    s32 id = container->mValue;
    if (id != unit->mContainerId) {
        unit->mContainerId = id;
        unit->mFlags2E8 = 0;
        if (id != gNoObject[0]) {
            unit->mFlags2E8 |= 1;
            cObjectId found;
            found.mValue = id;
            if (objectOf(found)->isKindOf(&cCapturePoint::sClass)) {
                unit->mFlags2E8 |= 2;
            }
            if (containerOf(unit)->isKindOf(&cBuilding::sClass)) {
                unit->mFlags2E8 |= 4;
            }
        }
    }
    unit->mSeatIndex = seat;
}

// the projectile's firing unit is not hostile to this one (0 for this unit's own shot while it has a player)
bool cUnit::isFriendlyProjectile(void* __restrict arg) {
    cWeapon* weapon = static_cast<cProjectile*>(arg)->mpWeapon;
    if (weapon) {
        cUnit* owner = weapon->mpOwner;
        if (owner) {
            if (this == owner && mpPlayer) {
                return 0;
            }
            return !unitOwnersAreHostile(reinterpret_cast<cNetObject*>(this), reinterpret_cast<cNetObject*>(owner));
        }
    }
    return 0;
}

// a unit the player may see where the path world refuses the position is told so; else a unit waiting
// for that (mbOutOfBoundsReturning) becomes active
extern "C" void unitCheckPathPosition(cUnit* unit) {
    if (unitIgnoresBounds(unit) || !gGame.anyViewNotReady()) {
        return;
    }
    if (!pathWorldTestTileFlag4(gGame.mpPathWorld, &unit->mPosition)) {
        cOutOfBoundsMessage refused;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &refused, getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId));
    } else if (unit->mbOutOfBoundsReturning) {
        unitSetActive(unit, 1, 1, 1);
        unit->mbOutOfBoundsReturning = 0;
    }
}

// a place at the edge of the unit's zone (mpZone, else the nearest mission boundary) inset by the distance where
// slot 268 finds room of the radius: the inset grows, the start moves at random while the zone is too narrow (20 times
// most), then the radius grows from the zone's centre up to half its smaller extent; the heading stays the edge point's
extern "C" void unitFindPlaceAtZoneEdge(cUnit* unit, sVector4* place, f32 inset, f32 radius) {
    f32 half, start, spread, step;
    start = inset;
    cMapZone* zone = reinterpret_cast<cMapZone*>(unit->mpZone);
    if (!zone) {
        zone = zoneFindNearestMissionBoundary(&unit->mPosition, 2);
    }
    zoneNearestEdgePoint(zone, &unit->mPosition, place, inset);
    if (radius > 0.0f) {
        f32 heading = place->w;
        int failed = 0;
        u32 tries = 0;
        spread = 5.0f;
        half = 0.5f;
        step = 5.0f;
        sVector4 from;
        from.x = unit->mPosition.x;
        from.y = unit->mPosition.y;
        from.z = unit->mPosition.z;
        from.w = unit->mPosition.w;
        while (!unit->findFreePlace(reinterpret_cast<sVector3*>(place), radius, 1, 0) && !failed) {
            inset += half;
            if (!zoneNearestEdgePoint(zone, &from, place, inset)) {
                inset = start;
                from.x = unit->mPosition.x + randomFloatBelow(half * spread) - spread;
                from.z = unit->mPosition.z + randomFloatBelow(half * spread) - spread;
                tries++;
                failed = tries > 20;
                spread += step;
            }
            heading = place->w;
        }
        if (failed) {
            psCopyVec4(&from, &zone->mMatrix.m[3][0]);
            failed = 0;
            while (!unit->findFreePlace(reinterpret_cast<sVector3*>(&from), radius, 1, 0) && !failed) {
                radius += 1.0f;
                failed = radius > 0.5f * minByDifference(zone->mSize.x, zone->mSize.z);
            }
        }
        if (failed) {
            psCopyVec4(place, &zone->mMatrix.m[3][0]);
        }
        place->w = heading;
    }
}

// a banter line now and then (the type's frequency and chance) while the local player's own unit is within 30:
// 0x2E for a unit whose current action is in state 2, else 0x19
extern "C" void unitTryBanter(cUnit* unit) {
    cUnitBase* info = unit->getInfo();
    if (gGameTime > gLastBanterTime + info->mBanterFrequency && randomByteBelow(100) < info->mBanterChance) {
        cPlayerController* player = unitFindLocalPlayer(unit);
        if (player) {
            cUnit* own = reinterpret_cast<cUnit*>(player->mpOwnUnit);
            if (own && own != unit) {
                sVector4 offset = psSub3(unit->mPosition, own->mPosition);
                if (psLengthSq3(&offset) < 900.0f) {
                    cOrder* current = unitGetActions(unit)->mpCurrent;
                    if (current && current->getOrderType() == 2) {
                        unit->queueVoice(0x2E);
                    } else {
                        unit->queueVoice(0x19);
                    }
                    gLastBanterTime = gGameTime;
                }
            }
        }
    }
}

// a start time within the slot 254 period, by the object id (whole frames)
f32 cUnit::getStaggerDelay() {
    f32 frame = gFrameTime;
    s32 frames = (s32)(getRetargetTime() / frame);
    f32 dt = gFrameTime;
    f32 index = (f32)(mId % frames);
    return index * dt;
}

// the current action's slot 0x80 takes the argument
bool cUnit::adjustPlacement(void* arg) {
    cOrder* current = unitGetActions(this)->mpCurrent;
    if (current && current->adjustOwnerPlacement(static_cast<sMatrix*>(arg))) {
        return 1;
    }
    return 0;
}

// the current action's slot 0x40 (1 without an action)
extern "C" bool unitMayRecordInBoundsPosition(cUnit* unit) {
    cOrder* current = unitGetActionStack(unit)->mpCurrent;
    if (current) {
        return current->mayRecordPosition();
    }
    return 1;
}

// the invulnerable flag of every army
extern "C" void armiesSetInvulnerable(u8 value) {
    for (int i = 0; i < 7; i++) {
        gArmyInvulnerable[i] = value;
    }
}

// the current action's slot 0x34 with the position (0 when the unit is gone or has no action)
extern "C" void* unitFindCoverAgainst(cUnit* unit, const sVector4* position) {
    if (objectIsLive(unit)) {
        cOrder* current = unitGetActionStack(unit)->mpCurrent;
        if (current) {
            return current->findCoverAgainst(position);
        }
    }
    return 0;
}

// the current action's slot 0x38 (0 when the unit is gone or has no action)
extern "C" int unitIsInHighCover(cUnit* unit) {
    if (objectIsLive(unit)) {
        cOrder* current = unitGetActionStack(unit)->mpCurrent;
        if (current) {
            return current->isInHighCover();
        }
    }
    return 0;
}

void cUnit::incrementWeaponCounter(int kind, cAttachedWeapon* weapon) {
    if (unitGetWeapons(this)) {
        weaponTableIncrementWeaponCounter(unitGetWeapons(this), kind, weapon);
    }
}

// the model's shape has the flag 0x01000000 and the unit not mUnitFlags 0x00400000
bool cUnit::canBeCrushed() {
    cAnimatedModel* model = mpModel;
    if (model && (model->mShapeFlags & 0x01000000) && !(mUnitFlags & 0x00400000)) {
        return 1;
    }
    return 0;
}

// as slot 28, and with mUnitFlags 0x00400000 only for another unit with a player
bool cUnit::isCrushableBy(cPhysicsObject* other) {
    cAnimatedModel* model = mpModel;
    if (model && (model->mShapeFlags & 0x01000000) && decaysWhenDead() &&
        (!(mUnitFlags & 0x00400000) || reinterpret_cast<cUnit*>(other)->mpPlayer)) {
        return 1;
    }
    return 0;
}

// the model's shape has the flag 0x01000000 and the type a dead model decay time (slot 29)
int cUnit::isTankCrushable() {
    cAnimatedModel* model = mpModel;
    if (model && (model->mShapeFlags & 0x01000000) && decaysWhenDead()) {
        return 1;
    }
    return 0;
}

// the type's dead model decays
int cUnit::decaysWhenDead() {
    return getInfo()->mDeadModelDecayTime > 0.0f;
}

// the selected weapon is higher or lower than the ground's two heights apart (0 without a weapon)
extern "C" int unitWeaponOutsideGroundGap(cUnit* unit) {
    cWeapon* weapon = reinterpret_cast<cWeapon*>(unitSelectWeapon(reinterpret_cast<cOrderUnit*>(unit), 1));
    if (weapon == 0) {
        return 0;
    } else {
        f32 ground = objectProbeGroundHeight(unit);
        f32 floor = objectQueryGroundHeight(unit);
        sVector4 offset = psSub3(*weapon->getPosition(), unit->mPosition);
        f32 height = __fabsf(offset.y);
        f32 gap = floor - ground;
        return height > gap;
    }
}

// the player's rumble for the damage: the strength and time between the type's minimum (no damage) and maximum
// (the whole health)
extern "C" void unitStartPlayerRumble(cUnit* unit, f32 damage) {
    if (damage <= 0.0f) {
        return;
    }
    if (unit->mpPlayer && static_cast<cDestroyableMaterial&>(*unit).getHealth() > 0.0f) {
        f32 t = damage / static_cast<cDestroyableMaterial&>(*unit).getHealth();
        t = clampByOd(t, 0.0f, 1.0f);
        f32 rest = 1.0f - t;
        u8 amount = (u8)(t * (f32)unit->getInfo()->mMaxDamageRumble + rest * (f32)unit->getInfo()->mMinDamageRumble);
        f32 duration = t * unit->getInfo()->mMaxDamageRumbleTime + rest * unit->getInfo()->mMinDamageRumbleTime;
        playerStartRumble(unit->mpPlayer, amount, amount, duration);
    }
}

// the other unit stands on something its movement may pick (and this one does not), more than 1 above this one
extern "C" int unitOtherStandsAboveOnObject(cUnit* unit, cUnit* other) {
    if (moveIsObjectPickable(other->getNavigationController()) && !moveIsObjectPickable(unit->getNavigationController())) {
        f32 y = unit->mPosition.y;
        f32 otherY = other->mPosition.y;
        if (y + 1.0f < otherY) {
            return 1;
        }
    }
    return 0;
}

// the weapon can hit the target (0 without a weapon)
int cUnit::canWeaponHitTarget(cWeapon* weapon, cWorldObject* target, const sMatrix* muzzle, int useMuzzle) {
    if (weapon) {
        return weaponCanHitTarget(weapon, target, muzzle, useMuzzle);
    }
    return 0;
}

// the attack style (0 for a unit the local player has)
extern "C" s32 unitGetAttackStyle(cUnit* unit) {
    if (unitHasLocalPlayer(unit)) {
        return 0;
    }
    return unit->mAttackStyle;
}

// the move style (0 for a unit the local player has)
extern "C" s32 unitGetMoveStyle(cUnit* unit) {
    if (unitHasLocalPlayer(unit)) {
        return 0;
    }
    return unit->mMoveStyle;
}

// a dead revivable unit tries to come back at the installation for the (local, else first) player's own unit,
// at most every half second; the local player's HUD shows it; without an installation slot 279 drops its order point
extern "C" void unitTryRevive(cUnit* unit) {
    if (gLevelSettings->mLevelType != 2 && gGame.mVictoryArmy == -1 && (!gGame.mIsNetworkGame || !unit->mRemote) &&
        !unit->mVehicleOccupant && gGameTime >= unit->mNextReviveTime) {
        cPlayerController* player = unitFindLocalPlayer(unit);
        int local = 1;
        if (!player) {
            local = 0;
            player = reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayer[0]);
        }
        if (player && player->mpOwnUnit) {
            cStrategicInstallation* installation =
                installationFindNearest(unit, &reinterpret_cast<cUnit*>(player->mpOwnUnit)->mPosition);
            if (installation && installation->reviveUnit(unit, 0, 0, 0)) {
                if (local && player->mpHUD) {
                    hudSetStateOfWidgetsOfUnitGroup(player->mpHUD, unit);
                }
            } else {
                if (!installation && unit->mOrderPointKind) {
                    unit->clearOrderPoint();
                }
                unit->mNextReviveTime += 0.5f;
            }
        }
    }
}

// the unit's heading on the ground, the signed angle from +z (0 while it faces nearly straight up or down)
extern "C" f32 unitGetHeadingAngle(const cUnit* unit) {
    sVectorXZ forward;
    forward.set(unit->mForward.x, unit->mForward.z);
    f32 angle = 0.0f;
    sVectorXZ north;
    north.x = 0.0f;
    north.z = 1.0f;
    if (absf(forward.x) > 0.1f || absf(forward.z) > 0.1f) {
        normalizeXZ(&forward);
        angle = mathAcosClamped(forward.x * north.x + forward.z * north.z);
        if (forward.x < 0.0f) {
            angle *= -1.0f;
        }
    }
    return angle;
}

// the army's player and the player's army
extern "C" void armySetPlayerId(s32 player, s32 army) {
    gArmyPlayer[army] = player;
    gPlayerArmies[player] = army;
}

extern "C" int playerGetArmy(int player) {
    return gPlayerArmies[player];
}

// the player of the army (0 for an army the AI plays)
extern "C" int armyGetPlayerId(int army) {
    if (gLevelSettings->mAI[army]) {
        return 0;
    }
    return gArmyPlayer[army];
}

extern "C" int objectGetArmyPlayerId(cUnit* unit) {
    return armyGetPlayerId(unit->mOwnerArmy);
}

// the unit's network damage sender, once
extern "C" void unitCreateDamageSender(cUnit* unit) {
    if (!unit->mpDamageSender) {
        unit->mpDamageSender = new (gLevelTag, 0) cNetDamageSender(reinterpret_cast<cOrderUnit*>(unit));
    }
}

// a remote unit asks its current action (slot 0x50); 1 otherwise
int cUnit::canApplyMovement() {
    if (gGame.mIsNetworkGame && mRemote) {
        return reinterpret_cast<cUnitBrain*>(mpBrain)->mActions.mpCurrent->runsLocalMovement();
    }
    return 1;
}

// a remote unit asks its current action (slot 0x54); 1 otherwise
int cUnit::canAvoidUnits() {
    if (gGame.mIsNetworkGame && mRemote) {
        return reinterpret_cast<cUnitBrain*>(mpBrain)->mActions.mpCurrent->checksSteepSlopes();
    }
    return 1;
}

// the health percent in steps of the percentage (at least 1 while the unit has health)
extern "C" u8 unitGetHealthSteps(cUnit* unit, u8 percent) {
    f32 health = (f32)static_cast<cDestroyableMaterial&>(*unit).getHealthPercent();
    u8 steps = (u8)(health / (100.0f / (f32)percent));
    if (health > 0.0f && steps < 1) {
        steps = 1;
    }
    return steps;
}

cSprite* cUnit::getSprite() {
    return unitGetSprite(this);
}

// the unit sees the other one: it is not invisible, or the unit's type detects (its invisibility type)
extern "C" int unitCanDetectInvisOf(cUnit* unit, cUnit* other) {
    s8 type = (s8)other->getInfo()->mInvisType;
    if (type != -1) {
        u32 mask = 1 << type;
        int detected = unit->getInfo()->mDetectInvisType && mask;
        if (!detected) {
            return 0;
        }
    }
    return 1;
}

// the army detected the invisible unit within the type's detected time
extern "C" int unitIsInvisDetectedByArmy(cUnit* unit, int army) {
    if (army < 0 && army >= 7) {
        return 0;
    }
    f32 since;
    f32 time = unit->getInfo()->mInvisDetectedTime;
    f32 now = gGameTime;
    since = unit->mInvisDetectedAt[army];
    if (now < since + time) {
        return 1;
    }
    return 0;
}

// the army's detection of the unit is renewed (the unpaused time) once half the detected time has passed
extern "C" void unitRefreshInvisDetection(cUnit* unit, int army) {
    if (army < 0 && army >= 7) {
        return;
    }
    f32 now = gNoPauseTime;
    f32 detected = unit->getInfo()->mInvisDetectedTime;
    if (now > 0.5f * detected + unit->mInvisDetectedAt[army]) {
        unit->mInvisDetectedAt[army] = now;
    }
}

// the invisible units within the unit's detection radius (slot 255) of its allegiance are detected
extern "C" void unitDetectInvisUnits(cUnit* unit) {
    sVector4 sphere;
    psCopyVec4Pairs(sphere, &unit->mPosition);
    sphere.w = unit->getSightRange();
    cWorld* world = gWorld;
    worldQuerySphere(world, &sphere, unitGetAllegianceMask(unit), (bool (*)(sVector4*, void*))unitDetectQueryCallback, unit, 3);
}

// worldQuerySphere's callback of: another invisible unit the unit detects is detected
// by the unit's army
extern "C" bool unitDetectQueryCallback(sRadarShapeHit* hit, void* data) {
    cUnit* unit = (cUnit*)data;
    cUnit* other = hit->mpUnit;
    if (other->isKindOf(&cUnit::sClass) && unit != other && other->mbInvisible &&
        (unitCanDetectInvisOf(unit, other) || unitArmiesAreEqualOrArmy5(reinterpret_cast<cOrderUnit*>(unit), reinterpret_cast<cOrderUnit*>(other), 0))) {
        unitRefreshInvisDetection(other, unit->mOwnerArmy);
    }
    return true;
}

// an invisible other unit the query found: 0 when the unit does not detect it, else detected; the nearest hostile
// one is kept (mpNearestHostile, its distance squared mNearestHostileDistSq)
extern "C" int unitNoticeInvisUnit(cUnit* unit, cUnit* other, f32 distanceSq) {
    if (other->mbInvisible) {
        if (unitCanDetectInvisOf(unit, other)) {
            unitRefreshInvisDetection(other, unit->mOwnerArmy);
            if (unitIsHostileTo(unit, other) && distanceSq > 0.0f && (distanceSq < unit->mNearestHostileDistSq || !unit->mpNearestHostile)) {
                unit->mpNearestHostile = reinterpret_cast<u32>(other);
                unit->mNearestHostileDistSq = distanceSq;
            }
            return 1;
        }
        return 0;
    }
    return 1;
}

// no order point
void cUnit::clearOrderPoint() {
    mOrderPointKind = 0;
    mpOrderPointObject = 0;
    psCopyVec4(&mOrderPointPosition, &gOrigin);
}

// the order point of kind 2 with the argument and no position
int cUnit::setOrderPointObject(int value) {
    psCopyVec4(&mOrderPointPosition, &gOrigin);
    mOrderPointKind = 2;
    mpOrderPointObject = reinterpret_cast<cUnit*>(value);
    return 1;
}

// the order point of kind 2 at the position
int cUnit::setOrderPointPosition(sVector4* position) {
    mpOrderPointObject = 0;
    mOrderPointKind = 2;
    psCopyVec4(&mOrderPointPosition, position);
    return 1;
}

extern "C" cActionStack* unitGetActionStack(cUnit* unit) {
    return &reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mActions;
}

extern "C" cActionStack* unitGetActions(cUnit* unit) {
    return &reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mActions;
}

// the brain's movement command
extern "C" cUnitMovementCommand* unitGetMovement(cUnit* unit) {
    return &reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mMovement;
}

// the brain's animation command
extern "C" cUnitAnimationCommand* unitGetAnimation(cUnit* unit) {
    return &reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mAnimation;
}

extern "C" cUnitObjectTable* unitGetObjectTable(cOrderUnit* entity) {
    return reinterpret_cast<cUnitBrain*>(reinterpret_cast<cUnit*>(entity)->mpBrain)->mObjects.get();
}

extern "C" int unitQueryBottomAction(cUnit* unit) {
    return actionStackQueryBottomAction(&reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mActions);
}

extern "C" cWeaponTable* unitGetWeapons(cUnit* unit) {
    return &reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mWeapons;
}

extern "C" void unitForwardToBottomAction(cUnit* unit, cReflect* a, cReflect* b, bool c) {
    actionStackForwardToBottomAction(&reinterpret_cast<cUnitBrain*>(unit->mpBrain)->mActions, a, b, c);
}

// the type's unit class, else its sprite index from 0x5E on
int cUnit::getGroupType() {
    s32 type = getInfo()->mUnitSubType;
    if (type != -1) {
        return type;
    }
    return getInfo()->unitIcon - 0x5E;
}

// the action data has one of the flags
extern "C" int unitActionHasFlags(cUnit* unit, u32 flags) {
    sActionData* data = actionStackGetActionData(unitGetActionStack(unit));
    if (data && (data->mFlags & flags)) {
        return 1;
    }
    return 0;
}

// the other unit is within the personal space (or the action's range) plus both models' sizes on the ground; an
// air vehicle only for another air vehicle
extern "C" int unitIsWithinPersonalSpace(cUnit* unit, cUnit* other) {
    f32 distanceSq;
    if (other->isKindOf(&cAirVehicle::sClass) == 1 && !unit->isKindOf(&cAirVehicle::sClass)) {
        return 0;
    }
    f32 range = unit->getInfo()->mPersonalSpaceRange;
    sActionData* data = actionStackGetActionData(unitGetActionStack(unit));
    if (data && data->mPSRangeOverride > range) {
        range = data->mPSRangeOverride;
    }
    sVector4 offset = psSub3(unit->mPosition, other->mPosition);
    distanceSq = offset.x * offset.x + offset.z * offset.z;
    cNodeHierarchy* theirs = other->getCollisionModel()->mpResource;   // the other unit's model first
    f32 mine = unit->getCollisionModel()->mpResource->mSize;
    f32 reach = range + (mine + theirs->mSize);
    return distanceSq < reach * reach;
}

// the unit's sensor level lies within the other unit's band (slots 238 and 239); at 0 or below its second level
// may not pass the other's slot 237
static inline s32 sensorThreshold(cUnit* unit) {
    return unit->getNavigationController()->mGroundGradient;
}

extern "C" int unitIsInSensorBand(cUnit* unit, cUnit* other) {
    if (unit->getNavigationController()) {
        s32 level = unit->getNavigationController()->mWaterDepth;
        if (level >= other->getPathFindingMinWaterDepth() && level <= other->getPathFindingMaxWaterDepth()) {
            if (level > 0 || sensorThreshold(unit) <= other->getPathFindingMaxGradient()) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int unitArmiesAreEqualOrArmy5(cOrderUnit* object, cOrderUnit* unit, int flag) {
    return armiesAreEqualOrArmy5(reinterpret_cast<cUnit*>(object)->mOwnerArmy, reinterpret_cast<cUnit*>(unit)->mOwnerArmy, flag);
}

extern "C" int unitOwnersAreHostile(cNetObject* a, cNetObject* b) {
    return armyIsHostile(reinterpret_cast<cUnit*>(a)->mOwnerArmy, reinterpret_cast<cUnit*>(b)->mOwnerArmy);
}

extern "C" int unitIsHostileTo(cUnit* unit, cUnit* other) {
    return armyIsHostile(unit->mOwnerArmy, other->mOwnerArmy);
}

extern "C" int unitOwnersAreAllied(cNetObject* a, cNetObject* b) {
    return armiesAreAllied(reinterpret_cast<cUnit*>(a)->mOwnerArmy, reinterpret_cast<cUnit*>(b)->mOwnerArmy);
}

extern "C" int unitOwnersAreAlliedCopy(cNetObject* a, cNetObject* b) {
    return armiesAreAllied(reinterpret_cast<cUnit*>(a)->mOwnerArmy, reinterpret_cast<cUnit*>(b)->mOwnerArmy);
}

// the checkpoint keeps the position, the heading (in w) and the byte
int cUnit::saveCheckpoint(s8 value) {
    f32 z = mForward.z;
    f32 x = mForward.x;
    mCheckpointId = value;
    psCopyVec4(&mCheckpointPosition, &mPosition);
    mCheckpointPosition.w = (f32)atan2(x, z);
    return 1;
}

// the checkpoint of the byte puts the unit back (slot 267)
int cUnit::restoreCheckpoint(s8 value) {
    if (value == mCheckpointId) {
        teleport(this, reinterpret_cast<sVector3*>(&mCheckpointPosition), mCheckpointPosition.w, 0);
        return 1;
    }
    return 0;
}

// the unit's default order: to the order point's object, for a unit the local player has the follow order of its
// own unit (unless the option 0x100 is set) or a guard order, then to its start waypoint, to the order point, else a guard
// of its defensive radius where it stands
// the player's own unit; as an inline call argument it is read after the allocation, before the other argument's call
static inline cReflect* ownUnitOf(cPlayerController* player) {
    return reinterpret_cast<cReflect*>(player->mpOwnUnit);
}

cOrder* cUnit::createIdleOrder(cUnitBase* info, f32 range) {
    if (mOrderPointKind == 2 && mpOrderPointObject) {
        return new cStopAndGuardOrder(reinterpret_cast<cOrderUnit*>(this), 0, reinterpret_cast<cOrderUnit*>(mpOrderPointObject));
    }
    if (unitHasLocalPlayer(this)) {
        cPlayerController* player = unitFindLocalPlayer(this);
        if (unitIsCommandable(this) && player && player->mpOwnUnit && !gSaveData.mOptions.mBits.mbNoAutoFollow) {
            return new cFollowObjectOrder(reinterpret_cast<cOrderUnit*>(this), 0, ownUnitOf(player), getFollowDistance());
        }
        return new cWaitOrder(reinterpret_cast<cOrderUnit*>(this), 0, 0, 0.0f);
    }
    if (mStartWaypoint) {
        return new cFollowWaypointOrder(reinterpret_cast<cOrderUnit*>(this), 0, mStartWaypoint, &gOrigin, range);
    }
    if (mOrderPointKind == 2) {
        return new cStopAndGuardOrder(reinterpret_cast<cOrderUnit*>(this), 0, &mOrderPointPosition, mpModel->mBoundingRadius);
    }
    return new cStopAndGuardOrder(reinterpret_cast<cOrderUnit*>(this), 0, &mPosition, getInfo()->mDefensiveRadius);
}

// the unit will revive into a guard: its order point is of kind 2, or it is not the local player's and has no
// start waypoint
extern "C" int unitWillReviveInGuard(cUnit* unit) {
    int guard = 0;
    if (unit->mOrderPointKind == 2) {
        guard = 1;
    }
    if (!unitHasLocalPlayer(unit) && !unit->mStartWaypoint) {
        guard = 1;
    }
    return guard;
}

// the class of the group type: 0-4 0, 5-9 1, 10-17 2, 18-24 and 26-27 3, 25 4, else -1
int cUnit::getGroupClass() {
    switch (getGroupType()) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return 0;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        return 1;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        return 2;
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 26:
    case 27:
        return 3;
    case 25:
        return 4;
    }
    return -1;
}

// 0 for a unit the local player commands while every view is ready, else 1
extern "C" int unitCanTakeDamage(cUnit* unit) {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cNetObject*>(unit))) {
        bool allReady = true;
        if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
            allReady = false;
        }
        if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
            allReady = false;
        }
        if (allReady) {
            return 0;
        }
    }
    return 1;
}

#if BUILD_VERSION >= BW2_EU
// EU: a network revive that failed is kept for unitCarrierUpdate to retry in 0.3 s
extern "C" void unitSetRevivePending(cUnit* unit, const sReviveSpot* spot, u32 count, cUnit** passengers) {
    unit->mbRevivePending = true;
    f32 now = gGameTime;
    unit->mReviveRetryTime = now + 0.3f;
    unit->mReviveCount = count;
    for (int i = 0; i < count; i++) {
        unit->mRevivePassengers[i] = passengers[i];
    }
    if (spot) {
        psCopyVec4(&unit->mReviveSpot, spot);
        unit->mpReviveSpot = &unit->mReviveSpot;
    } else {
        unit->mpReviveSpot = 0;
    }
}
#endif

void unitBaseDelete(cUnitBase* info) {
    delete info;
}

f32 cUnit::getSightCone() {
    return 0.707f;
}

cSeatList* cUnit::getSeats() {
    return 0;
}

void cUnit::onAddToWorld() {
}

void cUnit::onRemoveFromWorld() {
    unitStopWeapons(this);
}

void cUnit::onPlayerEntered() {
}

f32 cUnit::getForwardSpeed() {
    return 0.0f;
}

int cUnit::takeAboard(cUnit*) {
    return 0;
}

f32 cUnit::getPatrolSpeed() {
    return 1.0f;
}

f32 cUnit::getMaxTurnRate() {
    return 0.0f;
}

f32 cUnit::getStrafeSpeed() {
    return 0.0f;
}

f32 cUnit::getBackwardSpeed() {
    return 0.0f;
}

f32 cUnit::getTurnDamping() {
    return 1.0f;
}

// no object
cObjectIdRef cUnit::unloadSeat(u8, const sVector3*, f32, u8) {
    cObjectIdRef id;
    id.mValue = gNoObject[0];
    return id;
}

void cUnit::onPlayerLeaving() {
}

cSeatList* cUnit::getVehicleSeats() {
    return 0;
}

// three inline slots of the unit's parts, defined here; declared inline in their classes
inline void cUnitNetSender::fillMotionMessage() {
}

inline cUnitBrain::~cUnitBrain() {
}

inline cNetDamageSender::~cNetDamageSender() {
}

// the defaults of the action base's slots
bool cOrder::allowsRevive() {
    return 0;
}

f32 cOrder::getDamageScale(int) const {
    return 1.0f;
}

int cOrder::sendOrderTo(cWorldObject*) const {
    return 0;
}

bool cOrder::adjustOwnerPlacement(sMatrix*) const {
    return 0;
}

bool cOrder::mayRecordPosition() {
    return 1;
}

void* cOrder::findCoverAgainst(const sVector4*) const {
    return 0;
}

int cOrder::isInHighCover() {
    return 0;
}

f32 cOrder::getCoverProgress() const {
    return 0.0f;
}

bool cOrder::runsLocalMovement() {
    return 0;
}

int cOrder::checksSteepSlopes() {
    return 0;
}

cBuildingImpBase* cBuildingImp::getBase() const {
    return 0;
}

// the character has been under water longer than its type allows
bool cCharacter::isOutOfAir() {
    cCharacterBase* data = reinterpret_cast<cCharacterBase*>(getTypeData());
    f32 maxTimeInWater = data->mMaxTimeInWater;
    return mTimeInWater > maxTimeInWater;
}

int cCheatCodeReaderBase::isArmyInvulnerable() {
    return mFlag15;
}

int cCheatCodeReaderBase::isPlayerInvulnerable() {
    return mFlag14;
}

// the message goes to the queue with its type id
void cControlTransferMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId));
}

void cOutOfBoundsMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId));
}

void cPlacedOnGroundMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getMsgTypeId(gPlacedOnGroundMessageTypeIdGuard, gPlacedOnGroundMessageTypeId));
}

void cPassengerLeftMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId));
}

// the model's name
void cUnit::sprintModelName(char* buffer) {
    sprintf(buffer, "%s", getModel() ? getModel()->mpResource->mName : "");
}

// the debug text of the unit: id, model, position, carrier, passengers, health and its script's state
void cUnit::sprintInfo(char* buffer) {
    char script[0x100];
    char carrier[0x100];
    if (unitHasScript(this) && mpScript) {
        sprintf(script, "%s %s %s", mpScript->mName.chars(), mpScript->mbTriggered ? "(triggered)" : "(not triggered)",
                mpScript->isFinished() ? "(finished)" : "");
    } else {
        strcpy(script, "<n/a>");
    }
    cObjectId id;
    id.mValue = mContainerId;
    cObjectHeader* found = cReflectionManager::get().findObject(id);
    cUnitCarrier* container = found ? static_cast<cUnitCarrier*>(static_cast<cObject*>(found)) : 0;
    if (container) {
        sprintf(carrier, "YES - %d passengers / %d seats", container->getPassengerCount(), container->getCount());
    } else {
        strcpy(carrier, "NO");
    }
    f32 health = getMaterial() ? getMaterial()->getHealth() : -1.0f;
    const char* inside = (mFlags2E8 & 1) ? "YES" : "NO";
    sprintf(buffer, "  ID: %d\n  Model: %s\n  Position: %.3f, %.3f, %.3f\n  Inside unit carrier: %s\n  Is a unit carrier: %s\n  Health: %.2f\n  Script: %s\n",
            mId, getModel() ? getModel()->mpResource->mName : "", mPosition.x, mPosition.y, mPosition.z, inside, carrier,
            health, script);
}

// the group type's name
const char* cUnit::getGroupTypeName() {
    switch (getGroupType()) {
    case 0:
        return "AIR_STRAT";
    case 1:
        return "AIR_BOMBR";
    case 2:
        return "AIR_TRANS";
    case 3:
        return "AIR_GUNSH";
    case 4:
        return "AIR_FIGHT";
    case 5:
        return "SEA_DREAD";
    case 6:
        return "SEA_BSHIP";
    case 7:
        return "SEA_FRIGA";
    case 8:
        return "SEA_SUBMA";
    case 9:
        return "SEA_GUNBO";
    case 10:
        return "VEH_BATST";
    case 11:
        return "VEH_ANTIA";
    case 12:
        return "VEH_ARTIL";
    case 13:
        return "VEH_H_TNK";
    case 14:
        return "VEH_L_TNK";
    case 15:
        return "VEH_H_TRA";
    case 16:
        return "VEH_L_TRA";
    case 17:
        return "VEH_RECON";
    case 18:
        return "TRP_SHTGN";
    case 19:
        return "TRP_ANTIA";
    case 20:
        return "TRP_MORTR";
    case 21:
        return "TRP_FLAMR";
    case 22:
        return "TRP_BAZOO";
    case 23:
        return "TRP_CHAIN";
    case 24:
        return "TRP_GRUNT";
    case 25:
        return "BUILDING ";
    case 26:
        return "TRP_COVER";
    case 27:
        return "TRP_CAPTR";
    }
    return " * N/A * ";
}

// the name of the group class (slot 184)
const char* cUnit::getGroupClassName() {
    switch (getGroupClass()) {
    case 0:
        return "AIR";
    case 1:
        return "SEA";
    case 2:
        return "VEH";
    case 3:
        return "TRP";
    case 4:
        return "BUI";
    }
    return "N/A";
}

// the unit's army's name
extern "C" const char* unitGetArmyName(cUnit* unit) {
    switch (unit->mOwnerArmy) {
    case -1:
        return "NO ARMY";
    case 0:
        return "WSTFRNT";
    case 1:
        return "XYLVANI";
    case 2:
        return "TUNDRAN";
    case 3:
        return "SOLAREM";
    case 4:
        return "UNDRWOR";
    case 5:
        return "NEUTRAL";
    case 6:
        return "ANGLOIS";
    }
    return "* N/A *";
}

