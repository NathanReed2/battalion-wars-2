// The player views' controls (bindings, filters, rumble) and the string table, with the static initialiser.
// The player views' controls (bindings, filters, rumble).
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
#include "game/cStickAimGate.h"
#include "game/cPointerAimGate.h"
#include "game/cControllerSet2AimGate.h"
#include "game/cControllerSet1AimGate.h"
#include "game/cClearPickedMarksVisitor.h"
#include "game/cBoardRequestMessage.h"
#include "game/cAimPointerVisitor.h"
#include "game/cAimSearchVisitor.h"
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
#include "game/hudTargetMarker.h"
#include "game/cWorldQuadtree.h"
#include "game/cViewControls.h"
#include "game/sStringTable.h"
#include "game/net/cActionStack.h"
#include "game/net/cSaveData.h"

static inline void scaleVector(void* d, const void* v, f32 s) { psScaleVec4(d, v, s); }

u8 gControlsNoTransferYet = 1;

// fabs on doubles, and the float version through it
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
extern "C" u32 chunkReadWordValue(int* reader);

// the aim part of a controller
static inline cPlayerAim* aimOf(cPlayerController* controller) {
    return reinterpret_cast<cPlayerAim*>(reinterpret_cast<u8*>(controller) + 8);
}

extern "C" {
int unitFindFirstActionAnswer(cOrderUnit* object, int* out, int);
void aimSearchTargets(cAimTargetSearch* self, u32 mask, f32 range, cOrderUnit* unit, cOrderUnit* object, tAimScore score, int flag);
cWorld* getWorld();
int waterIntersectSegmentFromAbove(cWorld* world, const sSegment* segment, sWaterHit* hit);   // (cWorldQuadtree's view)
cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);   // cObjectIdRef(const s32*)
cKeptDecal* decalCreateOnPoints(void* owner, cWorld* world, u16 sprite, const sMatrix* corners, const f32* uv, int, const sVector4* normals,
                    int lifted, int flat, int, int);
void viewGetSphereScreenRect(cViewer* view, const sVector4* sphere, f32* out);
int interactionOrderUnitToFollow(sUnitCommander* port, cOrderUnit* unit, bool flag, int);
void aimPointerConsiderUnit(cAimTargetSearch* self, cOrderUnit* unit, const sWordPair* pair);
void padSetMotorRequest(void* handle, int a, int b);
extern s32 gTargetedObjectId;
extern const f32 kDecalTexCorners[4];                                      // the decal's texture corners (0, 0, 1, 1)
int unitIsCommandable(cUnit*);
bool unitQueryBottomAction(cUnit* unit);
extern cMemTag gGameTag;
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

const sControlBinding sControlBindingsMode1[0x18] = {   // the control bindings of mode 1 (controlsApplyMode1Bindings)
    {2, 56, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {5, 59, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {3, 57, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {7, 54, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {4, 58, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {6, 55, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {1, 53, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {0, 60, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {8, 41, {{1, 49.5f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {9, 41, {{1, 50.5f, 100.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {10, 42, {{1, 49.5f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {11, 42, {{1, 50.5f, 100.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {12, 44, {{1, 49.5f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {13, 44, {{1, 50.5f, 100.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {14, 43, {{1, 49.5f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {15, 43, {{1, 50.5f, 100.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {16, 52, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {17, 51, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {18, 49, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {19, 50, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {22, 49, {{12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {23, 50, {{12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {21, 54, {{12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {20, 55, {{12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
};

const sControlBinding sControlBindingsMode4[0x16] = {   // the control bindings of mode 4 (controlsApplyMode4Bindings)
    {0, 42, {{1, 49.5f, 0.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {1, 42, {{1, 50.5f, 100.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {2, 41, {{1, 49.5f, 0.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {3, 41, {{1, 50.5f, 100.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {0, 44, {{1, 49.5f, 0.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {1, 44, {{1, 50.5f, 100.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {2, 43, {{1, 49.5f, 0.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {3, 43, {{1, 50.5f, 100.0f, 0}, {2, 50.0f, 100.0f, 0}, {17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {8, 52, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {9, 51, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {10, 49, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {11, 50, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {12, 60, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {13, 53, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {14, 56, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {15, 58, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {16, 57, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {17, 59, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {18, 55, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {19, 54, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {20, 45, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
    {21, 46, {{17, 0.0f, 0.0f, 0}, {12, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}, {0, 0.0f, 0.0f, 0}}},
};

void* gPadControlPool;                      // the pool of the player views (cFreelist)
u32 gViewBindingsCounter;
u8 gControlEnabled[0x90];
cControlBindingList* gControlBindingLists[4];           // the views' bindings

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

extern "C" void controlsApplyMode1Bindings(cPlayerInput* view) {
    controlFilterApplyBindings(view, slotsOf(view), view->mpHandle, sControlBindingsMode1, 0x18);
}

extern "C" void controlsApplyMode4Bindings(cPlayerInput* view) {
    controlFilterApplyBindings(view, slotsOf(view), view->mpHandle, sControlBindingsMode4, 0x16);
}

// the pool of the four views ("cPadControl"), their bindings, all controls enabled
extern "C" void controlsPoolCreate() {
    cFreelist* pool = reinterpret_cast<cFreelist*>(findFreeSlot());
    if (pool) {
        pool = freelistCreate(pool, 0xBE0, 4, 0, "cPadControl", 4);
    }
    gPadControlPool = pool;
    for (u32 i = 0; i < 4; i++) {
        gControlBindingLists[i] = new (gGameTag, 1) cControlBindingList;
    }
    controlsReapplyTransferFlag();
    for (int i = 0; i < 138; i++) {
        gControlEnabled[i] = 1;
    }
}

extern "C" void viewDestroyAndFree(cPlayerInput* view) {
    viewDestruct(view, 1);
}

extern "C" void controlsPoolDestroy() {
    if (gPadControlPool) {
        freelistForEach(gPadControlPool, reinterpret_cast<cFreelistVisitor>(viewDestroyAndFree), 0);
        freelistDestroy(gPadControlPool, 1);
        gPadControlPool = 0;
    }
}

// sets up a player view from the pool: its controller handle and mode, the six filters, all
// controls cleared, the next of the four binding lists (filled with mode 0), the handle's state, no rumble
extern "C" void* viewSetup(void* object, cWiiRemote* controller, s32 mode) {
    cPlayerInput* view = static_cast<cPlayerInput*>(object);
    view->mpHandle = controller;
    view->mMode = mode;
    __construct_array(filtersOf(view), (ctor_dtor_ptr)__ct__16cSmoothingFilterFv, (ctor_dtor_ptr)__dt__16cSmoothingFilterFv,
                      sizeof(cSmoothingFilter), 6);
    controlsClearOutputs(view);
    for (int i = 0; i < 141; i++) {
        controlOf(view, i).mFlags = 0;
    }
    view->mpBindings = gControlBindingLists[gViewBindingsCounter++];
    view->mpBindings->mpOwner = view;
    view->mpBindings->fill(0, 0);
    view->mbDevType3 = padIsDevType3(view->mpHandle);
    controlsStopRumble(view, 0xFF);
    return view;
}

// a view's destructor (the filters are an array of six)
extern "C" void* viewDestruct(void* view, int flag) {
    if (view) {
        __destroy_arr(filtersOf(static_cast<cPlayerInput*>(view)), (ctor_dtor_ptr)__dt__16cSmoothingFilterFv, sizeof(cSmoothingFilter), 6);
        if (flag > 0) {
            freelistRelease(static_cast<cFreelist*>(gPadControlPool), view);
        }
    }
    return view;
}

extern "C" int controlsSetMode(void* object, int mode) {
    int changed = 0;
    if (mode != static_cast<cPlayerInput*>(object)->mMode) {
        controlsClearOutputs(object);
        static_cast<cPlayerInput*>(object)->mMode = mode;
        changed = 1;
    }
    return changed;
}

// a player view's controls each frame: the binding list filled again when the controller's state (padIsDevType3)
// changed; while the controller is connected the mode's bindings (1, 4) or the plain update (0, 2, 3) run, while
// it is gone (1, 4) the controls are cleared; the controls disabled in gControlEnabled read zero. Returns the connection
extern "C" int controlsRefresh(void* object) {
    int state;
    cPlayerInput* view = static_cast<cPlayerInput*>(object);
    if (view->mbDevType3 != (u32)padIsDevType3(view->mpHandle)) {
        view->mpBindings->fillAgain(view->mpBindings->mMode, view->mpBindings->mSub);
        view->mbDevType3 = padIsDevType3(view->mpHandle);
    }
    state = static_cast<cWiiRemote*>(view->mpHandle)->mConnectionState;
    switch (state) {
    case 0:
        switch (view->mMode) {
        case 0:
        case 2:
        case 3:
            view->update();
            break;
        case 1:
            controlsApplyMode1Bindings(view);
            break;
        case 4:
            controlsApplyMode4Bindings(view);
            break;
        }
        break;
    case 1:
        controlsClearOutputs(view);
        break;
    case 2:
        break;
    case 4:
        controlsClearOutputs(view);
        break;
    }
    for (int i = 0; i < 138; i++) {
        if (!gControlEnabled[i]) {
            controlOf(view, i).mOutput = 0.0f;
        }
    }
    return state;
}

extern "C" void controlsClearOutputs(void* object) {
    cPlayerInput* view = static_cast<cPlayerInput*>(object);
    for (int i = 0; i < 141; i++) {
        controlOf(view, i).mOutput = 0.0f;
    }
    controlsResetFilters(view);
}

// the view's filters as a typed array (cPlayerInput keeps them as bytes), indexed off the view itself
struct sViewFilters {
    u8 mPad[0x8A8];
    cSmoothingFilter mFilters[6];
};

// sets filter i's flag; a switch over the valid indices
static inline void filterSetFlag(cPlayerInput* view, int i) {
    switch (i) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        reinterpret_cast<sViewFilters*>(view)->mFilters[i].mbEnabled = 1;
        break;
    }
}

extern "C" void controlsResetFilters(cPlayerInput* view) {
    for (int i = 0; (u32)i < 6; i++) {
        filtersOf(view)[i].reset();
        filterSetFlag(view, i);
    }
}

extern cControlFilter gControlFilter;   // (cControlFilter)

// a binding table entry
static inline const sControlBinding* bindingOf(const void* p) {
    return static_cast<const sControlBinding*>(p);
}

// runs each binding's chain through the control filter: begin on the binding's control with its input code,
// the five operations by kind, end
extern "C" void controlFilterApplyBindings(void* screen, void* controls, void* handle, const void* bindings, u32 count) {
    while (count-- != 0) {
        gControlFilter.begin(handle, &static_cast<sControlSlot*>(controls)[bindingOf(bindings)->mControl], bindingOf(bindings)->mInput);
        const sBindingOp* op = bindingOf(bindings)->mOps;
        for (u32 i = 0; i < 5; i++, op++) {
            switch (op->mType) {
            case 1:
                gControlFilter.rescale(op->mA, op->mB);
                break;
            case 2:
                gControlFilter.setRange(op->mA, op->mB);
                break;
            case 3:
                gControlFilter.maxIfInputAbove(op->mInput);
                break;
            case 4:
                gControlFilter.setIfInputZero(op->mInput, op->mA);
                break;
            case 5:
                gControlFilter.setOneIfInputBelow(op->mInput);
                break;
            case 6:
                gControlFilter.setIfInputAbove(op->mInput, op->mA);
                break;
            case 7:
                gControlFilter.average(op->mInput);
                break;
            case 8:
                gControlFilter.takeMax(op->mInput);
                break;
            case 9:
                gControlFilter.takeMin(op->mInput);
                break;
            case 10:
                gControlFilter.multiply(op->mInput);
                break;
            case 11:
                gControlFilter.multiplyInverse(op->mInput);
                break;
            case 12:
                gControlFilter.toAmount();
                break;
            case 13:
                gControlFilter.toInverseAmount();
                break;
            case 15:
                gControlFilter.toCube();
                break;
            case 14:
                gControlFilter.toSquare();
                break;
            case 16:
                gControlFilter.toInverseSquare();
                break;
            case 17:
                gControlFilter.requireRelease();
                break;
            case 18:
                gControlFilter.rescale(*op->mpA, *op->mpB);
                break;
            }
        }
        gControlFilter.end();
        bindings = bindingOf(bindings) + 1;
    }
}

extern "C" int padIsRumbleEnabled() {
    return WPADIsMotorEnabled() != 0;
}

// starts a rumble on a player view while rumble is on: the strengths (a nonzero one at least 50) and the time
// (a positive one at least 0.066) go into a free slot, else into the slot of the weakest end strength below the stronger
// of the two
extern "C" void viewStartRumble(cPlayerInput* view, int startStrength, int endStrength, f32 time, f32 duration, int id) {
    if (!padIsRumbleEnabled()) {
        return;
    }
    if (!startStrength && !endStrength) {
        return;
    }
    if (startStrength) {
        startStrength = (u32)startStrength > 50 ? startStrength : 50;
    }
    if (endStrength) {
        endStrength = (u32)endStrength > 50 ? endStrength : 50;
    }
    if (duration > 0.0f) {
        duration = maxByDifference(duration, 0.066f);
    }
    int weakest = (u8)startStrength > (u8)endStrength ? startStrength : endStrength;
    int found = -1;
    for (int i = 0; i < 32; i++) {
        if (view->mRumble[i].mId == -1) {
            found = i;
            break;
        }
        if (view->mRumble[i].mEndStrength < (u8)weakest) {
            found = i;
            weakest = view->mRumble[i].mEndStrength;
        }
    }
    if (found >= 0) {
        view->mRumble[found].mActive = startStrength;
        sRumbleSlot* slot = &view->mRumble[found];
        slot->mEndStrength = endStrength;
        slot->mDuration = duration;
        slot->mStartTime = time;
        slot->mId = id;
    }
}

// a slot's start strength
static inline u8 startStrength(const sRumbleSlot* slot) {
    return slot->mActive;
}

// a player view's rumble each frame (the mission driver, with the time): a slot past its time is cleared; one
// with a length fades from its start strength to its end strength over it (cleared at the end); the strongest slot
// drives the motor while any rumbles or the motor still ran

extern "C" void viewUpdateRumble(cPlayerInput* view, f32 time) {
    if (!padIsRumbleEnabled()) {
        return;
    }
    u8 strongest = 0;
    for (u8 i = 0; i < 32; i++) {
        sRumbleSlot* slot = &view->mRumble[i];
        if (slot->mId == -1) {
            continue;
        }
        u8 strength = startStrength(slot);
        if (time > slot->mStartTime + slot->mDuration) {
            controlsClearRumbleSlot(view, i);
        } else if (slot->mDuration > 0.0f) {
            f32 t = (time - slot->mStartTime) / slot->mDuration;
            t = clampByOd(t, 0.0f, 1.0f);
            if (t < 1.0f) {
                f32 rest = 1.0f - t;
                strength = t * slot->mEndStrength + rest * strength;
            } else {
                strength = 0;
                controlsClearRumbleSlot(view, i);
            }
        }
        if (strength > strongest) {
            strongest = strength;
        }
    }
    if (view->mRumbling || strongest) {
        padSetMotorRequest(view->mpHandle, strongest, strongest);
        view->mRumbling = strongest;
    }
}

extern "C" void controlsStopRumble(void* object, int id) {
    sRumbleSlot* slot = static_cast<cPlayerInput*>(object)->mRumble;
    for (u8 i = 0; i < 32; i++, slot++) {
        if (id == 0xFF || id == slot->mId) {
            controlsClearRumbleSlot(static_cast<cPlayerInput*>(object), i);
        }
    }
    static_cast<cPlayerInput*>(object)->mRumbling = 0;
    padSetMotorRequest(static_cast<cPlayerInput*>(object)->mpHandle, 0, 0);
}

extern "C" void controlsClearRumbleSlot(cPlayerInput* view, u8 index) {
    view->mRumble[index].mActive = 0;
    view->mRumble[index].mEndStrength = 0;
    view->mRumble[index].mStartTime = 0.0f;
    view->mRumble[index].mDuration = 0.0f;
    view->mRumble[index].mId = -1;
}

extern "C" cSmoothingFilter* __dt__16cSmoothingFilterFv(cSmoothingFilter* self, int flag) {
    if (self != 0 && flag > 0) {
        operator delete(self);
    }
    return self;
}
