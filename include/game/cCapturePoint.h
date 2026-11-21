// Reflected class. Base cBuildingImp.
#ifndef GAME_CCAPTUREPOINT_H
#define GAME_CCAPTUREPOINT_H

#include "game/cBuildingImp.h"
#include "game/net/cEffectEmitter.h"

class cCapturePointBase;
class cNodeHierarchy;
class cModelInstance;
class cSprite;
class cTequilaEffect;
class cUnit;
struct sVector4;
class cCapturePoint;
class cObjectCreateArgs;

// cCapturePoint's free functions (the one declaration of each; C names)
extern "C" {
u8 capturePointGetFlagHeightPercent(cCapturePoint* point);
int capturePointGetHolderArmy(cCapturePoint* point);
void capturePointSetFlagHeight(cCapturePoint* point, int side, u8 percent, int a);
void capturePointReleaseVoices(cCapturePoint* point);
void capturePointUpdate(cCapturePoint* point, int value);
void capturePointUpdateOccupant(cCapturePoint* point, int value);
void capturePointFindFlagPosition(cCapturePoint* point);
void capturePointPlayOwnedSound(cCapturePoint* point);
cNodeHierarchy* capturePointGetOccupantFlag(cCapturePoint* point);
void capturePointRaiseFlag(cCapturePoint* point);
void capturePointLowerFlag(cCapturePoint* point);
void capturePointLowerFlagNaturally(cCapturePoint* point);
f32 capturePointGetRaiseSpeed(cCapturePoint* point);
void capturePointPlaceFlagModel(cCapturePoint* point);
f32 capturePointGetFlagHeightFraction(cCapturePoint* point);
u32 capturePointGetOccupantArmy(cCapturePoint* point);
void capturePointSetFlagModel(cCapturePoint* point, cNodeHierarchy* flag);
void capturePointStartMastEffect(cCapturePoint* point, int army);
void capturePointStartTopEffect(cCapturePoint* point, int army);
void capturePointNotifyOccupants(cCapturePoint* point, int report);
void capturePointPlayEvent(cCapturePoint* point, int event);
void capturePointStartPulleySound(cCapturePoint* point);
void capturePointStopPulleySound(cCapturePoint* point);
void capturePointCheckAlliedOccupant(cCapturePoint* point);
void capturePointStartCapture(cCapturePoint* point, cUnit* unit);
int capturePointHasActiveEnemyOccupant(cCapturePoint* point);
bool capturePointCanBeCaptured(cCapturePoint* point);
int capturePointFindEntry(cCapturePoint* point, cUnit* unit);
bool capturePointIsEntryHeldBy(cCapturePoint* point, int entry, cUnit* unit);
void capturePointReleaseEntry(cCapturePoint* point, int entry, cUnit* unit);
void capturePointClaimEntry(cCapturePoint* point, int entry, cUnit* unit);
void capturePointGetEntryPosition(cCapturePoint* point, int entry, sVector4* out);
}

// An entry of mEntries: a position and the unit using it
struct sCapturePointEntry {
  f32 mX;                      // measures the squared distance to it
  f32 mZ;
  u8 mbActive;                    // 0 skips the entry
  u8 mbClaimed;                    // clears it, sets it
  u8 pad_A[2];
  f32 mExpireTime;                   // store the game time (gGameTime) + 1.0f
  cUnit* mpUnit;               // compares it with a unit
};

class cCapturePoint : public cBuildingImp {
public:
    cCapturePoint();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;
    virtual ~cCapturePoint();

    // overrides of cBuildingImp's virtuals (and the ones it inherits)
    virtual void onLevelLoaded();
    virtual void onLevelStart();
    virtual int isRadarFlashing();                                           // (1 when mFlags & 0x40 or mPhysEngine != 2)
    virtual void draw();
    virtual int onUpdate();
    virtual int getDrawKey();                                           // returns 0x60000000
    virtual int getUpdateKey();                                           // returns 0x60000000
    virtual int getAimPoint(sVector4* position, cAttachedWeapon*, int);
    virtual cUnitBase* getInfo();
    virtual int getUnitSortKey();                                          // returns 0x50000000
    virtual u32 getTypeFlags();
    virtual cObjectIdRef unloadSeat(u8 seat, const sVector3* position, f32 unused, u8 send);
    virtual void onKilled(cUnit* unit, int, int);
    virtual cOrder* createDefaultOrder(int);
    virtual int getEffectiveArmy();
    virtual cSprite* getSprite();                                   // (b getSprite__5cUnitFv)
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual cUnitCarrierBase* getCarrierBase();
    virtual int chooseSeatForUnit(cUnit* unit, int flag);
    virtual int getBoardingSeat(cOrderUnit* unit);
    virtual void onSeatTaken(sSeat*);
    virtual cBuildingImpBase* getBase() const;                      // (mBase)

    REFLECT_DECLARE(cCapturePoint)

    virtual cCapturePointBase* getCapturePointBase();               // returns mBase; defined in cOccupyCapturePointOrder
    virtual s8 getHealthPercent();
    virtual int getCaptureState();                                          // returns 0
    virtual bool hasFreeSeat();                                         // (a usable seat with no unit whose mPositionBlend[i] is at most the game time gGameTime)

  cCapturePointBase* mBase;      // registered "mBase"
  cNodeHierarchy* mCurrentFlag;  // registered "mCurrentFlag"
  cModelInstance* mpFlagModel;     // the instance made from mCurrentFlag (new cModelInstance(flag, point, 1)); draw draws it
  f32 mFlagHeight;               // the flag's height
  f32 mFlagHeightMax;
  f32 mFlagSwingAngle;
  f32 mFlagSwingSpeed;
  u8 pad_62C[4];
  sVector4Copy mFlagPosition;    // the position of the model's node of type 0x9D (the unit's position without one); mFlagHeight follows from it
  bool mActive;                  // GetState reads 0 while clear
  u8 mbFlagWasLowered;
  u8 mbHasBeenCaptured;
  u8 pad_643;
  s32 mFlagState;                   // CheckCapturePoint's fifth argument must equal it
  f32 mSeatReservedUntil[10];               // reads one per seat
  cUnit* mpSeatReservedFor[10];           // the unit each seat is held for (chooseSeatForUnit)
  u32 mPulleyVoice;              // the pulley loop sound
  u32 mVoices[3];                // capturePointReleaseVoices: soundReleaseVoice on each, then 0
  u32 mSavedShapeFlags;          // saves the model's mShapeFlags, onAddToWorld puts them back
  s32 mHolderArmy;                   // 7 in the constructor
  f32 mNextOwnedSoundTime;
  cTequilaEffect* mpCurrentEffect;   // the mast or top effect mEmitter plays
  cEffectEmitter mEmitter;
  sCapturePointEntry mEntries[24];
};

#endif
