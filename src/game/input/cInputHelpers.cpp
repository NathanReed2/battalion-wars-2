// The angle followers and histories and the CRC-32 checksum.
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
#include "game/cHardwarePad.h"
#include "game/hudTargetMarker.h"
#include "game/cWorldQuadtree.h"
#include "game/cInputHelpers.h"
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

const u32 sCrc32Table[256] = {   // the CRC-32 table (polynomial 0xEDB88320)
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988, 0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172, 0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924, 0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E, 0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0, 0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A, 0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC, 0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236, 0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38, 0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2, 0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94, 0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};

u8 gPointerButtonDown;                         // the pointer button is down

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

// an angle brought into [-pi, pi] by one turn
static inline f32 wrapAngle(f32 angle) {
    if (angle > 3.1415927f) {
        angle -= 6.2831855f;
    } else if (angle < -3.1415927f) {
        angle += 6.2831855f;
    }
    return angle;
}

// the speed through the double fabs, and the rate's clamp
extern "C" void angleFollowerUpdate(sAngleFollower* self, f32 target, f32 current) {
    f32 diff = target - current;
    if (self->mWrapAngle) {
        wrapAngle(diff);
    }
    f32 step = self->mStepScale * (self->mLimit * self->mStepFraction);
    f32 distance = fabsFloat(diff);
    f32 speed = (f32)fabsDouble(self->mSpeed);
    self->mStepScale *= 1.1f;
    self->mStepScale = minByDifference(self->mStepScale, 1.0f);
    if (distance <= step || distance <= speed) {
        self->mSpeed = diff;
        return;
    }
    if (0.0f < diff) {
        self->mSpeed = self->mSpeed + step;
    } else {
        self->mSpeed = self->mSpeed - step;
    }
    if (self->mSpeed < -distance) {
        self->mSpeed = -distance;
    }
    if (self->mSpeed > distance) {
        self->mSpeed = distance;
    }
    if (self->mSpeed < -self->mLimit) {
        self->mSpeed = -self->mLimit;
    }
    if (self->mSpeed > self->mLimit) {
        self->mSpeed = self->mLimit;
    }
}

extern "C" void angleHistoryInit(sAngleHistory* self, int count, f32 value) {
    self->mCount = count;
    self->mIndex = 0;
    angleHistoryFill(self, value);
}

extern "C" void angleHistoryFill(sAngleHistory* self, f32 value) {
    for (int i = 0; i < self->mCount; i++) {
        self->mSamples[i] = value;
    }
}

extern "C" void angleHistoryPush(sAngleHistory* self, f32 angle) {
    self->mIndex++;
    if (self->mIndex == self->mCount) {
        self->mIndex = 0;
    }
    if (angle > 3.1415927f) {
        angle -= 6.2831855f;
    } else if (angle < -3.1415927f) {
        angle += 6.2831855f;
    }
    self->mSamples[self->mIndex] = angle;
}

extern "C" void angleHistoryBlendToNewest(sAngleHistory* self, f32 weight) {
    for (int i = 0; i < self->mCount; i++) {
        f32 difference = self->mSamples[self->mIndex] - self->mSamples[i];
        if (difference > 3.1415927f) {
            difference -= 6.2831855f;
        } else if (difference < -3.1415927f) {
            difference += 6.2831855f;
        }
        self->mSamples[i] = weight * difference + self->mSamples[i];
        wrapAngle(self->mSamples[i]);
    }
}

extern "C" f32 angleHistoryGetOldest(sAngleHistory* self) {
    int next = self->mIndex + 1;
    if (next == self->mCount) {
        next = 0;
    }
    return self->mSamples[next];
}

extern "C" sChecksum* checksumInitFromData(sChecksum* self, const void* data, u32 size) {
    self->mValue = 0;
    checksumUpdate(self, static_cast<const char*>(data), size);
    return self;
}

extern "C" sChecksum* __dt__9sChecksumFv(sChecksum* self, int flag) {
    if (self != 0 && flag > 0) {
        operator delete(self);
    }
    return self;
}

// one CRC-32 step over a byte
#define CHECKSUM_STEP(self, data) (self)->mValue = ((self)->mValue >> 8) ^ sCrc32Table[((self)->mValue ^ *data++) & 0xFF]

// adds the bytes to the CRC-32 (complemented before and after)
extern "C" void checksumUpdate(sChecksum* self, const char* data, u32 size) {
    self->mValue ^= 0xFFFFFFFF;
    while (size >= 8) {
        size -= 8;
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
        CHECKSUM_STEP(self, data);
    }
    if (size != 0) {
        do {
            CHECKSUM_STEP(self, data);
        } while (--size != 0);
    }
    self->mValue ^= 0xFFFFFFFF;
}
