// What the local player can interact with (sInteraction) and the interaction states (stick, pointer).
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
#include "game/cPointerInteractionState.h"
#include "game/cStickInteractionState.h"
#include "game/cInteractionState.h"
#include "game/cForwardToBottomActionVisitor.h"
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
#include "game/cHardwarePad.h"
#include "game/hudTargetMarker.h"
#include "game/cWorldQuadtree.h"
#include "game/cViewControls.h"
#include "game/sStringTable.h"
#include "game/net/cActionStack.h"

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
void unitForwardToBottomAction(void* element, cOrderUnit* first, cOrderUnit* second, u8 flag);
int unitFindFirstActionAnswer(cOrderUnit* object, int* out, int);
int unitActionHasFlags(cOrderUnit* unit, int flag);
void aimSearchTargets(cAimTargetSearch* self, u32 mask, f32 range, cOrderUnit* unit, cOrderUnit* object, tAimScore score, int flag);
cWorld* getWorld();
int waterIntersectSegmentFromAbove(cWorld* world, const sSegment* segment, sWaterHit* hit);   // (cWorldQuadtree's view)
cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);   // cObjectIdRef(const s32*)
cKeptDecal* decalCreateOnPoints(void* owner, cWorld* world, u16 sprite, const sMatrix* corners, const f32* uv, int, const sVector4* normals,
                    int lifted, int flat, int, int);
void viewGetSphereScreenRect(cViewer* view, const sVector4* sphere, f32* out);
int interactionOrderUnitToFollow(sUnitCommander* port, cOrderUnit* unit, bool flag, int);
void aimPointerConsiderUnit(cAimTargetSearch* self, cOrderUnit* unit, const sWordPair* pair);
extern s32 gTargetedObjectId;
extern const f32 kDecalTexCorners[4];                                      // the decal's texture corners (0, 0, 1, 1)
int unitIsCommandable(cUnit*);
bool unitQueryBottomAction(cUnit* unit);
int isGroundState__21cAirVehicleControllerFv(sAirMovementControl* controller);   // cAirVehicleController::isGroundState
bool unitHasWeaponEffectiveAgainst(cUnit* unit, cOrderUnit* target);
cOrderUnit* carrierFindNearestPassenger(cOrderUnit* object, const sVector4* position);
int unitIsHostileTo(cOrderUnit* a, cOrderUnit* b);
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

s32 gCarrierAttackOrderMessageTypeId;                        // the message's type id (event_ids.h): dispatched here first
s8 gCarrierAttackOrderMessageTypeIdGuard;                         // its guard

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

extern "C" void __ct__12sInteractionFv(sInteraction* self) {
    self->mpSelected = 0;
}

extern "C" void interactionSetController(sInteraction* self, cPlayerController* controller) {
    self->mpController = controller;
    interactionUpdateCanUseCursor(self);
}

extern "C" sInteraction* __dt__12sInteractionFv(sInteraction* self, int flag) {
    if (self != 0 && flag > 0) {
        operator delete(self);
    }
    return self;
}

extern "C" void interactionReset(sInteraction* self) {
    self->mPendingOrder = 0;
    self->mbBoardMode = 0;
    self->mbHostileDecal = 0;
    self->mPendingTarget = 0;
    self->mTargetId = -1;
    self->mHoldTimer = 0.0f;
    self->mRepeatTimer = 0.0f;
    self->mbHoldPending = 0;
    self->mbRepeatPending = 0;
    self->mbEnabled = 1;
}

extern "C" int interactionHandleGroupSend(sInteraction* self) {
    int mode = controllerStateSetGetCurrent()->interactionState()->isCommandPressed(self);
    if (!mode) {
        return 0;
    }
    if (cursorOf(self->mpController)->getTargetFlag() == 0) {
        cUnitGroupSelector* cursor = cursorOf(self->mpController);
        if (cursor->findPrompt(cursor->getKind()) <= 0) {
            return 0;
        }
        cOrderUnit* target = self->mpController->mpPicked;
        if (!target) {
            target = self->mpController->mTimer.mpTarget;
        }
        if (interactionCanTargetUnit(self, target, 1)) {
            interactionSendSelectedToTarget(self, target);
            hudPlayEventSound(&self->mpController->self200(), 4);
            return 1;
        }
        cOrderUnit* own = self->mpController->mpOwnUnit;
        if (target && own && unitArmiesAreEqualOrArmy5(own, target, 1) && target->isKindOf(&cBuilding::sClass) && !target->getPassengerCount() &&
            target->getCount() && reinterpret_cast<sSeat*>(target->getSeat(0))->mpData) {
            cUnit* troop = interactionFindBestSelectedTroop(self, target, target->isKindOf(&cCapturePoint::sClass) ? 0 : interactionComputeReachStrength);
            if (troop) {
                controllerPortOrderUnitToEnter(&self->mpController->port(), reinterpret_cast<cOrderUnit*>(troop), target, 0, 0);
                cursorOf(self->mpController)->setFlag278(1);
                hudPlayEventSound(&self->mpController->self200(), 4);
                return 1;
            }
            return 0;
        }
        if (mode) {
            bool given;
            interactionSendSelectedUnits(self, mode, &given);
            if (self->mpController && target && unitOwnersAreHostile(NET_OBJECT(target), NET_OBJECT(self->mpController->mpOwnUnit))) {
                bool cue = true;
                if (target->isKindOf(&cBuildingImp::sClass) && target->getUnitHolder() && target->getUnitHolder()->mpCapturePoint) {
                    if (isAlliedForeign(target->getUnitHolder()->mpCapturePoint, self)) {
                        cue = false;
                    }
                }
                if (cue) {
                    hudPlayEventSound(&self->mpController->self200(), 0xB);
                }
            } else {
                bool cue = false;
                if (self->mpController->interaction().mbEnabled || !interactionCanTargetUnit(self, target, 0)) {
                    cue = true;
                } else if (target->isKindOf(&cCapturePoint::sClass) && !reinterpret_cast<cCapturePoint*>(target)->mActive) {
                    cue = true;
                }
                if (target->isKindOf(&cCapturePoint::sClass)) {
                    if (isAlliedForeign(target, self)) {
                        cue = false;
                    }
                }
                if (cue) {
                    hudPlayEventSound(&self->mpController->self200(), 4);
                }
            }
            controllerStateSetGetCurrent()->interactionState()->releaseCursorEntity(self);
        }
        return 1;
    }
    return 0;
}

extern "C" f32 interactionComputeReachStrength(cUnit* unit, f32 distanceSq) {
    f32 result = 0.0f;
    if (distanceSq <= 62500.0f) {
        if (unit->getGroupType() == 0x18) {
            result = 1.0f;
        }
    }
    return result;
}

// equal scores: the nearest on the ground
extern "C" cUnit* interactionFindBestSelectedTroop(sInteraction* self, cOrderUnit* object, f32 (*score)(cUnit*, f32)) {
    f32 bestDistance = 3.402823466e+38f;
    f32 bestScore = 0.0f;
    s32 id;
    cUnit* best = 0;
    hudSetSelectionActive(cursorOf(self->mpController)->mpEntity, 1);
    self->mpController->mbSelectionActive = 1;
    hudEntitySelectFirstOfShownArmy(cursorOf(self->mpController)->mpEntity);
    do {
        cUnit* unit = cursorOf(self->mpController)->mpSelected;
        int state = unit->getActionState();
        if (unit && unit->isKindOf(&cTroop::sClass)) {
            if (state == 8) {
                id = object->mId;
                cObjectId target;
                actionStackGetBottomActionTarget(&target, unitGetActions(PHYSICS_OBJECT(unit)));
                if ((s32)target.mValue != id) {
                    continue;
                }
            }
            if (state != 0x12) {
                sVector4 offset = psSub3(unit->mPosition, object->mPosition);
                f32 distance = offset.x * offset.x + offset.z * offset.z;
                f32 value = score ? score(unit, distance) : 0.0f;
                if (!best || value > bestScore || (value == bestScore && distance < bestDistance)) {
                    bestScore = value;
                    best = unit;
                    bestDistance = distance;
                }
            }
        }
    } while (cursorOf(self->mpController)->sendKind4(0, 0, 0, 0, 0));
    cursorOf(self->mpController)->clearSelected();
    return best;
}

extern "C" int interactionHandleGroupCall(sInteraction* self) {
    int mode = controllerStateSetGetCurrent()->interactionState()->getFollowOrderMode(self);
    if (!mode) {
        return 0;
    }
    if (cursorOf(self->mpController)->getTargetFlag() == 0) {
        if (self->mpController->mpOwnUnit && controllerStateSetGetCurrent()->interactionState()->isTargetAllied(self)) {
            return 0;
        }
        cUnitGroupSelector* cursor = cursorOf(self->mpController);
        if (cursor->findPrompt(cursor->getKind()) <= 0) {
            return 0;
        }
        if (mode) {
            if (hudEntityIsSelectedGroupFollowing(cursorOf(self->mpController)->mpEntity)) {
                cursorOf(self->mpController)->setFlag277(1);
                interactionDismissSelectedUnits(self);
                hudPlayEventSound(&self->mpController->self200(), 0xC);
            } else {
                cursorOf(self->mpController)->setFlag277(1);
                interactionCallSelectedUnits(self, mode);
                hudPlayEventSound(&self->mpController->self200(), 3);
            }
        }
        return 1;
    }
    return 0;
}

extern "C" int interactionIsUnitGuarding(sInteraction* self, cOrderUnit* unit) {
    if (cursorOf(self->mpController)->getMode() == 2) {
        return unitFindFirstActionAnswer(unit, 0, 0) == 0x11;
    }
    return 0;
}

extern "C" void interactionCallSelectedUnits(sInteraction* self, int mode) {
    bool ready = hudEntityIsSecondListReady(self->mpController->mpHUD->getUnitSelector());
    hudSetSelectionActive(cursorOf(self->mpController)->mpEntity, 1);
    self->mpController->mbSelectionActive = 1;
    hudEntitySelectFirstOfShownArmy(cursorOf(self->mpController)->mpEntity);
    do {
        cUnit* unit = cursorOf(self->mpController)->mpSelected;
        if (unit) {
            bool inOwnUnit = false;
            if (unit->mFlags2E8 & 1) {
                if (containerOf(unit) == self->mpController->mpOwnUnit) {
                    inOwnUnit = true;
                }
            }
            if ((!inOwnUnit && !interactionIsUnitGuarding(self, reinterpret_cast<cOrderUnit*>(unit))) || ready) {
                if (unitActionHasFlags(reinterpret_cast<cOrderUnit*>(unit), 0x1000) || mode == 2) {
                    cObjectIdRef id = cursorOf(self->mpController)->getSelectedId();
                    interactionCallObjectById(self, reinterpret_cast<cObjectId*>(&id), 0, 0);   // one id type (cObjectIdRef.h)
                }
            }
        }
    } while (cursorOf(self->mpController)->sendKind4(0, 0, 0, 0, 0));
    hudUnitSelectorStartPulse(self->mpController->mpHUD->getUnitSelector());
    cursorOf(self->mpController)->clearSelected();
}

extern "C" void interactionSendSelectedUnits(sInteraction* self, int mode, bool* out) {
    cUnit* unit;
    int handled = 0;
    bool ready = hudEntityIsSecondListReady(self->mpController->mpHUD->getUnitSelector());
    hudSetSelectionActive(cursorOf(self->mpController)->mpEntity, 1);
    self->mpController->mbSelectionActive = 1;
    hudEntitySelectFirstOfShownArmy(cursorOf(self->mpController)->mpEntity);
    *out = false;
    do {
        unit = cursorOf(self->mpController)->mpSelected;
        if (!interactionIsUnitGuarding(self, reinterpret_cast<cOrderUnit*>(unit)) || ready) {
            if ((unit && unitActionHasFlags(reinterpret_cast<cOrderUnit*>(unit), 0x1000)) || mode == 2) {
                handled = interactionSendSelectedToAim(self, 1, 0);
                if (!*out) {
                    *out = unitHasWeaponEffectiveAgainst(unit, self->mpController->mTimer.mpTarget);
                }
            }
        }
    } while (cursorOf(self->mpController)->sendKind4(0, 0, 1, 0, 0));
    if (handled) {
        hudUnitSelectorStartPulse(self->mpController->mpHUD->getUnitSelector());
    }
    cursorOf(self->mpController)->clearSelected();
}

extern "C" void interactionDismissSelectedUnits(sInteraction* self) {
    cWaitOrderMessage event;
    bool ready = hudEntityIsSecondListReady(self->mpController->mpHUD->getUnitSelector());
    hudSetSelectionActive(cursorOf(self->mpController)->mpEntity, 1);
    self->mpController->mbSelectionActive = 1;
    hudEntitySelectFirstOfShownArmy(cursorOf(self->mpController)->mpEntity);
    do {
        cUnit* unit = cursorOf(self->mpController)->mpSelected;
        if ((!interactionIsUnitGuarding(self, reinterpret_cast<cOrderUnit*>(unit)) || ready) && unit && unitActionHasFlags(reinterpret_cast<cOrderUnit*>(unit), 0x1000)) {
            cUnit* selected = cursorOf(self->mpController)->mpSelected;
            if (selected) {
                cMsgQueue& queue = *selected;
                msgQueueDispatch(&queue, &event, getEventTypeId(gWaitOrderMessageTypeIdGuard, gWaitOrderMessageTypeId));
            }
        }
    } while (cursorOf(self->mpController)->sendKind4(0, 0, 1, 0, 0));
    hudUnitSelectorStartPulse(self->mpController->mpHUD->getUnitSelector());
    cursorOf(self->mpController)->clearSelected();
}

extern "C" int interactionCanTargetUnit(sInteraction* self, cOrderUnit* target, int checkEnabled) {
    if (checkEnabled && !self->mpController->interaction().mbEnabled) {
        return 0;
    }
    if (armiesAreEqualOrArmy5(target->getEffectiveArmy(), self->mpController->mpOwnUnit->mArmy, 0)) {
        if (target->isKindOf(&cCapturePoint::sClass)) {
            return 1;
        }
        if (target->isKindOf(&cBuildingImp::sClass)) {
            if (target->getUnitHolder() && target->getUnitHolder()->mpCapturePoint) {
                return 1;
            }
            if (!reinterpret_cast<sSeat*>(target->getSeat(0))->mpData || seatIsAutomatic(reinterpret_cast<sSeat*>(target->getSeat(0)))) {
                return 1;
            }
            if (!unitIsCommandable(UNIT_OBJECT(target))) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" void interactionSendSelectedToTarget(sInteraction* self, cOrderUnit* object) {
    if (self->mbEnabled) {
        hudSetSelectionActive(cursorOf(self->mpController)->mpEntity, 1);
        self->mpController->mbSelectionActive = 1;
        hudEntitySelectFirstOfShownArmy(cursorOf(self->mpController)->mpEntity);
        do {
            cOrderUnit* unit = static_cast<cOrderUnit*>(static_cast<void*>(cursorOf(self->mpController)->mpSelected));
            if (unit && unitActionHasFlags(unit, 0x1000)) {
                interactionSendUnitToTarget(self, object, unit);
            }
        } while (cursorOf(self->mpController)->sendKind4(0, 0, 1, 0, 0));
        hudUnitSelectorStartPulse(self->mpController->mpHUD->getUnitSelector());
        cursorOf(self->mpController)->clearSelected();
    }
}

extern "C" void interactionSendUnitToTarget(sInteraction* self, cOrderUnit* object, cOrderUnit* unit) {
    if (!self->mbEnabled) {
        return;
    }
    controllerPortOrderUnitToGuard(&self->mpController->port(), unit, object);
}

extern "C" int interactionHandleUnitCall(sInteraction* self) {
    int handled = 0;
    if (cursorOf(self->mpController)->getTargetFlag()) {
        cUnitGroupSelector* cursor = cursorOf(self->mpController);
        if (cursor->findPrompt(cursor->getKind()) > 0) {
            if (!controllerIsItemUsable(self->mpController, 0x2D)) {
                return 0;
            }
            int down = self->mpController->mItemDisabled2D ? 0 : self->mpController->mItem2D.mState3;
            if (down && !self->mpController->mbTransferHoldPassed) {
                interactionCallCursorUnit(self);
                handled = 1;
            }
        }
    } else {
        if (!controllerIsItemUsable(self->mpController, 0x2D)) {
            return 0;
        }
        int down = self->mpController->mItemDisabled2D ? 0 : self->mpController->mItem2D.mState3;
        if (down && controllerStateSetGetCurrent()->interactionState()->isTargetAllied(self) && self->mpController->mTimer.mpTarget) {
            interactionCallUnit(self, self->mpController->mTimer.mpTarget, 0, 0);
            handled = 1;
        }
    }
    return handled == 1;
}

extern "C" void interactionCallCursorUnit(sInteraction* self) {
    cUnit* unit = cursorOf(self->mpController)->mpSelected;
    int out = 0;
    if (unitFindFirstActionAnswer(reinterpret_cast<cOrderUnit*>(unit), &out, 0) == 2) {
        cWaitOrderMessage event;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &event, getEventTypeId(gWaitOrderMessageTypeIdGuard, gWaitOrderMessageTypeId));
        hudPlayEventSound(&self->mpController->self200(), 0xC);
    } else {
        cObjectId id;
        id.mValue = unit->mId;
        interactionCallObjectById(self, &id, 0, 0);
        hudPlayEventSound(&self->mpController->self200(), 3);
    }
    controllerStateSetGetCurrent()->interactionState()->getCommandKind(self);
    cursorOf(self->mpController)->sendKind4(0, 0, 1, 1, 1);
}

extern "C" bool interactionIsValueAboveLimit(sInteraction* self) {
    return self->mpController->mItem2DHeldTime > gPlayerSettings->mMinItemHoldTime;
}

extern "C" int interactionCallObjectById(sInteraction* self, const cObjectId* id, int a, int b) {
    cObjectIdRef commanded = playerGetCommandedUnitId(reinterpret_cast<sScriptPlayerController*>(self->mpController));   // the same class
    if ((s32)id->mValue == (s32)commanded.mValue) {
        return 0;
    }
    if ((s32)id->mValue == gNoObject[0]) {
        return 0;
    }
    cReflect* object = findObject(*id);
    cOrderUnit* unit = self->mpController->mpOwnUnit;
    if (!object || !unit) {
        return 0;
    }
    if (object->isKindOf(&cCharacter::sClass)) {
        return interactionCallCharacter(self, unit, static_cast<cOrderUnit*>(object), a, b);
    }
    if (object->isKindOf(&cSurfaceVehicle::sClass)) {
        return interactionCallSurfaceVehicle(self, unit, static_cast<cOrderUnit*>(object), a, b);
    }
    if (object->isKindOf(&cAirVehicle::sClass)) {
        return interactionCallAirVehicle(self, unit, static_cast<cOrderUnit*>(object), a, b);
    }
    if (object->isKindOf(&cBuildingImp::sClass)) {
        return interactionCallBuilding(self, unit, static_cast<cOrderUnit*>(object), a, b);
    }
    return 0;
}

extern "C" void interactionCallUnit(sInteraction* self, cOrderUnit* unit, int a, int b) {
    unit->clearOrderPoint();
    cObjectId id;
    id.mValue = unit->mId;
    interactionCallObjectById(self, &id, a, b);
}

extern "C" int interactionCallCharacter(sInteraction* self, cOrderUnit* a, cOrderUnit* b, int, int) {
    int result = 0;
    if (objectIsLive(reinterpret_cast<cObject*>(b)) && a && unitArmiesAreEqualOrArmy5(b, a, 1)) {
        b->clearOrderPoint();
        result = interactionOrderUnitToFollow(&self->mpController->port(), b, 1, 1);
    }
    return result;
}

extern "C" int interactionCallSurfaceVehicle(sInteraction* self, cOrderUnit* unit, cOrderUnit* object, int a, int b) {
    if (unitQueryBottomAction(UNIT_OBJECT(object)) && b) {
        return 0;
    }
    int result = 0;
    if (unit && objectIsLive(reinterpret_cast<cObject*>(object)) && object->isManned() && unitArmiesAreEqualOrArmy5(object, unit, 1)) {
        object->clearOrderPoint();
        if (self->mbBoardMode && a) {
            result = controllerPortAskDriverToBoard(&self->mpController->port(), object);
        } else if (unitQueryBottomAction(UNIT_OBJECT(object)) && !(object->mFlags2E8 & 1)) {
            if (unitArmiesAreEqualOrArmy5(unit, object, 1) && unit->getSeats() && unit->getSeats()->getVehicleSeatCount() && interactionIsBoardingKind(self, object)) {
                controllerPortOrderUnitToEnter(&self->mpController->port(), object, unit, 1, 0);
                result = 1;
            } else {
                result = interactionOrderUnitToFollow(&self->mpController->port(), object, 1, 1);
            }
        } else {
            result = interactionOrderUnitToFollow(&self->mpController->port(), object, 1, 1);
        }
    }
    return result;
}

extern "C" int interactionCallAirVehicle(sInteraction* self, cOrderUnit* unit, cOrderUnit* object, int a, int b) {
    if (unitQueryBottomAction(UNIT_OBJECT(object)) && b) {
        return 0;
    }
    int result = 0;
    if (unit && objectIsLive(reinterpret_cast<cObject*>(object)) && object->isManned() && unitArmiesAreEqualOrArmy5(object, unit, 1)) {
        object->clearOrderPoint();
        if (self->mbBoardMode && a) {
            if (isGroundState__21cAirVehicleControllerFv(object->getAirController())) {
                result = controllerPortAskDriverToBoard(&self->mpController->port(), object);
            }
        } else {
            result = interactionOrderUnitToFollow(&self->mpController->port(), object, 1, 1);
        }
    }
    return result;
}

extern "C" int interactionCallBuilding(sInteraction* self, cOrderUnit* unit, cOrderUnit* object, int, int b) {
    if (unitQueryBottomAction(UNIT_OBJECT(object)) && b) {
        return 0;
    }
    if (object->getUnitHolder() && object->getUnitHolder()->mpCapturePoint) {
        object = object->getUnitHolder()->mpCapturePoint;
    }
    int result = 0;
    if (unit && objectIsLive(reinterpret_cast<cObject*>(object)) && object->isManned() && unitArmiesAreEqualOrArmy5(object, unit, 1)) {
        result = controllerPortAskDriverToBoard(&self->mpController->port(), object);
    }
    return result;
}

extern "C" void interactionHandleUnitSend(sInteraction* self) {
    if (cursorOf(self->mpController)->getTargetFlag()) {
        cOrderUnit* target;
        cUnit* unit;
        cUnitGroupSelector* cursor = reinterpret_cast<cUnitGroupSelector*>(self->mpController->mpCursorState);
        if (cursor->findPrompt(cursor->getKind()) > 0 && controllerIsItemUsable(self->mpController, 0x2E)) {
            int down = self->mpController->mItemDisabled2E ? 0 : self->mpController->mItem2E.mState3;
            if (down && !self->mpController->mbTransferHoldPassed) {
                target = self->mpController->mTimer.mpTarget;
                unit = cursorOf(self->mpController)->mpSelected;
                if (unit->mFlags2E8 & 1) {
                    f32 scale = containerOf(unit)->isKindOf(&cCapturePoint::sClass) ? 0.0f : 1.0f;
                    cExitCarrierMessage event(&unit->mForward.x, scale, false, 0.0f, 1);
                    event.send(&static_cast<cMsgQueue&>(*unit));
                }
                if (interactionCanTargetUnit(self, target, 1)) {
                    interactionSendUnitToTarget(self, target, reinterpret_cast<cOrderUnit*>(unit));
                    hudPlayEventSound(&self->mpController->self200(), 4);
                    cursorOf(self->mpController)->sendKind4(0, 0, 1, 1, 0);
                } else {
                    interactionSendToAimedObject(self);
                }
            }
        }
    }
}

extern "C" void interactionSendToAimedObject(sInteraction* self) {
    cPlayerAim* aim = aimOf(self->mpController);
    aim->mUnitGroups.mGroupA = unitGroupCreate(&gUnitGroupManager, 0);
    aim->mUnitGroups.mGroupB = unitGroupCreate(&gUnitGroupManager, 0);
    if (aimIs170WithoutPick(aimOf(self->mpController))) {
        interactionSendSelectedToAim(self, 0, 1);
        hudPlayEventSound(&self->mpController->self200(), 4);
    } else if (interactionSendSelectedToAim(self, 1, 1)) {
        cOrderUnit* object = aimedOrNearObject(self->mpController);
        if (object && unitOwnersAreHostile(NET_OBJECT(object), NET_OBJECT(self->mpController->mpOwnUnit))) {
            hudPlayEventSound(&self->mpController->self200(), 0xB);
        } else {
            hudPlayEventSound(&self->mpController->self200(), 4);
        }
    }
}

extern "C" int interactionSendSelectedToAim(sInteraction* self, int a, int sendPrompt) {
    int result = 0;
    cOrderUnit* selected = reinterpret_cast<cOrderUnit*>(cursorOf(self->mpController)->mpSelected);
    self->mpSelected = selected;
    if (!selected || !selected->getMoveController()) {
        return 0;
    }
    if (sendPrompt) {
        if (a == 1) {
            int kind = controllerStateSetGetCurrent()->interactionState()->getCommandKind(self);
            cursorOf(self->mpController)->sendKind4(1, kind, 1, 1, 0);
        } else {
            cursorOf(self->mpController)->sendKind4(0, 0, 0, 1, 1);
        }
    }
    cOrderUnit* target;
    if (self->mbCanUseCursor) {
        target = aimOf(self->mpController)->mpLockTarget;
        if (!target) {
            target = self->mpController->mpPicked;
        }
    } else {
        target = self->mpController->mpPicked;
    }
    if (target) {
        if (target != self->mpSelected) {
            self->mpSelected->clearOrderPoint();
            if (target->getGroupType() == 0x19 && target->isKindOf(&cBuildingImp::sClass)) {
                target = target->getControlTarget();
            }
            if (unitOwnersAreHostile(NET_OBJECT(target), NET_OBJECT(self->mpController->mpOwnUnit))) {
                if (target->isKindOf(&cCapturePoint::sClass)) {
                    if (target->getPassengerCount()) {
                        cursorOf(self->mpController)->setFlag276(1);
                    } else {
                        cursorOf(self->mpController)->setFlag278(1);
                    }
                } else {
                    cursorOf(self->mpController)->setFlag276(1);
                }
            } else {
                cursorOf(self->mpController)->setFlag278(1);
            }
            if (interactionOrderUnitToTarget(self, self->mpSelected, target, a)) {
                if (!self->mbCanUseCursor) {
                    bool hostile = false;
                    cOrderUnit* unit = self->mpController->mpOwnUnit;
                    if (unit && unitOwnersAreHostile(NET_OBJECT(target), NET_OBJECT(unit))) {
                        hostile = true;
                    }
                    cPlayerAim* aim = aimOf(self->mpController);
                    aim->mFlashFrames = 3;
                    aim->mbFlashHostile = hostile;
                }
                result = 1;
            }
        }
    } else if (aimIs170WithoutPick(aimOf(self->mpController))) {
        result = 1;
    } else if (gLevelSettings->mpSkuSpecificData->mbUseKWRevconsetup) {
        int hit = 0;
        if (aimOf(self->mpController)->mbHitPoint || aimOf(self->mpController)->mbWaterPoint) {
            hit = 1;
        }
        if (hit || hudIsAnyMenuOpen()) {
            cursorOf(self->mpController)->setFlag278(1);
            if (interactionOrderUnitToPointWithSeat(self, self->mpSelected, &aimOf(self->mpController)->mDecalPos, a)) {
                cPlayerAim* aim = aimOf(self->mpController);
                aim->mFlashFrames = 3;
                aim->mbFlashHostile = 0;
                result = 1;
            }
        }
    }
    if (result) {
        aimOf(self->mpController)->mTimer.mTime = 2.5f;
    }
    return result;
}

extern "C" int interactionOrderUnitToPointWithSeat(sInteraction* self, cOrderUnit* unit, sVector4* position, int a) {
    sVector4 point = *position;
    if (unit->mFlags2E8 & 1) {
        cOrderUnit* container = static_cast<cOrderUnit*>(containerOf(UNIT_OBJECT(unit)));
        if (container) {
            if (seatIsLocked(reinterpret_cast<sSeat*>(container->getSeat(unit->mSeatIndex)))) {
                return 0;
            }
            cOrderUnit* own = self->mpController->mpOwnUnit;
            sVector4 offset = psSub3(*position, own->getBody()->mPosition);
            cExitCarrierMessage event(&offset.x, 1.0f, false, 0.0f, 1);
            event.mFlag10 = 1;
            event.mpOwner = reinterpret_cast<cOrderOwner*>(own);
            event.send(&static_cast<cMsgQueue&>(*UNIT_OBJECT(unit)));
        }
    }
    psCopyVec4Pairs(point, position);
    if (gLevelSettings->mpSkuSpecificData->mbUseKWRevconsetup) {
        return interactionOrderUnitToPoint(&self->mpController->port(), unit, &point, a);
    }
    return 0;
}

extern "C" int interactionOrderUnitToTarget(sInteraction* self, cOrderUnit* unit, cOrderUnit* target, int a) {
    if (!unitIsActive(UNIT_OBJECT(target))) {
        return 0;
    }
    cOrderUnit* own = ownUnitOf(self);
    if (target->isKindOf(&cCapturePoint::sClass)) {
        if (unitOwnersAreAlliedCopy(NET_OBJECT(own), NET_OBJECT(target))) {
            if (isAlliedForeign(target, self)) {
                return 0;
            }
            if (reinterpret_cast<cCapturePoint*>(target)->mActive) {
                sVector4 position = target->mPosition;
                return interactionOrderUnitToPointWithSeat(self, unit, &position, a);
            }
            if (unit->isKindOf(&cTroop::sClass)) {
                return controllerPortOrderUnitToEnter(&self->mpController->port(), unit, target, 0, 0);
            }
            return interactionOrderUnitAttackTarget(self, unit, target, a);
        }
        if (unit->isKindOf(&cTroop::sClass)) {
            return controllerPortOrderUnitToEnter(&self->mpController->port(), unit, target, 0, 0);
        }
        cOrderUnit* other = carrierFindNearestPassenger(target, &unit->mPosition);
        if (other) {
            return interactionOrderUnitAttackTarget(self, unit, other, a);
        }
        return interactionOrderUnitAttackTarget(self, unit, target, a);
    }
    if (unitIsHostileTo(own, target)) {
        return interactionOrderUnitAttackTarget(self, unit, target, a);
    }
    cOrderUnit* building = 0;
    if (target->isKindOf(&cBuildingImp::sClass)) {
        building = target;
    }
    if (unit->isKindOf(&cCharacter::sClass) && building && !building->isFull()) {
        return controllerPortOrderUnitToEnter(&self->mpController->port(), unit, target, 0, 0);
    }
    return 0;
}

extern "C" int interactionOrderUnitAttackTarget(sInteraction* self, cOrderUnit* unit, cOrderUnit* target, int flags) {
    if ((flags & 4) && unit->isKindOf(&cUnitCarrier::sClass)) {
        cCarrierAttackOrderMessage event;
        event.mpOwner = reinterpret_cast<cOrderOwner*>(self->mpController->mpOwnUnit);
        event.mpTarget = target;
        event.mGroup = gEmptyUnitGroup;
        msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gCarrierAttackOrderMessageTypeIdGuard, gCarrierAttackOrderMessageTypeId));
    } else {
        cAttackTargetOrderMessage event(target, gEmptyUnitGroup, self->mpController->mpOwnUnit, true);
        msgQueueDispatch(unit->mMessages, &event, getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId));
    }
    return 1;
}

extern "C" int commandBarCountUnits(void* commandBar, int id) {
    sInteraction* self = static_cast<sInteraction*>(commandBar);
    return cursorOf(self->mpController)->findPrompt(id);
}

template <class L> static inline bool listIsEmpty(const L& l) { return l.mpFirst == l.mpEnd; }

extern "C" void interactionForwardToBottomActions(sInteraction* self, cOrderUnit* first, cOrderUnit* second, bool flag) {
    cForwardToBottomActionVisitor visitor(first, second, flag);
    cListedObject* end;
    cListedObject* it = gUnitPoolList.mpFirst;
    end = gUnitPoolList.mpEnd;
    if (!listIsEmpty(gUnitPoolList)) {
        do {
            cListedObject* cur = it;
            it = linkOf(cur)->mNext->object();
            cur->accept(&visitor);
        } while (it != end);
    }
}

extern "C" int interactionIsIdle(sInteraction* self) {
    return self->mPendingTarget == 0 && self->mPendingOrder == 0;
}

extern "C" void interactionUpdateCanUseCursor(sInteraction* self) {
    int noPointer = 0;
    cPlayerInput* view = gPlayerViews[self->mpController->mPlayerIndex];
    if (view->mpHandle) {
        if (!padIsDevType3(view->mpHandle)) {
            noPointer = 1;
        }
    }
    self->mbCanUseCursor = noPointer;
}

extern "C" int interactionIsBoardingKind(sInteraction* self, cOrderUnit* unit) {
    int result = 0;
    if (unit->getGroupType() == 0xE || unit->getGroupType() == 0x13 || unit->getGroupType() == 0x10 || unit->getGroupType() == 0x11) {
        result = 1;
    }
    return result;
}

int cInteractionState::isCommandPressed(sInteraction* ctx) {
    if (!controllerIsItemUsable(ctx->mpController, 0x2E)) {
        return 0;
    }
    int down = ctx->mpController->mItemDisabled2E ? 0 : ctx->mpController->mItem2E.mState1;
    if (down) {
        return 1;
    }
    return 0;
}

int cStickInteractionState::isCommandPressed(sInteraction* ctx) {
    int down = ctx->mpController->mItemDisabled2E ? 0 : ctx->mpController->mItem2E.mState1;
    if (!down) {
        return 0;
    }
    return 1;
}

void cInteractionState::releaseCursorEntity(sInteraction* ctx) {
    hudEntityClearKeepOnScreen(cursorOf(ctx->mpController)->mpEntity);
}

void cStickInteractionState::releaseCursorEntity(sInteraction*) {
}

int cInteractionState::getFollowOrderMode(sInteraction* ctx) {
    if (!controllerIsItemUsable(ctx->mpController, 0x2D)) {
        return 0;
    }
    int down = ctx->mpController->mItemDisabled2D ? 0 : ctx->mpController->mItem2D.mState3;
    if (down && !ctx->mpController->mbTransferHoldPassed) {
        return 2;
    }
    return 0;
}

int cStickInteractionState::getFollowOrderMode(sInteraction*) {
    return 1;
}

void cInteractionState::showTargetOnFollow(sInteraction* ctx) {
    cHUDUnitMarkerGroup* target = cursorOf(ctx->mpController)->mpEntity->mpHandle->mpTarget;
    if (target) {
        target->show();
    }
}

void cInteractionState::showTargetOnCommand(sInteraction* ctx) {
    cHUDUnitMarkerGroup* target = cursorOf(ctx->mpController)->mpEntity->mpHandle->mpTarget;
    if (target) {
        target->show();
    }
}

int cInteractionState::getCommandKind(sInteraction*) {
    return 1;
}

int cInteractionState::isTargetAllied(sInteraction* ctx) {
    if (aimFindObject(aimOf(ctx->mpController))) {
        cOrderUnit* unit = ctx->mpController->mpOwnUnit;
        if (unitOwnersAreAllied(NET_OBJECT(unit), NET_OBJECT(aimFindObject(aimOf(ctx->mpController)))) && ctx->mpController->mbAimLocked) {
            return 1;
        }
    }
    return 0;
}

int cControllerSet2InteractionState::isTargetAllied(sInteraction* ctx) {
    if (ctx->mpController->mTimer.mpTarget && unitOwnersAreAlliedCopy(NET_OBJECT(ctx->mpController->mpOwnUnit), NET_OBJECT(ctx->mpController->mTimer.mpTarget)) &&
        ctx->mpController->mActive) {
        return 1;
    }
    return 0;
}

int cPointerInteractionState::isTargetAllied(sInteraction* ctx) {
    if (ctx->mpController->mTimer.mpTarget && unitOwnersAreAlliedCopy(NET_OBJECT(ctx->mpController->mpOwnUnit), NET_OBJECT(ctx->mpController->mTimer.mpTarget)) &&
        ctx->mpController->mActive) {
        return 1;
    }
    return 0;
}

cOrderUnit* cInteractionState::getTargetObject(sInteraction* ctx) {
    if (cursorOf(ctx->mpController)->getTargetFlag() == 0 && ctx->mpController->mbAimLocked) {
        return aimFindObject(aimOf(ctx->mpController));
    }
    return 0;
}

cOrderUnit* cControllerSet2InteractionState::getTargetObject(sInteraction* ctx) {
    if (cursorOf(ctx->mpController)->getTargetFlag() == 0 && ctx->mpController->mActive) {
        return ctx->mpController->mTimer.mpTarget;
    }
    return 0;
}

cOrderUnit* cPointerInteractionState::getTargetObject(sInteraction* ctx) {
    if (cursorOf(ctx->mpController)->getTargetFlag() == 0 && ctx->mpController->mActive) {
        return ctx->mpController->mTimer.mpTarget;
    }
    return 0;
}

void cForwardToBottomActionVisitor::visit(void* element) {
    unitForwardToBottomAction(element, mpFirst, mpSecond, mFlag);
}

// slot 278 of the building classes' vtables
cUnitHolder* cBuildingImp::getUnitHolder() {
    return mpUnitHolder;
}

// an out-of-line constructor
cAttackTargetOrderMessage::cAttackTargetOrderMessage(cOrderUnit* target, sUnitGroup group, cOrderUnit* owner, bool flag) {
    mGroup = group;
    mpTarget = target;
    mpOwner = reinterpret_cast<cOrderOwner*>(owner);
    mFlag10 = flag;
}
