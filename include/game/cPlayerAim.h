// The aim of the local player's controller.
#ifndef GAME_CPLAYERAIM_H
#define GAME_CPLAYERAIM_H

#include "game/cAimTargetSearch.h"
#include "game/cAimUnitGroups.h"
#include "game/cObjectId.h"
#include "game/sU8Color.h"

class cOrderUnit;
class cKeptDecal;
class cPlayerController;

class cPlayerAim : public cAimTargetSearch {
public:
    cPlayerAim();
    ~cPlayerAim();

  cPlayerController* mpController;
    int mPlayerMask;                 // 1 or 2 by the player
  u8 mbFrozen;                  // the controls are frozen
  u8 pad_0D1[3];
  cOrderUnit* mpPicked;         // the object the aim picked
  union {
        s32 mObjectId;                  // gNoObject when none
        cObjectId mObjectIdRef;
    };
    u32 mPickedClass;
  f32 mPickedHealth;
  u8 mbHitPoint;                  // the world query found a point
  u8 mbWaterPoint;
  u8 pad_0E6[2];
  sVector4 mAimPoint;
  u8 mbGroundPoint;                  // set when mAimPoint is the ground point past the hit, clear for the hit itself
  u8 pad_0F9[3];
    f32 mAimPointHeight;                 // copies mAimPoint.y
  cOrderUnit* mpLockTarget;
  u32 mLockClass;
  s16 mDecalSprite;
  s16 mSecondDecalSprite;
  cKeptDecal* mpDecal;           // the aim's ground decal (decalCreateOnPoints), released for the aim each frame
  f32 mDecalScale;
  f32 mDecalAngle;
  s32 mFlashFrames;                // counts down, flashing the decal
  u8 mbFlashHostile;                  // the object the aim highlighted is hostile
  u8 pad_11D[3];
  sVector4 mDecalPos;
  sU8Color mColour130[4];
  sU8Color mColour140[2];
  cAimUnitGroups mUnitGroups;
  u8 mbGroupPickPending;
  u8 pad_171[0x18C - 0x171];
  u32 mPickFrame;
  u32 mPickCount;
  u8 pad_194[4];
  sVector4 mProbePosition;
  sVector4 mProbeNormal;
  u8 mProbeMask;
  u8 mProbeFlags;
    u8 mProbeCellX;
    u8 mProbeCellZ;
    u8 mProbeColour[4];
  u32 mpProbeObject;
  u8 pad_1C4[4];
};

extern "C" void aimInitForPlayer(cPlayerAim* self, cPlayerController* controller, int player);
extern "C" void aimReset(cPlayerAim* self);

#include "game/net/cPlayerController.h"

class cLevelSettings;
struct cProbeHit;
class cSKUSpecificData;
class cUnit;
struct sAimTimer;
struct sMatrix;
struct sSegment;
struct sU8Color;
struct sUnitCommander;
struct sWorldQueryRecord;
struct sVector4;
struct sWorldEntry;

struct sGUIBounds;

class cAimTargetSearch;
struct cObjectId;
struct sInteraction;

extern "C" {
cOrderUnit* aimGetCursorTarget(cAimTargetSearch* self);
int controllerGetActive(cPlayerController* controller);
int interactionCanUseCursor(sInteraction* self);
void objectIdAssign(cObjectId* dst, const cObjectId* src);
void* controllerGetCamera(cPlayerController* controller);
void aimSetFrozen(void* controls, int frozen);
f32 padGetCursorRoll();  // the pointer's roll (radians)
int canUseCursor();
int guiUpdateBoundsHit(sGUIBounds* bounds);
void guiUpdatePointer();
void guiDrawPointer();
bool probeHitIsFlag10Set(const cProbeHit* hit);
bool probeHitIsHit(const cProbeHit* hit);
cLevelSettings* levelSettingsGetInstance();
cSKUSpecificData* levelSettingsGetSkuSpecificData(cLevelSettings* settings);
cOrderUnit* aimFindObject(cPlayerAim* self);
f32 mathFmod(f32 x, f32 y);
int aimClearSearchMarks(cPlayerAim* self);
int aimIsPickedAllied(cPlayerAim* self);
int aimSearchConsiderUnit(cAimTargetSearch* self, f32 range, f32 other, cOrderUnit* unit, int check);
int controllerPortAskDriverToBoard(sUnitCommander* port, cOrderUnit* object);
int controllerPortOrderUnitToEnter(sUnitCommander* port, cOrderUnit* unit, cOrderUnit* target, bool a, bool b);
int controllerPortOrderUnitToGuard(sUnitCommander* port, cOrderUnit* unit, cOrderUnit* object);
int aimHasEmptyTarget(cPlayerAim* self);
int interactionClassifyUnitByArmyMasks(sUnitCommander* self, cOrderUnit* unit);
int interactionOrderUnitToPoint(sUnitCommander* port, cOrderUnit* unit, sVector4* position, int flags);
int objectIdIsNone(const cObjectId* id);
int worldQueryKeepNearestHitUnit(sWorldEntry* entry, sWorldQueryRecord* query, f32 distance);
sSegment* aimGetSegment(cAimTargetSearch* self);
sU8Color* aimGetColour(cPlayerAim* self, int a, int b);
sU8Color* aimGetFriendlyColour(cPlayerAim* self, int);
sU8Color* aimGetHostileColour(cPlayerAim* self, int);
sVector4* probeHitGetPosition(cProbeHit* hit);
u32 controllerPortGetAllegianceKinds(sUnitCommander* self);
u32 controllerPortGetAllegianceMask(sUnitCommander* self);
u32 controllerPortGetArmyMask(sUnitCommander* self);
u32 interactionWantsHostileDecal(sInteraction* self);
void aimComputePoint(cPlayerAim* self, sVector4* out);
void aimHitQueryConstruct(void*);
void aimPickTargetByAngle(cPlayerAim* self);
void aimPickUnderPointer(cAimTargetSearch* self);
void aimResetDecalScale(cPlayerAim* self);
void aimSearchClearCloseUnitTaken(cAimTargetSearch* self);
void aimSearchConsiderCloseUnit(cAimTargetSearch* self, f32 range, f32 other, cOrderUnit* unit);
void aimSearchConsiderUnitAtRange(cAimTargetSearch* self, f32 range, f32 other, cOrderUnit* unit);
void aimSearchReset(cAimTargetSearch* self, cPlayerController* controller, int value);
void aimSearchScoreUnit(cAimTargetSearch* self, cOrderUnit* unit);
void aimSearchSetSegment(cAimTargetSearch* self, cOrderUnit* viewer, cOrderUnit* target, int flag, f32 range);
void aimSearchUnmarkUnit(cAimTargetSearch* self, cUnit* unit);
void aimShrinkDecalScale(cPlayerAim* self, f32 time);
void aimTimerUpdate(sAimTimer* timer, int flag);
void aimTraceAimPoint(cPlayerAim* self, sVector4* out);
void aimUpdateReticuleLock(cPlayerAim* self);
void colourCopyU8(sU8Color* dst, const sU8Color* src);
void colourU8DefaultConstruct(sU8Color*);  // sU8Color's empty constructor (out of line)
void matrixDefaultConstruct(sMatrix*);  // the corners' empty constructor (out of line)
void objectIdSetNone(cObjectId* id);
void segmentCopy(sSegment* dst, const sSegment* src);
void targetedObjectSetId(const cObjectId* id);
u32 controllerPortGetPreferredKinds(sUnitCommander* self);  // cPlayerAim: the kinds the player prefers
f32 fabsf(f32 x);
int guiIsPointInsideEnabledBounds(const sGUIBounds* bounds);
}

#endif
