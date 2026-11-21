// Reflected class. The sounds of the HUD,
// each a cSoundBase pointer registered under its member name.
#ifndef GAME_CHUDSOUNDBLOCK_H
#define GAME_CHUDSOUNDBLOCK_H

#include "game/cBase.h"

class cSoundBase;
class cTypeList;
struct sVector4;
struct cObjectCreateArgs;

class cHUDSoundBlock : public cBase {
public:
    REFLECT_DECLARE(cHUDSoundBlock)

    cHUDSoundBlock();
    virtual ~cHUDSoundBlock();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  cSoundBase* mCall;
  cSoundBase* mSend;
  cSoundBase* mMoveSelection;
  cSoundBase* mNegativeMoveSelection;
  cSoundBase* mSelectItem;
  cSoundBase* mEnterLookMode;
  cSoundBase* mExitLookMode;
  cSoundBase* mTargetLock;
  cSoundBase* mControlTransfer;
  cSoundBase* mIncomingRadioMessage;
  cSoundBase* mLeavingMissionArea;
  cSoundBase* mMissileWarning;
  cSoundBase* mSendToAttack;
  cSoundBase* mDismiss;
  cSoundBase* mPrimaryObjectiveComplete;
  cSoundBase* mSecondaryObjectiveComplete;
  cSoundBase* mPauseTransition;
  cSoundBase* mPauseConfirm;
  cSoundBase* mPauseCancel;
  cSoundBase* mPauseNavigate;
  cSoundBase* mPausePopUp;
  cSoundBase* mStackExpand;
  cSoundBase* mStackCollapse;
  cSoundBase* mClearMessageQue;
  cSoundBase* mInstallationCaptureAlarmPlayer;
  cSoundBase* mInstallationCaptureAlarmEnemy;
  cSoundBase* mInstallationCapturedByPlayer;
  cSoundBase* mInstallationCapturedByEnemy;
  cSoundBase* mSonarPing;
  cSoundBase* mEnterMeleeCamMode;
  cSoundBase* mExitMeleeCamMode;
  cSoundBase* mTransfer;
  cSoundBase* mLockOn;
  cSoundBase* mLockOff;
  cSoundBase* mMissileLockLost;
  cSoundBase* mFacilitiesUnitRespawn;
  cSoundBase* mOxygenLow;
  cSoundBase* mUnitDied;
  cSoundBase* mLowHealth;
  cSoundBase* mCoopMarkerPlaced;
  cSoundBase* mTorpedoWarning;
  cSoundBase* mTorpedoLockLost;
  cSoundBase* mIneffectiveAttack;
};

extern "C" int soundBlockPlay(cHUDSoundBlock* block, int id, const sVector4* position);
extern "C" int soundBlockPlaySound(cHUDSoundBlock* block, int id, const sVector4* position, int a, int b);

#endif
