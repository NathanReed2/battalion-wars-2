// The aim (cPlayerAim), the target search (cAimTargetSearch) and the pointer pick.
#include "game/cObject.h"
#include "game/net/cPlayerController.h"
#include "game/net/cOrderUnit.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/sVec2.h"
#include "game/cUnitGroupSelector.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/startup_calls.h"
#include "game/net/cObjectPoolList.h"
#include "game/net/cPlayerInput.h"
#include "game/findObject.h"
#include "game/cPlayerAim.h"
#include "game/cForwardToBottomActionVisitor.h"
#include "game/cStickInteractionState.h"
#include "game/cPointerInteractionState.h"
#include "game/cInteractionState.h"
#include "game/cAimSearchVisitor.h"
#include "game/cAimPointerVisitor.h"
#include "game/cBoardRequestMessage.h"
#include "game/cControllerSet1AimGate.h"
#include "game/cControllerSet2AimGate.h"
#include "game/cPointerAimGate.h"
#include "game/cStickAimGate.h"
#include "game/cClearPickedMarksVisitor.h"
#include "game/net/event_ids.h"
#include "game/net/cNetObjectMessage.h"
#include "game/cUnit.h"
#include "game/sPlayerSettingsValues.h"
#include "game/cBuildingImp.h"
#include "game/cAnimatedModel.h"
#include "game/cControlFilter.h"
#include "game/net/cControllerSlots.h"
#include "game/sU8Color.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/placement_new.h"
#include "game/sUnitGroup.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cWorld.h"
#include "game/sControlSlot.h"
#include "game/sAngleFollower.h"
#include "game/sAngleHistory.h"
#include "game/sChecksum.h"
#include "game/sWorldQueryRecord.h"
#include "game/sCollideGroups.h"
#include "game/cLevelSettings.h"
#include "game/gNoObject.h"
#include "game/cProbeHit.h"
#include "game/fastSqrt.h"
#include "game/sGUIState.h"
#include "game/net/sVec2.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cMissionData.h"
#include "game/cSmoothingFilter.h"
#include "game/physics_calls.h"
#include "game/net/cNetObject.h"
#include "game/cPhysicsObject.h"
#include "game/cFreelist.h"
#include "game/cUnitBase.h"
#include "game/net/relation_calls.h"
#include "game/sprite_calls.h"
#include "game/cGameFile.h"
#include "game/msl_math_calls.h"
#include "game/frame_time.h"
#include "revolution/WPAD.h"
#include "game/cTroop.h"
#include "game/sControllerStateSet.h"
#include "game/cCapturePoint.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cUnitGroupManager.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/cSKUSpecificData.h"
#include "game/net/cCarrierAttackOrderMessage.h"
#include "game/cUnitCarrier.h"
#include "game/cBuilding.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/cLandOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/sFreelistSlot.h"
#include "game/cMemTag.h"
#include "game/cSprite.h"
#include "game/sSpriteBasetype.h"
#include "game/net/cWaitOrderMessage.h"
#include "game/sWorldEntry.h"
#include "game/cWeapon.h"
#include "game/cCamera.h"
#include "game/cGroundProbe.h"
#include "game/sWaterHit.h"
#include "game/cWaterVehicle.h"
#include "game/cDestroyableObject.h"
#include "game/sQuad.h"
#include "game/cOwnedDecal.h"
#include "game/cKeptDecal.h"
#include "game/ground_height_calls.h"
#include "game/cReflect.h"
#include "game/net/sProbe.h"
#include "game/scalar_ops.h"
#include "game/cHardwarePad.h"
#include "game/cameraUpdate.h"
#include "game/hudTargetMarker.h"
#include "game/cShoreGrids.h"
#include "game/cWorldQuadtree.h"
#include "game/cViewControls.h"
#include "game/sStringTable.h"
#include "game/net/cActionStack.h"
#include "game/cSceneRenderer.h"
#include "game/cCutsceneSkip.h"

static inline void scaleVector(void* d, const void* v, f32 s) { psScaleVec4(d, v, s); }

static inline double fabsDouble(double x) {
    return __fabs(x);
}

static inline f32 fabsFloat(f32 x) {
    return (f32)fabsDouble((double)x);
}

// the cursor state of a controller (sCursorState in cPlayerController.h is this class)
static inline cUnitGroupSelector* cursorOf(cPlayerController* controller) {
    return reinterpret_cast<cUnitGroupSelector*>(controller->mpCursorState);
}

// the controls of a player view
static inline sControlSlot* slotsOf(cPlayerInput* view) {
    return reinterpret_cast<sControlSlot*>(view->mControls);
}

// a player view seen as its 141 controls (cPlayerInput.h names single controls inside them)
struct sViewControls {
  u8 pad_000[0x20C];
  sControlSlot mControls[141];
};

// control i of a player view, indexed from the view
static inline sControlSlot& controlOf(cPlayerInput* view, int i) {
    return reinterpret_cast<sViewControls*>(view)->mControls[i];
}

// the six smoothing filters of a player view
static inline cSmoothingFilter* filtersOf(cPlayerInput* view) {
    return reinterpret_cast<cSmoothingFilter*>(view->mFilterBytes);
}

// the two words cAimPointerVisitor::visit hands to aimPointerConsiderUnit
struct sWordPair {
    u32 mFirst;
    u32 mSecond;
};

// the unit as the net headers declare it
#define PHYSICS_OBJECT(unit) static_cast<cPhysicsObject*>(static_cast<cReflect*>(unit))
#define NET_OBJECT(unit) static_cast<cNetObject*>(static_cast<cReflect*>(unit))
#define UNIT_OBJECT(unit) static_cast<cUnit*>(static_cast<cReflect*>(unit))

class cNetObject;
class cPhysicsObject;
struct sSpriteBasetype;
typedef void* ctor_dtor_ptr;
extern "C" void __destroy_arr(void*, ctor_dtor_ptr, unsigned long, unsigned long);   // runtime/NMWException.h (needs MSL headers)
extern "C" void* __construct_array(void*, ctor_dtor_ptr, ctor_dtor_ptr, unsigned long, unsigned long);
extern "C" void __ct__16cSmoothingFilterFv(cSmoothingFilter*);         // cSmoothingFilter::cSmoothingFilter as a C symbol

// the aim part of a controller
static inline cPlayerAim* aimOf(cPlayerController* controller) {
    return reinterpret_cast<cPlayerAim*>(reinterpret_cast<u8*>(controller) + 8);
}

extern "C" {
int unitFindFirstActionAnswer(cOrderUnit* object, int* out, int);
int carrierHasPassengerOfArmy(cOrderUnit* object, int army);
int worldIntersectSegment(cWorld* world, const sVector4* from, void* hit);
void viewMakeRayFromScreenPoint(cViewer* view, const sVec2* point, sSegment* ray);
void aimSearchTargets(cAimTargetSearch* self, u32 mask, f32 range, cOrderUnit* unit, cOrderUnit* object, tAimScore score, int flag);
void aimSelectLockTarget(cPlayerAim* self, cOrderUnit* object, tAimScore score);
int unitHasBuildingGroupType(cUnit* unit);
cWorld* getWorld();
int waterIntersectSegmentFromAbove(cWorld* world, const sSegment* segment, sWaterHit* hit);   // (cWorldQuadtree's view)
void objectGetId(cObjectId* out, const cUnit* owner);
cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);   // cObjectIdRef(const s32*)
cKeptDecal* decalCreateOnPoints(void* owner, cWorld* world, u16 sprite, const sMatrix* corners, const f32* uv, int, const sVector4* normals,
                    int lifted, int flat, int, int);
int unitCanDetectInvisOf(cUnit* unit, cUnit* other);
void viewGetSphereScreenRect(cViewer* view, const sVector4* sphere, f32* out);
int interactionOrderUnitToFollow(sUnitCommander* port, cOrderUnit* unit, bool flag, int);
u32 unitGetArmyMask(cOrderUnit* unit);
u32 unitGetAllegianceKinds(cOrderUnit* unit, int flag);
u32 unitGetAllegianceMask(cOrderUnit* unit);
void aimPointerConsiderUnit(cAimTargetSearch* self, cOrderUnit* unit, const sWordPair* pair);
extern s32 gTargetedObjectId;
extern const f32 kDecalTexCorners[4];                                      // the decal's texture corners (0, 0, 1, 1)
int unitIsCommandable(cUnit*);
bool unitQueryBottomAction(cUnit* unit);
int unitIsHostileTo(cOrderUnit* a, cOrderUnit* b);
extern cMemTag gGameTag;
sVec2 controllerReadPointer(cPlayerControllerView* player);
int unitIsAimableByPlayer(cOrderUnit* unit, cPlayerController* controller, int flag);
}

// one operation of a control binding: its kind (1-18, 0 none) and its operands
struct sBindingOp {
  u32 mType;
  f32 mA;
  f32 mB;
  int mInput;
  const f32* mpB;                  // kind 18: rescale by the values these point to
  const f32* mpA;
};

// a control binding: the control, the input code it starts from and five operations
struct sControlBinding {
  int mControl;
  int mInput;
  sBindingOp mOps[5];
};

sVec2 gPointerPosition = {320.0f, 240.0f};   // the pointer's screen position
f32 gPointerStickSpeed = 0.15f;                // the pointer speed of the stick
s32 gBoardRequestMessageTypeId;                        // the type id of cBoardRequestMessage
s8 gBoardRequestMessageTypeIdGuard;                         // its guard
extern u8 gPointerButtonDown;                  // the pointer button is down (defined in cInputHelpers.cpp)

static inline int aimIs170WithoutPick(cPlayerAim* aim) {
    return aim->mbGroupPickPending && !aim->mpPicked;
}

// the world object the player views the scene from (the camera)
static inline cOrderUnit* viewerOf(cPlayerController* controller) {
    return reinterpret_cast<cOrderUnit*>(controller->mpCamera);
}

// the object the aim picked, else the one the player is next to
static inline cOrderUnit* aimedOrNearObject(cPlayerController* controller) {
    cOrderUnit* object = controller->mpPicked;
    if (!object) {
        object = controller->mTimer.mpTarget;
    }
    return object;
}

// the controller's own unit
static inline cOrderUnit* ownUnitOf(sInteraction* self) {
    cOrderUnit* own = self->mpController->mpOwnUnit;
    return own;
}

// a target allied with the player's unit that isManned accepts, of another army than the player's unit
static inline bool isAlliedForeign(cOrderUnit* target, sInteraction* self) {
    bool foreign;
    bool allied = armiesAreAllied(target->mArmy, self->mpController->mpOwnUnit->mArmy);
    foreign = false;
    bool usable = target->isManned() && allied;
    if (usable && target->mArmy != self->mpController->mpOwnUnit->getArmy()) {
        foreign = true;
    }
    return foreign;
}

// what carries the unit (bit 0 of mFlags2E8 set)
static inline cReflect* containerOf(cUnit* unit) {
    cObjectId id;
    id.mValue = unit->mContainerId;
    return findObject(id);
}

template <class L> static inline bool listIsEmpty(const L& l) { return l.mpFirst == l.mpEnd; }

cPlayerAim::cPlayerAim() : mObjectId(gNoObject[0]) {
    psCopyVec4(&mProbePosition, &gOrigin);
    mProbePosition.y = -1.0f;
    psCopyVec4(&mProbeNormal, &gAxisY);
    mProbeCellX = 0;
    mProbeCellZ = 0;
    mProbeColour[0] = gProbeColour[0];
    mProbeColour[1] = gProbeColour[1];
    mProbeColour[2] = gProbeColour[2];
    mProbeColour[3] = gProbeColour[3];
    mpProbeObject = 0;
    mProbeMask = 0xF;
    mProbeFlags = 0;
    mbFrozen = 0;
    mDecalSprite = -1;
    mSecondDecalSprite = -1;
    mbGroupPickPending = 0;
    mPickFrame = 0;
    mPickCount = 0;
    psCopyVec4(&mAimPoint, &gOrigin);
}

// a colour by channels
static inline void setColour(sU8Color& colour, u8 r, u8 g, u8 b, u8 a) {
    colour.r = r;
    colour.g = g;
    colour.b = b;
    colour.a = a;
}

// the second player has the green and blue colours swapped
extern "C" void aimInitForPlayer(cPlayerAim* self, cPlayerController* controller, int player) {
    self->mpController = controller;
    const int kinds[2] = {1, 2};
    self->mPlayerMask = kinds[player];
    aimSearchReset(self, controller, self->mPlayerMask);
    if (player == 0) {
        setColour(self->mColour130[0], 0x80, 0x80, 0x80, 0xFF);
        setColour(self->mColour130[1], 0x0F, 0xDC, 0x00, 0xFF);
        setColour(self->mColour130[2], 0x00, 0x1E, 0xD3, 0xFF);
        setColour(self->mColour130[3], 0xF0, 0xF0, 0x1E, 0xFF);
    } else {
        setColour(self->mColour130[0], 0x80, 0x80, 0x80, 0xFF);
        setColour(self->mColour130[1], 0x00, 0x1E, 0xD3, 0xFF);
        setColour(self->mColour130[2], 0x0F, 0xDC, 0x00, 0xFF);
        setColour(self->mColour130[3], 0xF0, 0xF0, 0x1E, 0xFF);
    }
    setColour(self->mColour140[0], 0xFF, 0x80, 0x00, 0xFF);
    setColour(self->mColour140[1], 0xFF, 0x00, 0x00, 0xFF);
}

cPlayerAim::~cPlayerAim() {
}

extern "C" void aimReset(cPlayerAim* self) {
    self->mpPicked = 0;
    self->mPickedClass = 0;
    self->mObjectId = gNoObject[0];
    self->mPickedHealth = 0.0f;
    self->mbHitPoint = 0;
    self->mbWaterPoint = 0;
    self->mpLockTarget = 0;
    self->mLockClass = 0;
    self->mpDecal = 0;
    self->mDecalAngle = 0.0f;
    self->mFlashFrames = 0;
    self->mDecalScale = 3.0f;
    psCopyVec4(&self->mDecalPos, &gOrigin);
    self->mDecalPos.y = -1.0f;
}

extern "C" void aimResetDecalScale(cPlayerAim* self) {
    self->mDecalScale = gPlayerSettings->DECAL_START_RADIUS;
}

extern "C" void aimSetFrozen(void* controls, int frozen) {
    cPlayerAim* self = static_cast<cPlayerAim*>(controls);
    self->mbFrozen = frozen;
    hudSetReticuleHidden(&self->mpController->self200(), frozen);
}

extern "C" void aimSetLocked(cPlayerAim* self, cOrderUnit* target) {
    if (target) {
        cOrderUnit* unit;
        cOrderUnit* picked = self->mpPicked;
        if (picked) {
            unit = self->mpController->mpOwnUnit;
            if (!unitOwnersAreHostile(NET_OBJECT(picked), NET_OBJECT(unit))) {
                bool flag = false;
                if (!picked->getSeats()) {
                    flag = true;
                } else if (carrierHasPassengerOfArmy(picked, unit->mArmy)) {
                    flag = true;
                }
                if (flag) {
                    cHUDUnitMarkerGroup* handle = cursorOf(self->mpController)->mpEntity->mpHandle->mpTarget;
                    if (handle) {
                        handle->hide();
                    }
                }
            }
        }
    } else {
        aimClearSearchMarks(self);
    }
    hudSetReticuleLocked(&self->mpController->self200(), target);
}

extern "C" int aimClearSearchMarks(cPlayerAim* self) {
    cClearPickedMarksVisitor visitor;
    visitListedObjects(&visitor);
    return 1;
}

// xyz length squared of a by-value helper's result
static inline f32 lengthSq3(const sVector4& v) {
    return psLengthSq3(&v);
}

// The query block of the aim's world queries: the nearest object hit along the aim's segment so far (its
// constructor is empty)
struct sAimHitQuery {
  f32 mBestDistance;
  u8 pad_04[4];
  sVector4 mOrigin;            // the segment start: objects behind it are skipped
  cWorldObject* mpHit;
  u8 pad_1C[4];
  sSegment mSegment;
  sVector4 mHitPoint;
  cOrderUnit* mpIgnore;         // the player's own unit
};

// keeps the nearest object the segment hits in front of its start (only picked destroyable objects when
// destroyableOnly is set); stops the walk once the segment has no length left
extern "C" int aimQueryKeepNearestHit(sWorldEntry* entry, sAimHitQuery* query, int destroyableOnly, f32 distance) {
    cWorldObject* owner = entry->mpOwner;
    if (owner && owner->getHitTestInterface() && owner != static_cast<cWorldObject*>(static_cast<cReflect*>(query->mpIgnore)) &&
        (!destroyableOnly || (owner->isKindOf(&cDestroyableObject::sClass) &&
                              (static_cast<cDestroyableObject*>(owner)->mPickFlags & 1)))) {
        sVector4 offset;
        assignVec4(&offset, psSub3(*(const sVector4*)owner->getBody()->mTransform[3], query->mOrigin));
        offset.w = 0.0f;
        sVector4 along = psSub3(query->mSegment.mEnd, query->mSegment.mStart);
        if (psDot3BFirst(&along, &offset) < 0.0f) {
            return 1;
        }
        if (distance < query->mBestDistance || !query->mpHit) {
            sVector4 point;
            if (owner->getHitTestInterface()->hitsSegment(&query->mSegment, entry, true, &point)) {
                query->mpHit = owner;
                query->mBestDistance = distance;
                psCopyVec4(&query->mHitPoint, &point);
            }
            if (lengthSq3(psSub3(query->mSegment.mStart, query->mSegment.mEnd)) < 0.01f) {
                return 0;
            }
        }
    }
    return 1;
}

// callbacks of the world query that walk the aim's hits (aimQueryKeepNearestHit with the flag set / clear)
extern "C" int aimQueryKeepNearestDestroyableHit(sWorldEntry* entry, sAimHitQuery* query, f32 distance) {
    return aimQueryKeepNearestHit(entry, query, 1, distance);
}

extern "C" int aimQueryKeepNearestAnyHit(sWorldEntry* entry, sAimHitQuery* query, f32 distance) {
    return aimQueryKeepNearestHit(entry, query, 0, distance);
}

// these members of the aim are a probe hit
static inline cProbeHit* aimProbeHitOf(cPlayerAim* aim) {
    return reinterpret_cast<cProbeHit*>(&aim->mProbePosition);
}

// the aim's point (out): the nearest of the aim's probe hit, the water surface and the nearest destroyable object
// along the segment, with the ground point past an object hit (mbGroundPoint) when the ground there is not much lower; then the
// nearest object nearer than that point; the target search last.
extern "C" void aimComputePoint(cPlayerAim* self, sVector4* out) {
    f32 reach;
    sAimHitQuery query;
    sWaterHit surface;
    sWaterHit water;
    vec4DefaultConstruct(&surface.mPosition);
    self->mPickedClass = 0;
    objectIdSetNone(&self->mObjectIdRef);
    self->mpLockTarget = 0;
    self->mPickedHealth = 0.0f;
    self->mLockClass = 0;
    if (!controllerStateSetGetCurrent()->aimGate()->mayAim(self, out)) {
        return;
    }
    cUnit* local = playerGetLocalUnit(reinterpret_cast<cPlayerControllerView*>(self->mpController));
    void* viewer = controllerGetCamera(reinterpret_cast<cPlayerController*>(unitGetPlayer(local)));
    if (cameraGetFlags(static_cast<cCamera*>(viewer)) & 8) {
        return;
    }
    self->mpPicked = 0;
    vec4DefaultConstruct(&water.mPosition);
    self->mbWaterPoint = waterIntersectSegmentFromAbove(getWorld(), aimGetSegment(self), &water);
    f32 waterDistance = 0.0f;
    f32 hitDistance = waterDistance;
    if (self->mbWaterPoint && self->mbHitPoint) {
        waterDistance = vec3SquaredLength(&vec3Sub(water.mPosition, aimGetSegment(self)->mStart));
        hitDistance = vec3SquaredLength(&vec3Sub(*probeHitGetPosition(aimProbeHitOf(self)), aimGetSegment(self)->mStart));
        if (waterDistance < hitDistance) {
            self->mbHitPoint = 0;
        } else {
            self->mbWaterPoint = 0;
        }
    }
    aimHitQueryConstruct(&query);
    segmentCopy(&query.mSegment, aimGetSegment(self));
    query.mBestDistance = 100000000.0f;
    query.mpHit = 0;
    vec4Copy(&query.mOrigin, &aimGetSegment(self)->mStart);
    query.mpIgnore = reinterpret_cast<cOrderUnit*>(playerGetLocalUnit(reinterpret_cast<cPlayerControllerView*>(self->mpController)));
    int hits = worldQueryTreesSegment(getWorld(), &aimGetSegment(self)->mStart, 8, (int (*)(void*, void*))aimQueryKeepNearestDestroyableHit, &query, 2);
    if (self->mbHitPoint || self->mbWaterPoint || hits > 0) {
        f32 best = 100000000.0f;
        if (controllerStateSetGetCurrent()->aimGate()->mayKeepHit(self)) {
            if (self->mbHitPoint) {
                best = hitDistance;
                vec4Copy(&self->mAimPoint, probeHitGetPosition(aimProbeHitOf(self)));
                self->mbGroundPoint = 0;
            } else if (self->mbWaterPoint) {
                best = waterDistance;
                vec4Copy(&self->mAimPoint, &water.mPosition);
                self->mbGroundPoint = 0;
            }
        }
        if (hits > 0 && query.mBestDistance < 100000.0f) {
            cGroundProbe probe(cGroundProbe::kOutOfLine);
            groundProbeConstruct(&probe);
            vec4Copy(&probe.mStart, &query.mHitPoint);
            probe.mStart.y = 50.0f + query.mSegment.mStart.y;
            probe.trace(0);
            if (!objectIdIsNone(reinterpret_cast<cObjectId*>(&probe.mObjectId)) ||
                (probeHitIsHit(&probe.mHit) && !probeHitIsFlag10Set(&probe.mHit))) {
                f32 drop = query.mSegment.mStart.y - probe.mStart.y;
                sVector4 along = vec3Sub(query.mSegment.mEnd, query.mSegment.mStart);
                f32 length = mathFastSqrt(query.mBestDistance);
                vec4Copy(&along, &vec4ScaleInto(*vec3Normalize(&along), length));
                if (fabsf(along.y) > 1e-8f) {
                    f32 run = drop * (mathFastSqrt(along.x * along.x + along.z * along.z) / along.y);
                    query.mBestDistance = drop * drop + run * run;
                }
                if (best > query.mBestDistance && query.mBestDistance < 100000.0f) {
                    sVector4 point;
                    __ct__8sVector4Fv(&point);
                    sVector4 direction = vec3Sub(query.mSegment.mEnd, query.mSegment.mStart);
                    reach = mathFastSqrt(query.mBestDistance);
                    vec4Copy(&direction, &vec4ScaleInto(*vec3Normalize(&direction), reach));
                    vec4Copy(&point, &vec3Add(query.mSegment.mStart, direction));
                    cGroundProbe groundProbe(cGroundProbe::kOutOfLine);
                    groundProbeConstruct(&groundProbe);
                    vec4Copy(&groundProbe.mStart, &point);
                    groundProbe.mStart.y = 50.0f + query.mSegment.mStart.y;
                    groundProbe.trace(0);
                    if (!(groundProbe.mStart.y < point.y - 0.05f)) {
                        self->mbGroundPoint = 1;
                        vec4Copy(&self->mAimPoint, &point);
                    } else {
                        self->mbHitPoint = 0;
                        self->mbWaterPoint = 0;
                    }
                }
            } else {
                self->mbHitPoint = 0;
                self->mbWaterPoint = 0;
            }
        }
    } else {
        self->mbHitPoint = 0;
        self->mbWaterPoint = 0;
    }
    self->mAimPointHeight = self->mAimPoint.y;
    int inWater = waterIntersectSegmentFromAbove(getWorld(), aimGetSegment(self), &surface);
    if (self->mbHitPoint && probeHitIsHit(aimProbeHitOf(self))) {
        vec4Copy(out, &self->mAimPoint);
    }
    if (self->mbWaterPoint) {
        vec4Copy(out, &water.mPosition);
    }
    if (inWater && surface.mPosition.y > aimGetSegment(self)->mEnd.y) {
        if (self->mbHitPoint) {
            sVector4 toPoint = vec3Sub(self->mAimPoint, aimGetSegment(self)->mStart);
            sVector4 toSurface = vec3Sub(surface.mPosition, aimGetSegment(self)->mStart);
            f32 pointDistance = vec3SquaredLength(&toPoint);
            if (vec3SquaredLength(&toSurface) < pointDistance) {
                vec4Copy(out, &surface.mPosition);
            }
        } else {
            vec4Copy(out, &surface.mPosition);
        }
    }
    segmentCopy(&query.mSegment, aimGetSegment(self));
    query.mBestDistance = vec3SquaredLength(&vec3Sub(*out, aimGetSegment(self)->mStart));
    query.mpHit = 0;
    vec4Copy(&query.mOrigin, &aimGetSegment(self)->mStart);
    worldQueryTreesSegment(getWorld(), &aimGetSegment(self)->mStart, 0xA1721FEB, (int (*)(void*, void*))aimQueryKeepNearestAnyHit, &query, 2);
    if (query.mpHit) {
        vec4Copy(out, &query.mHitPoint);
    }
    aimPickTargetByAngle(self);
}

extern "C" void aimTraceAimPoint(cPlayerAim* self, sVector4* out) {
    cPlayerController* controller = self->mpController;
    cOrderUnit* unit = controller->mpOwnUnit;
    void* object = controller->mpCamera;
    aimSearchReset(self, controller, aimOf(controller)->mPlayerMask);
    aimSearchSetSegment(self, static_cast<cOrderUnit*>(object), 0, 0, unit->getInfo()->mTargetingDistance);
    psCopyVec4(out, &self->mSegment.mEnd);
    self->mbHitPoint = worldIntersectSegment(gWorld, &self->mSegment.mStart, &self->mProbePosition);
    if (self->mbHitPoint) {
        psCopyVec4(out, &self->mProbePosition);
    }
}

extern "C" void aimPickTargetByAngle(cPlayerAim* self) {
    aimSearchTargets(self, 0x21C23, gPlayerSettings->FIND_TARGET_VIEW_ANGLE, self->mpController->mpOwnUnit, 0, &cUnit::aimScoreAngle, 1);
    cOrderUnit* picked = self->mpBestUnit;
    if (picked) {
        self->mpPicked = picked;
        self->mpLockTarget = picked;
        self->mObjectId = picked->mId;
    } else {
        aimSelectLockTarget(self, 0, 0);
        self->mpPicked = 0;
    }
}

extern "C" int aimIsPickedAllied(cPlayerAim* self) {
    cOrderUnit* picked = self->mpPicked;
    cOrderUnit* unit = self->mpController->mpOwnUnit;
    if (picked) {
        return unitArmiesAreEqualOrArmy5(unit, picked, 1);
    }
    return 0;
}

// the vector and id operators' out-of-line forms with the result in a temporary
static inline sVector4 differenceOf(const sVector4& a, const sVector4& b) {
    sVector4 r = vec3Sub(a, b);
    return r;
}

// the difference of two matrices' positions
static inline sVector4 positionDifference(const sMatrix* to, const sMatrix* from) {
    return differenceOf(to->mRow[3], from->mRow[3]);
}

// Room for a vector the out-of-line constructor fills (no constructor of its own)
struct sVecRoom {
    sVecRoom() {}
    f32 mWords[4];
};

// vec4Make hands its this back, which the copy reads
static inline const sVector4& makeIn(f32 x, f32 y, f32 z, f32 w, const sVecRoom& room = sVecRoom()) {
    return *((sVector4* (*)(const sVecRoom*, f32, f32, f32, f32))vec4Make)(&room, x, y, z, w);
}

// the aim's frame: the picked object's health, kind and id; the ground decal under the aim point, turning,
// flashing while mGouraudMapDiffuseScaleBright counts down and in the hostile colour over an enemy (its four corners on the ground, the water or
// a pickable destroyable object, when the SKU shows it); then the reticule's target: the controller's interaction lock,
// the picked object or the aim's lock (mpOtherPlayerUnit), each with its squared distance from the viewer, and the targeted id
extern "C" void aimUpdateDecalAndReticule(cPlayerAim* self) {
    void* viewer = controllerGetCamera(self->mpController);
    sU8Color colour;
    if (self->mpPicked) {
        self->mPickedHealth = self->mpPicked->part88().getHealthPercent() / 100.0f;
        self->mPickedClass = interactionClassifyUnitByArmyMasks(&static_cast<sUnitCommander&>(*self->mpController), self->mpPicked);
        cObjectId id;
        objectGetId(&id, reinterpret_cast<cUnit*>(self->mpPicked));
        objectIdAssign(&self->mObjectIdRef, &id);
    }
    if (self->mpDecal) {
        reinterpret_cast<cOwnedDecal*>(self->mpDecal)->releaseFor(self);
        self->mpDecal = 0;
    }
    colourU8DefaultConstruct(&colour);
    if (self->mpPicked) {
        u32 army = unitGetArmyColour(reinterpret_cast<cUnit*>(self->mpPicked));
        colourCopyU8(&colour, reinterpret_cast<sU8Color*>(&army));
    } else {
        colourCopyU8(&colour, aimGetColour(self, 0, 0));
    }
    int show = 0;
    s16 sprite;
    if (self->mFlashFrames) {
        self->mFlashFrames--;
        if (self->mFlashFrames % 6 < 3) {
            colourCopyU8(&colour, self->mbFlashHostile ? aimGetHostileColour(self, 0) : aimGetFriendlyColour(self, 0));
        }
        if (self->mpPicked) {
            vec4Copy(&self->mDecalPos, &objectGetMatrix(self->mpPicked->getBody())->mRow[3]);
        } else if (self->mbHitPoint || self->mbWaterPoint) {
            vec4Copy(&self->mDecalPos, &self->mAimPoint);
        }
        self->mDecalAngle += 0.1f;
        self->mDecalAngle = mathFmod(self->mDecalAngle, 6.2831855f);
        show = 1;
    } else if (self->mpPicked) {
        vec4Copy(&self->mDecalPos, &objectGetMatrix(self->mpPicked->getBody())->mRow[3]);
        self->mDecalAngle += 0.1f;
        self->mDecalAngle = mathFmod(self->mDecalAngle, 6.2831855f);
        if (playerGetLocalUnit(reinterpret_cast<cPlayerControllerView*>(self->mpController)) &&
            !unitOwnersAreAllied(NET_OBJECT(playerGetLocalUnit(reinterpret_cast<cPlayerControllerView*>(self->mpController))),
                                 NET_OBJECT(self->mpPicked))) {
            show = 1;
            colourCopyU8(&colour, aimGetHostileColour(self, 0));
        }
    } else if (self->mbHitPoint || self->mbWaterPoint) {
        vec4Copy(&self->mDecalPos, &self->mAimPoint);
        self->mDecalAngle += 0.1f;
        self->mDecalAngle = mathFmod(self->mDecalAngle, 6.2831855f);
    }
    if (interactionWantsHostileDecal(&static_cast<sInteraction&>(*self->mpController))) {
        colourCopyU8(&colour, aimGetHostileColour(self, 0));
        show = 1;
    }
    if (levelSettingsGetSkuSpecificData(levelSettingsGetInstance())->mbUseKWRevconsetup && show && !self->mbFrozen &&
        (sprite = self->mDecalSprite) != -1) {
        sQuad quad(1.414f * self->mDecalScale, self->mDecalAngle, &self->mDecalPos);
        sVector4 normals[5];
        sMatrix corners;
        matrixDefaultConstruct(&corners);
        __ct__8sVector4Fv(&normals[0]);
        __ct__8sVector4Fv(&normals[1]);
        __ct__8sVector4Fv(&normals[2]);
        __ct__8sVector4Fv(&normals[3]);
        __ct__8sVector4Fv(&normals[4]);
        corners.mRow[1].x = quad.mCorner[1].x;
        corners.mRow[1].z = quad.mCorner[1].y;
        corners.mRow[0].x = quad.mCorner[0].x;
        corners.mRow[0].z = quad.mCorner[0].y;
        corners.mRow[3].x = quad.mCorner[3].x;
        corners.mRow[3].z = quad.mCorner[3].y;
        corners.mRow[2].x = quad.mCorner[2].x;
        corners.mRow[2].z = quad.mCorner[2].y;
        if (self->mbGroundPoint) {
            for (int i = 0; i < 4; i++) {
                corners.mRow[i].y = self->mAimPointHeight;
                assignVector(&normals[i], makeIn(0.0f, 1.0f, 0.0f, 0.0f));
            }
            assignVector(&normals[4], makeIn(0.0f, 1.0f, 0.0f, 0.0f));
        } else {
            assignVector(&normals[4], makeIn(0.0f, 0.0f, 0.0f, 0.0f));
            cGroundProbe probe(cGroundProbe::kOutOfLine);
            groundProbeConstruct(&probe);
            sWaterHit water;
            vec4DefaultConstruct(&water.mPosition);
            for (int i = 0; i < 4; i++) {
                vec4Copy(&probe.mStart, &self->mDecalPos);
                probe.mStart.x = corners.mRow[i].x;
                probe.mStart.z = corners.mRow[i].z;
                vec4Copy(&water.mPosition, &self->mDecalPos);
                water.mPosition.x = corners.mRow[i].x;
                water.mPosition.z = corners.mRow[i].z;
                probe.trace(0);
                getGroundHeight(&water);
                sVector4* normal = &normals[i];
                cReflect* object = 0;
                if (!objectIdIsNone(reinterpret_cast<cObjectId*>(&probe.mObjectId))) {
                    object = objectFindById(reinterpret_cast<cObjectId*>(&probe.mObjectId));
                }
                if (object && object->isKindOf(destroyableObjectGetClass()) &&
                    (destroyableGetPickFlags(reinterpret_cast<cDestroyableObject*>(object)) & 1)) {
                    corners.mRow[i].y = probe.mStart.y;
                    vec4Copy(normal, &probe.mAim);
                } else if (water.mPosition.y > probeHitGetPosition(&probe.mHit)->y) {
                    corners.mRow[i].y = water.mPosition.y;
                    vec4Copy(normal, &water.mNormal);
                } else {
                    corners.mRow[i].y = probeHitGetPosition(&probe.mHit)->y;
                    vec4Copy(normal, &probe.mAim);
                }
                vec3AddInPlace(&normals[4], normal);
            }
            vec4Copy(&normals[4], vec3Normalize(&normals[4]));
        }
        self->mpDecal = decalCreateOnPoints(self, getWorld(), sprite, &corners, kDecalTexCorners, 0, normals, 0, 1, 1, 0);
        if (self->mpDecal) {
            decalSetColourOfOwner(self->mpDecal, self, &colour.r);
        }
    }
    sVector4 offset;
    __ct__8sVector4Fv(&offset);
    if (interactionCanUseCursor(&static_cast<sInteraction&>(*self->mpController))) {
        cOrderUnit* target = aimGetCursorTarget(aimOf(self->mpController));
        if (controllerGetActive(self->mpController) && target) {
            sMatrix* from = objectGetMatrix(static_cast<cOrderUnit*>(viewer)->getBody());
            assignVector(&offset, positionDifference(objectGetMatrix(target->getBody()), from));
            hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), target, (u32)vec3SquaredLength(&offset));
            cObjectId id;
            objectGetId(&id, reinterpret_cast<cUnit*>(target));
            targetedObjectSetId(&id);
            hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 0);
        } else if (aimHasEmptyTarget(self) && !self->mbFrozen) {
            hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 1);
            hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), 0, 0);
            cObjectId none;
            targetedObjectSetId(__ct__12cObjectIdRefFPCl(&none, gNoObject));
        } else {
            hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 0);
            hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), 0, 0);
            cObjectId none;
            targetedObjectSetId(__ct__12cObjectIdRefFPCl(&none, gNoObject));
        }
    } else if (self->mpPicked && !self->mbFrozen) {
        sMatrix* from = objectGetMatrix(static_cast<cOrderUnit*>(viewer)->getBody());
        assignVector(&offset, positionDifference(objectGetMatrix(self->mpPicked->getBody()), from));
        hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), self->mpPicked, (u32)vec3SquaredLength(&offset));
        cObjectId id;
        objectGetId(&id, reinterpret_cast<cUnit*>(self->mpPicked));
        targetedObjectSetId(&id);
        hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 0);
    } else if (aimHasEmptyTarget(self) && !self->mbFrozen) {
        hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 1);
        hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), 0, 0);
        cObjectId none;
        targetedObjectSetId(__ct__12cObjectIdRefFPCl(&none, gNoObject));
    } else if (self->mpLockTarget && !self->mbFrozen) {
        sMatrix* from = objectGetMatrix(static_cast<cOrderUnit*>(viewer)->getBody());
        assignVector(&offset, positionDifference(objectGetMatrix(self->mpLockTarget->getBody()), from));
        hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 0);
        hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), self->mpLockTarget, (u32)vec3SquaredLength(&offset));
        cObjectId none;
        targetedObjectSetId(__ct__12cObjectIdRefFPCl(&none, gNoObject));
    } else {
        hudSetReticuleStateOverride(&static_cast<sHUDFeedback&>(*self->mpController), 0);
        hudSetReticuleTarget(&static_cast<sHUDFeedback&>(*self->mpController), 0, 0);
        cObjectId none;
        targetedObjectSetId(__ct__12cObjectIdRefFPCl(&none, gNoObject));
    }
}

extern "C" void aimSelectLockTarget(cPlayerAim* self, cOrderUnit* object, tAimScore score) {
    cPlayerController* controller = self->mpController;
    if (!controller->interaction().mbCanUseCursor) {
        void* camera = controller->mpCamera;
        cOrderUnit* unit = controller->mpOwnUnit;
        self->mpLockTarget = 0;
        self->mLockClass = 0;
        aimSearchSetSegment(self, static_cast<cOrderUnit*>(camera), self->mpPicked, 1, unit->getInfo()->mTargetingDistance);
        aimSearchTargets(self, 0x21C23, gPlayerSettings->FIND_SECONDARY_TARGET_VIEW_ANGLE, self->mpController->mpOwnUnit, object, score, 0);
        if (self->mpBestUnit) {
            self->mpLockTarget = self->mpBestUnit;
        }
    } else {
        self->mpLockTarget = self->mTimer.mpTarget;
    }
}

// hands the reticule the object the aim locks on and its squared distance from the viewer (none while the
// controls are frozen or the lock is the picked object; with the interaction's mbCanUseCursor set, any live lock)
extern "C" void aimUpdateReticuleLock(cPlayerAim* self) {
    if (!self->mpController->interaction().mbCanUseCursor) {
        if (self->mpLockTarget) {
            self->mLockClass = interactionClassifyUnitByArmyMasks(&self->mpController->port(), self->mpLockTarget);
        }
        if (self->mpLockTarget && !self->mbFrozen && self->mpLockTarget != self->mpPicked) {
            cOrderUnit* viewer = viewerOf(self->mpController)->getBody();
            hudSetReticuleLockTarget(&self->mpController->self200(), self->mpLockTarget,
                                     (u32)lengthSq3(psSub3(self->mpLockTarget->getBody()->mPosition, viewer->mPosition)));
            return;
        }
    } else if (self->mpLockTarget && objectIsLive(reinterpret_cast<cObject*>(self->mpLockTarget))) {
        self->mLockClass = interactionClassifyUnitByArmyMasks(&self->mpController->port(), self->mpLockTarget);
        cOrderUnit* viewer = viewerOf(self->mpController)->getBody();
        hudSetReticuleLockTarget(&self->mpController->self200(), self->mpLockTarget,
                                 (u32)lengthSq3(psSub3(self->mpLockTarget->getBody()->mPosition, viewer->mPosition)));
        return;
    }
    hudSetReticuleLockTarget(&self->mpController->self200(), 0, 0);
}

extern "C" void aimShrinkDecalScale(cPlayerAim* self, f32 time) {
    f32 value, limit, diff;
    value = self->mDecalScale - time * gPlayerSettings->DECAL_RADIUS_FRAME_DECREMENT;
    self->mDecalScale = value;
    limit = gPlayerSettings->DECAL_START_RADIUS;
    diff = value - limit;
    self->mDecalScale = diff >= 0.0f ? value : limit;                   // difference-form clamp (fsel)
}

extern "C" cOrderUnit* aimFindObject(cPlayerAim* self) {
    if (self->mObjectId == gNoObject[0]) {
        return 0;
    }
    return static_cast<cOrderUnit*>(findObject(self->mObjectIdRef));
}

cAimUnitGroups::cAimUnitGroups() {
    mGroupCount = 0;
}

cAimUnitGroups::~cAimUnitGroups() {
}

int cControllerSet1AimGate::mayKeepHit(cPlayerAim* ctx) {
    return !ctx->mpController->mbSelectionActive;
}

int cControllerSet2AimGate::mayKeepHit(cPlayerAim* ctx) {
    return !ctx->mpController->mActive;
}

int cPointerAimGate::mayKeepHit(cPlayerAim* ctx) {
    return !ctx->mpController->mActive;
}

int cStickAimGate::mayKeepHit(cPlayerAim*) {
    return 1;
}

int cControllerAimGate::mayAim(cPlayerAim* ctx, sVector4* out) {
    aimTraceAimPoint(ctx, out);
    if (ctx->mpController->mActive) {
        if (ctx->mbHitPoint && !ctx->mpPicked && !ctx->mpController->mTimer.mpTarget) {
            psCopyVec4(out, &ctx->mProbePosition);
        }
        aimPickUnderPointer(ctx);
        return 0;
    }
    return 1;
}

int cPointerAimGate::mayAim(cPlayerAim* ctx, sVector4* out) {
    aimTraceAimPoint(ctx, out);
    if (ctx->mpController->mActive) {
        if (ctx->mbHitPoint && !ctx->mpPicked && !ctx->mpController->mTimer.mpTarget) {
            psCopyVec4(out, &ctx->mProbePosition);
        }
        aimPickUnderPointer(ctx);
        return 0;
    }
    return 1;
}

int cStickAimGate::mayAim(cPlayerAim* ctx, sVector4* out) {
    aimTraceAimPoint(ctx, out);
    return 1;
}

void cClearPickedMarksVisitor::visit(void* element) {
    cUnit* unit = static_cast<cUnit*>(element);
    unit->mPickedByPlayerMask = unit->mPickedByPlayerMask & ~3;
}

extern "C" sSegment* aimGetSegment(cAimTargetSearch* self) {
    return &self->mSegment;
}

// empty
extern "C" void colourU8DefaultConstruct(sU8Color*) {
}

extern "C" void colourCopyU8(sU8Color* dst, const sU8Color* src) {
    *dst = *src;
}

// empty
extern "C" void aimHitQueryConstruct(void*) {
}

// the two points as one 32-byte copy
extern "C" void segmentCopy(sSegment* dst, const sSegment* src) {
    psCopyVec4x2(dst, src);
}

extern "C" void objectIdSetNone(cObjectId* id) {
    id->mValue = gNoObject[0];
}

extern "C" void objectIdAssign(cObjectId* dst, const cObjectId* src) {
    dst->mValue = src->mValue;
}

extern "C" int objectIdIsNone(const cObjectId* id) {
    return id->mValue == gNoObject[0];
}

extern "C" void* controllerGetCamera(cPlayerController* controller) {
    return controller->mpCamera;
}

extern "C" int controllerGetActive(cPlayerController* controller) {
    return controller->mActive;
}

// empty (the hit's position is its first member)
extern "C" sVector4* probeHitGetPosition(cProbeHit* hit) {
    return &hit->mPosition;
}

extern "C" bool probeHitIsHit(const cProbeHit* hit) {
    return hit->isHit();
}

extern "C" bool probeHitIsFlag10Set(const cProbeHit* hit) {
    return (hit->mFlags >> 4) & 1;
}

// MSL's fabsf
extern "C" f32 fabsf(f32 x) {
    return fabsFloat(x);
}

extern "C" f32 mathFmod(f32 x, f32 y) {
    return fmod(x, y);
}

extern "C" sU8Color* aimGetColour(cPlayerAim* self, int a, int b) {
    return &(&self->mColour130[a])[b];
}

extern "C" sU8Color* aimGetHostileColour(cPlayerAim* self, int) {
    return &self->mColour140[1];
}

extern "C" sU8Color* aimGetFriendlyColour(cPlayerAim* self, int) {
    return &self->mColour140[0];
}

extern "C" cOrderUnit* aimGetCursorTarget(cAimTargetSearch* self) {
    return self->mTimer.mpTarget;
}

extern "C" int aimHasEmptyTarget(cPlayerAim* self) {
    return aimIs170WithoutPick(self);
}

extern "C" u32 interactionWantsHostileDecal(sInteraction* self) {
    return self->mbHostileDecal;
}

extern "C" int interactionCanUseCursor(sInteraction* self) {
    return self->mbCanUseCursor;
}

extern "C" cSKUSpecificData* levelSettingsGetSkuSpecificData(cLevelSettings* settings) {
    return settings->mpSkuSpecificData;
}

extern "C" cLevelSettings* levelSettingsGetInstance() {
    return gLevelSettings;
}

// empty
extern "C" void matrixDefaultConstruct(sMatrix*) {
}

extern "C" void targetedObjectSetId(const cObjectId* id) {
    gTargetedObjectId = id->mValue;
}

extern "C" void __ct__14sUnitCommanderFv(sUnitCommander*) {
}

extern "C" sUnitCommander* __dt__14sUnitCommanderFv(sUnitCommander* self, int flag) {
    if (self != 0 && flag > 0) {
        operator delete(self);
    }
    return self;
}

extern "C" void controllerPortSetController(sUnitCommander* self, cPlayerController* controller) {
    self->mpController = controller;
}

extern "C" int interactionClassifyUnitByArmyMasks(sUnitCommander* self, cOrderUnit* unit) {
    u32 mask = controllerPortGetArmyMask(self);
    u32 kind = unitGetKindMask(UNIT_OBJECT(unit));
    if (kind & mask) {
        return 1;
    }
    mask = controllerPortGetAllegianceKinds(self);
    kind = unitGetKindMask(UNIT_OBJECT(unit));
    if (kind & mask) {
        return 3;
    }
    mask = controllerPortGetAllegianceMask(self);
    kind = unitGetKindMask(UNIT_OBJECT(unit));
    if (kind & mask) {
        return 2;
    }
    return 0;
}

extern "C" u32 controllerPortGetArmyMask(sUnitCommander* self) {
    return unitGetArmyMask(self->mpController->mpOwnUnit);
}

extern "C" u32 controllerPortGetAllegianceKinds(sUnitCommander* self) {
    return unitGetAllegianceKinds(self->mpController->mpOwnUnit, 0);
}

extern "C" u32 controllerPortGetPreferredKinds(sUnitCommander* self) {
    return controllerPortGetArmyMask(self) | controllerPortGetAllegianceKinds(self);
}

extern "C" u32 controllerPortGetAllegianceMask(sUnitCommander* self) {
    return unitGetAllegianceMask(self->mpController->mpOwnUnit);
}

inline cEnterCapturePointOrderMessage::cEnterCapturePointOrderMessage() {}

inline cEnterVehicleOrderMessage::cEnterVehicleOrderMessage() : mbSummoned(0), mTime(0.0f) {}

extern "C" int controllerPortOrderUnitToEnter(sUnitCommander* port, cOrderUnit* unit, cOrderUnit* target, bool a, bool b) {
    if (target->isKindOf(&cCapturePoint::sClass)) {
        cEnterCapturePointOrderMessage event;
        event.mpOwner = reinterpret_cast<cOrderOwner*>(port->mpController->mpOwnUnit);
        event.mpTarget = target;
        event.mTime = 5.0f;
        event.mFlag11 = b;
        event.mFlag10 = 1;
        msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId));
    } else {
        cEnterVehicleOrderMessage event;
        event.mpOwner = reinterpret_cast<cOrderOwner*>(port->mpController->mpOwnUnit);
        event.mpTarget = target;
        event.mbSummoned = a;
        event.mTime = 1.0f;
        event.mFlag11 = b;
        event.mFlag10 = 1;
        msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId));
    }
    return 1;
}

inline cStopAndGuardOrderMessage::cStopAndGuardOrderMessage() : mPos(gOrigin), mScale(0.0f) {}

extern "C" int controllerPortOrderUnitToGuard(sUnitCommander* port, cOrderUnit* unit, cOrderUnit* object) {
    cStopAndGuardOrderMessage event;
    event.mpOwner = reinterpret_cast<cOrderOwner*>(port->mpController->mpOwnUnit);
    event.mpTarget = object;
    event.mFlag10 = 1;
    msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId));
    unit->setOrderPointObject(object);
    return 1;
}

// the unit type's icon (eSpriteIndex) is the given one
static inline bool unitIconIs(cOrderUnit* unit, s32 icon) {
    return unit->getInfo()->unitIcon == icon;
}

inline cLandOrderMessage::cLandOrderMessage() : mPos(gOrigin), mbUnloadPassengers(0), mRadius(20.0f), mHeading(-1) {}   // as scriptBindings (LandAirUnit)

// orders the unit to the point: an air vehicle with icon 0x60 lands there when bit 2 of flags is set (a land order),
// anything else moves there with its defensive radius (a stop-and-guard order); then the unit's own move (slot 281)
extern "C" int interactionOrderUnitToPoint(sUnitCommander* port, cOrderUnit* unit, sVector4* position, int flags) {
    if (unit->isKindOf(&cAirVehicle::sClass) && (flags & 4) && unitIconIs(unit, 0x60)) {
        cLandOrderMessage event;
        event.mbUnloadPassengers = 1;
        psCopyVec4(&event.mPos, position);
        event.mFlag11 = 0;
        event.mFlag10 = 1;
        msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gLandOrderMessageTypeIdGuard, gLandOrderMessageTypeId));
    } else {
        cStopAndGuardOrderMessage event;
        event.mpOwner = reinterpret_cast<cOrderOwner*>(port->mpController->mpOwnUnit);
        psCopyVec4(&event.mPos, position);
        event.mFlag10 = 1;
        event.mScale = unit->getInfo()->mDefensiveRadius;
        msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId));
    }
    unit->setOrderPointPosition(position);
    return 1;
}

inline cFollowObjectOrderMessage::cFollowObjectOrderMessage() : mTime(-1.0f) {}

// a unit in a vehicle seat that is not locked is first told to get out towards the player's unit (an exit-carrier
// message with the offset), then every unit is told to follow the player's unit (a follow order)
extern "C" int interactionOrderUnitToFollow(sUnitCommander* port, cOrderUnit* unit, bool flag, int) {
    if (unit->mFlags2E8 & 1) {
        cOrderUnit* container = static_cast<cOrderUnit*>(containerOf(UNIT_OBJECT(unit)));
        if (container) {
            if (seatIsLocked(reinterpret_cast<sSeat*>(container->getSeat(unit->mSeatIndex)))) {
                return 0;
            }
            cOrderUnit* own = port->mpController->mpOwnUnit;
            sVector4 offset = psSub3(own->getBody()->mPosition, unit->getBody()->mPosition);
            cExitCarrierMessage event(&offset.x, 1.0f, false, 0.0f, 1);
            event.mFlag10 = 1;
            event.mpOwner = reinterpret_cast<cOrderOwner*>(own);
            event.send(&static_cast<cMsgQueue&>(*UNIT_OBJECT(unit)));
        }
    }
    cFollowObjectOrderMessage event;
    event.mpTarget = port->mpController->mpOwnUnit;
    event.mTime = unit->getFollowDistance();
    event.mpOwner = 0;
    event.mFlag10 = flag;
    msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId));
    return 1;
}

inline cBoardRequestMessage::cBoardRequestMessage() : mpPlayerController(0), mpResult(0) {}

extern "C" int controllerPortAskDriverToBoard(sUnitCommander* port, cOrderUnit* object) {
    if (object->isKindOf(&cCapturePoint::sClass)) {
        capturePointNotifyOccupants(reinterpret_cast<cCapturePoint*>(object), 0);
    } else if (!seatIsLocked(object->getSeats()->getSeat(0))) {
        int result = 0;
        cBoardRequestMessage question;
        question.mpOwner = reinterpret_cast<cOrderOwner*>(port->mpController->mpOwnUnit);
        question.mpPlayerController = reinterpret_cast<int>(port->mpController);   // carrierAskDriverToBoard's argument (an int in cBoardRequestMessage.h)
        question.mpResult = &result;
        msgQueueDispatch(object->mMessages, &question, getEventTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId));
        return *question.mpResult;
    }
    return 2;
}

void* cBoardRequestMessage::create(cOrderUnit*, void*) const {
    return 0;
}

void cBoardRequestMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId));
}

extern "C" int canUseCursor() {
    if (gGame.mbFrontend) {
        return 1;
    }
    return !padIsDevType3(gPlayerViews[0]->mpHandle);
}

// cSprite's rotation setter, inline (as cDetectMarker)
static inline void setRotation(cSprite* sprite, const sVec2& rotation) {
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~SPRPROP_ROTATED;
    } else {
        sprite->mFlags |= SPRPROP_ROTATED;
    }
}

static inline void setColour(cSprite* sprite, sU8Color colour) {
    sprite->mColour = colour;
}

// draws the pointer (HUD widget 0x80) where it is, turned by the remote's roll
extern "C" void guiDrawPointer() {
    cHUD* hud = hudGetByPlayerIndex(0);
    if (hud && !hudIsMapMenuOpen(hud)) {
        cSprite* sprite = hud->getWidget(0x80);
        if (sprite) {
            sU8Color colour;
            colour.r = gProbeColour[0];
            colour.g = gProbeColour[1];
            colour.b = gProbeColour[2];
            colour.a = gProbeColour[3];
            sprite->mPos = gPointerPosition;
            f32 roll = padGetCursorRoll();
            sVec2 rotation;
            rotation.x = sin(roll);
            rotation.y = cos(roll);
            setRotation(sprite, rotation);
            setColour(sprite, colour);
            sprite->draw(0, 0, 0);
        }
    }
}

extern "C" f32 padGetCursorRoll() {
    void* handle = gPlayerViews[gPlayerControllers->mpPlayer[0]->mPlayerIndex]->mpHandle;
    f32 x = padReadInput(handle, 14) - 50.0f;
    f32 y = padReadInput(handle, 15) - 50.0f;
    f32 length = psSqrtNewton(y * y + x * x);
    f32 angle;
    if (y > 0.0f) {
        angle = 6.2831855f - (f32)acos(x / length);
    } else {
        angle = (f32)acos(x / length);
    }
    return angle;
}

// the smaller of a and b (as minSelect), the difference b - a left in the caller's d
static inline f32 minSelectWithDifference(f32 a, f32 b, f32& d) {
    d = b - a;
    return d >= 0.0f ? a : b;
}

// moves the pointer with the stick (the Wii remote's pointer when the player uses one)
extern "C" void guiUpdatePointer() {
    cPlayerControllerView* player = gPlayerControllers->mpPlayer[0];
    void* handle = gPlayerViews[player->mPlayerIndex]->mpHandle;
    if (!player->mbCanUseCursor) {
        if (gGame.mbFrontend) {
            f32 dx;
            f32 dy;
            gPointerPosition.x = gPointerStickSpeed * (padReadInput(handle, 0x2B) - 50.0f) + gPointerPosition.x;
            gPointerPosition.y = gPointerStickSpeed * (padReadInput(handle, 0x2C) - 50.0f) + gPointerPosition.y;
            gPointerPosition.x = maxSelect(gPointerPosition.x, 32.0f);
            gPointerPosition.x = minSelectWithDifference(gPointerPosition.x, 608.0f, dx);
            gPointerPosition.y = maxSelect(gPointerPosition.y, 48.0f);
            gPointerPosition.y = minSelectWithDifference(gPointerPosition.y, 432.0f, dy);
        }
    } else {
        gPointerButtonDown = padReadInput(handle, 0) > 50.0f;
        gPointerPosition = controllerReadPointer(player);
    }
}

extern "C" int guiIsPointInsideRect(const sVec2* min, const sVec2* max) {
    if (gPointerPosition.x < min->x || gPointerPosition.x > max->x || gPointerPosition.y < min->y || gPointerPosition.y > max->y) {
        return 0;
    }
    return 1;
}

extern "C" int guiIsPointInsideEnabledBounds(const sGUIBounds* bounds) {
    int inside = 0;
    if (bounds->mEnabled) {
        if (guiIsPointInsideRect(&bounds->min, &bounds->max)) {
            inside = 1;
        }
    }
    return inside;
}

extern "C" int guiUpdateBoundsHit(sGUIBounds* bounds) {
    if (canUseCursor() && bounds->mEnabled && guiIsPointInsideRect(&bounds->min, &bounds->max)) {
        bounds->mHit = 1;
    } else {
        bounds->mHit = 0;
    }
    return bounds->mHit;
}

void cAimSearchVisitor::visit(void* element) {
    aimSearchScoreUnit(mpAim, static_cast<cOrderUnit*>(element));
}

void cAimPointerVisitor::visit(void* element) {
    sWordPair pair = *reinterpret_cast<const sWordPair*>(&mPointerX);   // the two words copied as one pair
    aimPointerConsiderUnit(mpAim, static_cast<cOrderUnit*>(element), &pair);
}

cAimTargetSearch::cAimTargetSearch() {
    mTimer.mpTarget = 0;
    mTimer.mTime = 0.0f;
    mTimer.mFlag = 0;
    mpPlayerController = 0;
    mBestUnitTime = 0.0f;
    mpBestUnit = 0;
    mpSearcher = 0;
    mpExcludedObject = 0;
    mpPrimaryTarget = 0;
    mBestAngleScore = 1000000000000.0f;
    mBestScore = 1000000000000.0f;
    mBestDistanceSq = 1000000000000.0f;
}

extern "C" void aimSearchReset(cAimTargetSearch* self, cPlayerController* controller, int value) {
    self->mpPlayerController = controller;
    self->mMarkMask = value;
    aimSearchClearCloseUnitTaken(self);
}

// the view of the controller's player (none past the local views)
static inline cViewer* playerViewOf(cPlayerController* controller) {
    if ((u32)controller->mPlayerIndex < gNumLocalViews) {
        return gLocalViews[controller->mPlayerIndex];
    }
    return 0;
}

// the aim direction along the view's ray through the screen point, normalised (zero when it is shorter than 1e-6)
static inline void aimAlongScreenRay(cAimTargetSearch* self, cViewer* view, sVec2* point, sSegment* ray) {
    viewMakeRayFromScreenPoint(view, point, ray);
    sVector4* direction = &self->mAimDirection;
    direction->x = ray->mEnd.x - ray->mStart.x;
    direction->y = ray->mEnd.y - ray->mStart.y;
    direction->z = ray->mEnd.z - ray->mStart.z;
    f32 length = vecLength(direction);
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        direction->x *= inverse;
        direction->y *= inverse;
        direction->z *= inverse;
    } else {
        direction->x = direction->y = direction->z = 0.0f;
    }
}

// the search's segment: from 2 units ahead of the viewer along the aim direction, range long; the direction is
// the viewer's forward, or (with the interaction's mbCanUseCursor set) the view's ray through the pointer, through the screen
// centre instead when the player's character shows above the pointer
extern "C" void aimSearchSetSegment(cAimTargetSearch* self, cOrderUnit* viewer, cOrderUnit* target, int flag, f32 range) {
    psCopyVec4(&self->mAimDirection, &viewer->getBody()->mForward);
    cPlayerController* controller = self->mpPlayerController;
    if (controller && controller->interaction().mbCanUseCursor) {
        cViewer* view = playerViewOf(controller);
        if (view) {
            sVec2 point = controllerGetPointer(controller);
            point.x /= 640.0f;
            point.y /= 480.0f;
            sSegment ray;
            aimAlongScreenRay(self, view, &point, &ray);
            if (self->mpPlayerController->mpOwnUnit->isKindOf(&cCharacter::sClass)) {
                cOrderUnit* own = self->mpPlayerController->mpOwnUnit;
                sVector4 position;
                position.x = own->mPosition.x;
                position.y = own->mPosition.y;
                position.z = own->mPosition.z;
                position.w = own->mPosition.w;
                viewProjectPointToScreen(playerViewOf(self->mpPlayerController), &position);
                position.y /= 480.0f;
                if (position.y < point.y) {
                    point.x = 0.5f;
                    point.y = 0.5f;
                    aimAlongScreenRay(self, view, &point, &ray);
                }
            }
        }
    }
    self->mpViewer = viewer;
    self->mpPrimaryTarget = reinterpret_cast<u32>(target);
    psCopyVec4(&self->mSegment.mStart, &viewer->getBody()->mPosition);
    self->mSegment.mStart.w = 0.0f;
    self->mSegment.mStart.x = 2.0f * self->mAimDirection.x + self->mSegment.mStart.x;
    self->mSegment.mStart.y = 2.0f * self->mAimDirection.y + self->mSegment.mStart.y;
    self->mSegment.mStart.z = 2.0f * self->mAimDirection.z + self->mSegment.mStart.z;
    self->mLength = range;
    scaleVector(&self->mSegment.mEnd, &self->mAimDirection, range);
    psAddVec3To(&self->mSegment.mEnd, &viewer->getBody()->mPosition);
    self->mbSkipMarkedUnits = flag;
}

// every listed object to it; with nothing picked but candidates seen (mSkippedMarkedCount) aimClearSearchMarks
// runs and the list is walked again; with the interaction's mbCanUseCursor set, aimPickUnderPointer runs instead
extern "C" void aimSearchTargets(cAimTargetSearch* self, u32 mask, f32 range, cOrderUnit* unit, cOrderUnit* object,
                            tAimScore score, int flag) {
    if (unitHasBuildingGroupType(UNIT_OBJECT(unit)) && unit->getSeats()->getSeatUnit(0)) {
        self->mpSearcher = reinterpret_cast<cOrderUnit*>(unit->getSeats()->getSeatUnit(0));
    } else {
        self->mpSearcher = unit;
    }
    self->mRange = range;
    self->mMask = mask;
    self->mpExcludedObject = object;
    self->mScore = score;
    self->mpBestUnit = 0;
    self->mBestAngleScore = 1000000000000.0f;
    self->mBestScore = 1000000000000.0f;
    self->mBestDistanceSq = 1000000000000.0f;
    self->mSkippedMarkedCount = 0;
    self->mbPrimarySearch = flag;
    self->mTanRange = tan(range);
    if (!self->mpPlayerController->interaction().mbCanUseCursor) {
        cAimSearchVisitor visitor;
        visitor.mpAim = self;
        visitListedObjects(&visitor);
        if (!self->mpBestUnit && self->mSkippedMarkedCount > 0) {
            aimClearSearchMarks(aimOf(self->mpPlayerController));
            visitListedObjects(&visitor);
        }
    } else {
        aimPickUnderPointer(self);
    }
}

extern "C" void aimSearchUnmarkUnit(cAimTargetSearch* self, cUnit* unit) {
    if (!self->mbSkipMarkedUnits) {
        return;
    }
    unit->mPickedByPlayerMask &= ~self->mMarkMask;
}

// the unit's recent hit timer
static inline f32 recentHitTimerOf(const cOrderUnit* unit) { return unit->mRecentHitTimer; }

// whether the search may take the unit: not one it keeps out (the searching unit, the search's object),
// targetable, not an invisible enemy the searcher cannot detect, alive, of a kind in the mask, in no seat, not the
// searcher's container, active, not a submerged enemy submarine (unless the searcher is of kind 7 / 8), and for a capture
// point (or a building handing one over) one that can be captured; the refusals after the health test clear the unit's
// aim bits
extern "C" int aimSearchMayTakeUnit(cAimTargetSearch* self, cOrderUnit* unit) {
    if (unit == self->mpViewer || unit == self->mpSearcher || unit == self->mpExcludedObject) {
        return 0;
    }
    if (unit->getInfo()->mNonTargetable) {
        return 0;
    }
    if (unit->mbInvisible && !unitCanDetectInvisOf(UNIT_OBJECT(self->mpSearcher), UNIT_OBJECT(unit)) &&
        unitIsHostileTo(self->mpSearcher, unit)) {
        return 0;
    }
    if (!objectIsLive(reinterpret_cast<cObject*>(unit)) || unit->part88().getHealth() <= 0.0f) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if (!unit->State) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if (!(self->mMask & unitGetKindMask(UNIT_OBJECT(unit)))) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if ((unit->mFlags2E8 & 3) == 1) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if (unit == static_cast<cOrderUnit*>(containerOf(UNIT_OBJECT(self->mpSearcher)))) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if (unit->mbIgnoredByPlayer) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if (!unitIsActive(UNIT_OBJECT(unit))) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    bool kind7 = self->mpSearcher->getGroupType() == 7;
    bool kind8 = self->mpSearcher->getGroupType() == 8;
    if (!kind7 && !kind8 && unit && unit->getGroupType() == 8 && unitIsHostileTo(unit, self->mpSearcher) &&
        static_cast<cWaterVehicle*>(UNIT_OBJECT(unit))->mSubmerged > 0.9f && recentHitTimerOf(unit) == 0.0f) {
        return 0;
    }
    if (unit->isKindOf(&cCapturePoint::sClass) && !capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(unit))) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    if (unit->isKindOf(&cBuildingImp::sClass)) {
        cOrderUnit* handed = unit->getControlTarget();
        if (handed->isKindOf(&cCapturePoint::sClass) && handed &&
            (!handed->State || !capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(handed)))) {
            aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
            return 0;
        }
    }
    return 1;
}

// value, or least when it is below it
static inline f32 atLeast(f32 value, f32 least) {
    f32 d = value - least;
    if (d < 0.0f) {
        value = least;
    }
    return value;
}

// the vector normalised in place (zero when it is shorter than 1e-6); the squared length through psLengthSq3Keep
static inline void normalise3(sVector4* v) {
    f32 length = vecLength(v);
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        v->x *= inverse;
        v->y *= inverse;
        v->z *= inverse;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
}

// scores a unit the search takes (aimSearchMayTakeUnit): its aim point within the search's (or its own alternate) range,
// in front of the viewer; the screen distance from the pointer less half the unit's projected width is the score
// (aimSearchConsiderCloseUnit / aimSearchConsiderUnitAtRange compare it, with the squared range as the second key); with mbSkipMarkedUnits set a unit already marked
// with the aim's bits only counts as a candidate (mSkippedMarkedCount)
extern "C" void aimSearchScoreUnit(cAimTargetSearch* self, cOrderUnit* unit) {
    if (!aimSearchMayTakeUnit(self, unit) || !self->mpSearcher || !unit) {
        return;
    }
    if (!self->mpPlayerController) {
        return;
    }
    // physics_calls.h's view of (sUnitTuning**); slot 94 takes the weapon
    cAttachedWeapon* weapon = reinterpret_cast<cAttachedWeapon*>(unitSelectWeapon(PHYSICS_OBJECT(self->mpPlayerController->mpOwnUnit), 1));
    f32 distanceSq;
    sVector4 aimPoint;
    unit->getBody()->getAimPoint(&aimPoint, weapon, 0);
    sVector4 fromViewer = psSub3(aimPoint, viewerOf(self->mpPlayerController)->mPosition);
    sVector4 offset = psSub3(aimPoint, self->mpSearcher->mPosition);
    f32 range = self->mLength;
    psCopyVec4(&self->mViewForward, &viewerOf(self->mpPlayerController)->mForward);
    distanceSq = fabsFloat(psLengthSq3(&offset));
    if (unit->getInfo()->mAlternateTargetRange > 0.0f) {
        range = unit->getInfo()->mAlternateTargetRange;
    }
    if (distanceSq > range * range) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return;
    }
    sVector4 screen;
    f32 extent[4];
    sVector4 sphere;
    psCopyVec4(&sphere, &aimPoint);
    sphere.w = unit->getBoundingRadius();
    psCopyVec4(&screen, &sphere);
    cViewer* view = playerViewOf(self->mpPlayerController);
    viewGetSphereScreenRect(view, &sphere, extent);
    f32 halfWidth = 0.5f * (extent[2] - extent[0]);
    viewProjectPointToScreen(view, &screen);
    screen.x -= controllerGetPointer(self->mpPlayerController).x;
    screen.y -= controllerGetPointer(self->mpPlayerController).y;
    if (!self->mpPlayerController->mbLookModifierHeld) {
        screen.y *= 0.41667f;
    } else {
        screen.x *= 0.46875f;
    }
    sVec2 apart = {screen.x, screen.y};
    f32 apartSq = apart.x * apart.x + apart.y * apart.y;
    f32 clamped = atLeast(fabsFloat(apartSq) - halfWidth, 0.0f);
    normalise3(&offset);
    if (psDot3(&self->mViewForward, &offset) < 0.0f) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return;
    }
    if (unitOwnersAreAllied(NET_OBJECT(unit), NET_OBJECT(self->mpSearcher)) && !unitArmiesAreEqualOrArmy5(unit, self->mpSearcher, 1)) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return;
    }
    if (self->mbSkipMarkedUnits && (unit->mPickedByPlayerMask & self->mMarkMask)) {
        self->mSkippedMarkedCount++;
        return;
    }
    if (self->mbPrimarySearch) {
        aimSearchConsiderCloseUnit(self, clamped, distanceSq, unit);
    } else {
        aimSearchConsiderUnitAtRange(self, clamped, distanceSq, unit);
    }
}

extern "C" void aimSearchConsiderCloseUnit(cAimTargetSearch* self, f32 range, f32 other, cOrderUnit* unit) {
    f32 limit;
    if (unitOwnersAreHostile(NET_OBJECT(unit), NET_OBJECT(self->mpSearcher))) {
        limit = 2500.0f;
    } else {
        limit = 16.0f;
    }
    if (range < limit) {
        if (aimSearchConsiderUnit(self, range, other, unit, 1)) {
            self->mbCloseUnitTaken = 1;
        }
    }
}

// the search's handling of a unit at a squared range: under 16 it is taken at once (mbCloseUnitTaken when it was); under
// 22500 (150 units) it is considered unless the picked object (the viewed one, mpPrimaryTarget, else mpBestUnit) and the searcher make
// it a friend to skip; farther, it is skipped. Not while the interaction part holds the controls (mbCanUseCursor)
extern "C" void aimSearchConsiderUnitAtRange(cAimTargetSearch* self, f32 range, f32 other, cOrderUnit* unit) {
    if (self->mpPlayerController->interaction().mbCanUseCursor) {
        return;
    }
    if (range < 16.0f) {
        if (aimSearchConsiderUnit(self, range, other, unit, 1)) {
            self->mbCloseUnitTaken = 1;
        }
    } else if (range < 22500.0f) {
        cOrderUnit* picked = self->mpPrimaryTarget ? reinterpret_cast<cOrderUnit*>(self->mpPrimaryTarget) : self->mpBestUnit;
        if (!picked) {
            aimSearchConsiderUnit(self, range, other, unit, 1);
        } else {
            if (self->mbCloseUnitTaken) {
                if (!unitOwnersAreHostile(NET_OBJECT(picked), NET_OBJECT(unit))) {
                    aimSearchConsiderUnit(self, range, other, unit, 1);
                } else {
                    aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
                }
            } else if (unitOwnersAreHostile(NET_OBJECT(picked), NET_OBJECT(self->mpSearcher))) {
                if (!unitOwnersAreHostile(NET_OBJECT(unit), NET_OBJECT(self->mpSearcher))) {
                    aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
                } else {
                    aimSearchConsiderUnit(self, range, other, unit, 1);
                }
            } else {
                aimSearchConsiderUnit(self, range, other, unit, 1);
            }
        }
    } else {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
    }
}

// the pick of aimSearchConsiderUnit: the unit, when the check passes
static inline int searchPick(cAimTargetSearch* self, cOrderUnit* unit, f32 range, f32 other, int check) {
    if (check && !unitIsAimableByPlayer(unit, self->mpPlayerController, 1)) {
        aimSearchUnmarkUnit(self, UNIT_OBJECT(unit));
        return 0;
    }
    self->mpBestUnit = unit;
    self->mBestScore = range;
    self->mBestDistanceSq = other;
    self->mBestUnitTime = 0.0f;
    return 1;
}

// equal range: the lower second key
extern "C" int aimSearchConsiderUnit(cAimTargetSearch* self, f32 range, f32 other, cOrderUnit* unit, int check) {
    if (range < self->mBestScore) {
        return searchPick(self, unit, range, other, check);
    }
    if (range == self->mBestScore && other <= self->mBestDistanceSq) {
        return searchPick(self, unit, range, other, check);
    }
    return 0;
}

extern "C" void aimSearchClearCloseUnitTaken(cAimTargetSearch* self) {
    self->mbCloseUnitTaken = 0;
}

extern "C" int worldQueryIsClearOrTargetHit(cAimTargetSearch*, const sVector4* from, cOrderUnit* object, cOrderUnit* owner, cOrderUnit* target, u32 mask) {
    u8 scratch[0x40];
    sWorldQueryRecord query;
    query.mpIgnoreA = object;
    query.mpIgnoreB = target;
    query.mpFrom = from;
    query.mpHit = 0;
    query.mpScratch = scratch;
    query.mRange = 100000000.0f;
    query.mFlag = 1;
    query.mpSearcher = owner;
    worldQueryTreesSegment(gWorld, from, mask & ~COL_INFANTRY, (int (*)(void*, void*))worldQueryKeepNearestHitUnit, &query, 3);
    if (query.mpHit && query.mpHit != target) {
        return 0;
    }
    return 1;
}

extern "C" cOrderUnit* worldQueryFindHitUnit(cAimTargetSearch*, const sVector4* from, cOrderUnit* object, cOrderUnit* owner, u32 mask) {
    u8 scratch[0x40];
    sWorldQueryRecord query;
    query.mpFrom = from;
    query.mpHit = 0;
    query.mpIgnoreA = object;
    query.mpIgnoreB = 0;
    query.mpScratch = scratch;
    query.mRange = 100000000.0f;
    query.mFlag = 1;
    query.mpSearcher = owner;
    worldQueryTreesSegment(gWorld, from, mask, (int (*)(void*, void*))worldQueryKeepNearestHitUnit, &query, 3);
    if (query.mpHit) {
        if (query.mpHit->isKindOf(&cUnit::sClass)) {
            return query.mpHit;
        }
    }
    return 0;
}

// dir copied and its w zeroed before along's copy
// the line-of-sight query's callback: skips the shapes flagged 0x4000, the object the
// query leaves out (mpIgnoreA, mpIgnoreB, mpSearcher) and those behind the searcher (mpSearcher) along the segment; keeps the nearest
// one the segment hits (hitsSegment) as mpHit; stops the walk once the segment has no length left
extern "C" int worldQueryKeepNearestHitUnit(sWorldEntry* entry, sWorldQueryRecord* query, f32 distance) {
    cWorldObject* owner = entry->mpOwner;
    if (entry->mShapeFlags & 0x4000) {
        return 1;
    }
    if (owner && owner->getHitTestInterface() && owner != static_cast<cWorldObject*>(static_cast<cReflect*>(query->mpIgnoreA)) &&
        owner != static_cast<cWorldObject*>(static_cast<cReflect*>(query->mpIgnoreB)) &&
        owner != static_cast<cWorldObject*>(static_cast<cReflect*>(query->mpSearcher))) {
        sVector4 dir;
        sVector4 along;
        const sVector4& from = query->mpSearcher->getBody()->mPosition;
        sVector4 offset = psSub3(*(const sVector4*)owner->getBody()->mTransform[3], from);
        const sVector4* segment = query->mpFrom;
        psCopyVec4(&dir, &offset);
        dir.w = 0.0f;
        along = segment[1];
        psSubVec3From(&along, &segment[0]);
        if (psDot3(&along, &dir) < 0.0f) {
            return 1;
        }
        if (distance < query->mRange || !query->mpHit) {
            if (owner->getHitTestInterface()->hitsSegment(reinterpret_cast<const sSegment*>(query->mpFrom), entry, query->mFlag, 0)) {
                query->mpHit = static_cast<cOrderUnit*>(static_cast<cReflect*>(owner));
                query->mRange = distance;
            }
            if (lengthSq3(psSub3(query->mpFrom[0], query->mpFrom[1])) < 0.01f) {
                return 0;
            }
        }
    }
    return 1;
}

// the aim's pick under the pointer (aimSearchTargets with the interaction's mbCanUseCursor set): the view's ray through
// the pointer, from the viewer as long as the own unit's targeting distance, picks the first unit it hits (a unit with no
// alternate target range only when no ground lies before it); a dead or held unit, or a capture point that cannot
// be captured, drops the kept target; then every listed object is handed to the search with the pointer
extern "C" void aimPickUnderPointer(cAimTargetSearch* self) {
    if (!self->mTimer.mFlag) {
        self->mTimer.mpPreviousTarget = self->mTimer.mpTarget;
        self->mTimer.mpTarget = 0;
    }
    cPlayerController* controller = self->mpPlayerController;
    cViewer* view = playerViewOf(controller);
    cOrderUnit* viewer = viewerOf(controller);
    cOrderUnit* own = controller->mpOwnUnit;
    cOrderUnit* hit = 0;
    if (view) {
        sVec2 point = controllerGetPointer(controller);
        f32 range = own->getInfo()->mTargetingDistance;
        point.x /= 640.0f;
        point.y /= 480.0f;
        sSegment segment;
        sSegment ray;
        viewMakeRayFromScreenPoint(view, &point, &ray);
        sVector4 direction;
        direction.x = ray.mEnd.x - ray.mStart.x;
        direction.y = ray.mEnd.y - ray.mStart.y;
        direction.z = ray.mEnd.z - ray.mStart.z;
        direction.w = 1.0f;
        f32 length = psSqrtNewton(psLengthSq3(&direction));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        } else {
            direction.x = direction.y = direction.z = 0.0f;
        }
        psCopyVec4Pairs(segment.mStart, &viewer->getBody()->mPosition);
        segment.mStart.w = 0.0f;
        scaleVector(&segment.mEnd, &direction, range);
        segment.mEnd.w = 1.0f;
        psAddVec3To(&segment.mEnd, &viewer->getBody()->mPosition);
        hit = worldQueryFindHitUnit(self, &segment.mStart, viewer, own,
                                    COL_SOLID | COL_BLOCKSPATHFINDING | COL_BACKGROUND | COL_INFANTRY | COL_AIRCRAFT | COL_VEHICLE);
        if (hit && hit->getInfo()->mAlternateTargetRange == 0.0f) {
            cProbeHit ground;
            if (worldIntersectSegment(gWorld, &segment.mStart, &ground) && ground.isHit()) {
                hit = 0;
            }
        }
    }
    if (hit && (!objectIsLive(reinterpret_cast<cObject*>(hit)) || UNIT_OBJECT(hit)->mbInvisible)) {
        self->mTimer.mFlag = 0;
        hit = 0;
        self->mTimer.mpTarget = 0;
        self->mTimer.mpPreviousTarget = 0;
        self->mTimer.mTime = 0.0f;
    }
    if (hit && hit->isKindOf(&cCapturePoint::sClass) && !capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(hit))) {
        self->mTimer.mFlag = 0;
        self->mTimer.mpTarget = 0;
        self->mTimer.mpPreviousTarget = 0;
        self->mTimer.mTime = 0.0f;
    }
    self->mbPointerPickHasRun = 1;
    self->mBestScore = 1000000000000.0f;
    sVec2 pointer = controllerGetPointer(self->mpPlayerController);
    cAimPointerVisitor visitor;
    visitor.mpAim = self;
    visitor.mPointerX = *reinterpret_cast<u32*>(&pointer.x);
    visitor.mPointerY = *reinterpret_cast<u32*>(&pointer.y);
    cListedObjectIterator it = listedObjectsBegin();
    cListedObject* end = gUnitPoolList.mpEnd;
    if (!listIsEmpty(gUnitPoolList)) {
        do {
            cListedObject* cur = *it;
            ++it;
            cur->accept(&visitor);
        } while (*it != end);
    }
    aimTimerUpdate(&self->mTimer, 0);
}

// a - b of two screen points, by value
static inline sVec2 vec2Sub(const sVec2& a, const sVec2& b) {
    sVec2 d;
    d.x = a.x - b.x;
    d.y = a.y - b.y;
    return d;
}

// x * x + y * y of a screen vector, by value
static inline f32 vec2LengthSq(const sVec2& v) {
    return v.x * v.x + v.y * v.y;
}

// *out = v, by value, through floats
static inline void vec2Set(sVec2* out, sVec2 v) {
    out->x = v.x;
    out->y = v.y;
}

extern "C" void aimTimerUpdate(sAimTimer* timer, int flag) {
    timer->mFlag = flag;
    if (flag) {
        return;
    }
    f32 dt = gFrameTime;
    timer->mTime = timer->mTime - dt;
    if (timer->mTime <= 0.0f) {
        timer->mTime = 0.0f;
        if (!timer->mFlag) {
            timer->mpPreviousTarget = timer->mpTarget;
            timer->mpTarget = 0;
        }
    }
}

// the pointer pick's look at a listed unit (from cAimPointerVisitor::visit, with the pointer): a unit with a model drawn (or flagged
// 0x1000, or not yet active) or an alternate target range, once aimPickUnderPointer ran; while the kept target is hostile only a
// hostile unit or a building, while it is friendly a dead hostile second target refuses; then the search's tests
// (aimSearchMayTakeUnit), its aim point within the search's (or its alternate) range and in front of the viewer, and on screen within
// 30000 (the squared distance from the pointer) and nearer than the last; it becomes the kept target for 2.5 seconds
extern "C" void aimPointerConsiderUnit(cAimTargetSearch* self, cOrderUnit* unit, const sWordPair* pair) {
    int drawn;
    if (!unit->State || (UNIT_OBJECT(unit)->mFlags & 0x1000)) {
        drawn = 0;
    } else {
        drawn = (unit->getReachModel()->mFlags & 0x3C) != 0;
    }
    if (!drawn && unit->getInfo()->mAlternateTargetRange == 0.0f) {
        return;
    }
    if (!self->mbPointerPickHasRun) {
        return;
    }
    if (self->mTimer.mpTarget && unitIsHostileTo(self->mTimer.mpTarget, self->mpPlayerController->mpOwnUnit)) {
        if (!unitIsHostileTo(unit, self->mpPlayerController->mpOwnUnit) && !unit->isKindOf(&cBuildingImp::sClass)) {
            return;
        }
    } else if (self->mTimer.mpTarget && !unitIsHostileTo(self->mTimer.mpTarget, self->mpPlayerController->mpOwnUnit) &&
               self->mTimer.mpPreviousTarget && unitIsHostileTo(self->mTimer.mpPreviousTarget, self->mpPlayerController->mpOwnUnit) &&
               !objectIsLive(reinterpret_cast<cObject*>(self->mTimer.mpPreviousTarget))) {
        return;
    }
    if (!aimSearchMayTakeUnit(self, unit)) {
        return;
    }
    sVector4 screen;
    sVector4 aimPoint;
    cViewer* view = playerViewOf(self->mpPlayerController);
    unit->getBody()->getAimPoint(&aimPoint, reinterpret_cast<cAttachedWeapon*>(unitSelectWeapon(PHYSICS_OBJECT(self->mpPlayerController->mpOwnUnit), 1)), 0);
    sVector4 offset = psSub3(aimPoint, self->mpSearcher->mPosition);
    psCopyVec4(&self->mViewForward, &viewerOf(self->mpPlayerController)->mForward);
    psCopyVec4Pairs(screen, &aimPoint);
    viewProjectPointToScreen(view, &screen);
    sVec2 onScreen = {screen.x, screen.y};
    sVec2 apart;
    vec2Set(&apart, vec2Sub(onScreen, *reinterpret_cast<const sVec2*>(pair)));
    f32 distanceSq = psLengthSq3(&offset);
    f32 range = self->mLength;
    f32 screenSq = vec2LengthSq(apart);
    if (unit->getInfo()->mAlternateTargetRange > 0.0f) {
        range = unit->getInfo()->mAlternateTargetRange;
    }
    if (distanceSq > range * range) {
        return;
    }
    normalise3(&offset);
    if (psDot3(&self->mViewForward, &offset) < 0.0f) {
        return;
    }
    if (screenSq > 30000.0f) {
        return;
    }
    cPlayerController* player = self->mpPlayerController;
    bool closer = false;
    if (screenSq < self->mBestScore) {
        closer = true;
    }
    if (closer && unitIsAimableByPlayer(unit, player, 0)) {
        self->mTimer.mTime = 2.5f;
        if (!self->mTimer.mFlag) {
            self->mTimer.mpPreviousTarget = self->mTimer.mpTarget;
            self->mTimer.mpTarget = unit;
        }
        self->mBestScore = screenSq;
    }
}
