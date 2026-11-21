// Reflected class. The type data of a capture point (flag pole and
// radio mast).
// The destructor is the implicit one (no user code).
#ifndef GAME_CCAPTUREPOINTBASE_H
#define GAME_CCAPTUREPOINTBASE_H

#include "game/cBuildingImpBase.h"

class cNodeHierarchy;

class cCapturePointBase : public cBuildingImpBase {
public:
    REFLECT_DECLARE(cCapturePointBase)                                  // getClass, getClassName, getProperty, setProperty,

    cCapturePointBase();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    // the flag model of an army (0-6; 5 has none), the members from mFlagGood on
    cNodeHierarchy* flagOf(int army) { return (&mFlagGood)[army]; }
    // the radio mast's effects of an army (0-6), from RadioMastEffect_WesternFrontier / RadioTopEffect_WesternFrontier on
    cTequilaEffect* mastEffectOf(int army) { return (&RadioMastEffect_WesternFrontier)[army]; }
    cTequilaEffect* topEffectOf(int army) { return (&RadioTopEffect_WesternFrontier)[army]; }
    // the sound of a capture event
    cSoundBase* eventSoundOf(int event) { return (&NeutralFlagCapturedByEnemy)[event]; }

    // members in registration order
    cNodeHierarchy* mFlagGood;
  cNodeHierarchy* mFlagBad;
  cNodeHierarchy* mFlagTundran;
  cNodeHierarchy* mFlagSolar;
  cNodeHierarchy* mFlagUnderWorld;
  u8 pad_3E0[4];                              // not registered, not stored by the constructor
  cNodeHierarchy* mFlagAnglo;
  f32 mRaiseLowerSpeed;
  f32 mNaturalFallSpeed;
  s32 mRaiseAnimType;                         // eRaiseAnimType; an index into the table
  s32 mCapturePointType;                      // eCapturePointType; tileGridVisitObject compares it with 0 (sphere of the model) and 1 (contact tree)
  s32 mWindBlowFlag;                          // eBoolean
  s32 mCaptureOnceOnly;                       // eBoolean
  cSoundBase* NeutralFlagCapturedByEnemy;
  cSoundBase* NeutralFlagCapturedByAllied;
  cSoundBase* NeutralFlagOwnedByEnemy;
  cSoundBase* NeutralFlagOwnedByAllied;
  cSoundBase* CapturedFlagOccupiedByEnemy;
  cSoundBase* CapturedFlagOccupiedByAllied;
  cSoundBase* CapturedFlagTakenByEnemy;
  cSoundBase* CapturedFlagTakenByAllied;
  cSoundBase* NeutralFlagBeingCapturedByAlliedUnderAttack;
  cSoundBase* mPulleyLoopSound;
  cTequilaEffect* RadioMastEffect_WesternFrontier;
  cTequilaEffect* RadioMastEffect_Xylvanian;
  cTequilaEffect* RadioMastEffect_TundranTerritories;
  cTequilaEffect* RadioMastEffect_SolarEmpire;
  cTequilaEffect* RadioMastEffect_UnderWorld;
  u32 RadioMastEffect_Neutral;                                // stored 0 by the constructor, not registered
  cTequilaEffect* RadioMastEffect_AngloIsles;
  cTequilaEffect* RadioTopEffect_WesternFrontier;
  cTequilaEffect* RadioTopEffect_Xylvanian;
  cTequilaEffect* RadioTopEffect_TundranTerritories;
  cTequilaEffect* RadioTopEffect_SolarEmpire;
  cTequilaEffect* RadioTopEffect_UnderWorld;
  u32 RadioTopEffect_Neutral;                                // stored 0 by the constructor, not registered
  cTequilaEffect* RadioTopEffect_AngloIsles;
};

#endif
