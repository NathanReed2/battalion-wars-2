// The base of cPlayerAim: the target search the player's aim makes, its range and the
// timer of the target it keeps.
#ifndef GAME_CAIMTARGETSEARCH_H
#define GAME_CAIMTARGETSEARCH_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/sSegment.h"

class cOrderUnit;
class cPlayerController;
class cUnit;
class cAimTargetSearch;

// The search's scorer: a cUnit member function. The search stores it; nothing in the game calls it.
typedef f32 (cUnit::*tAimScore)(cAimTargetSearch* search);

// How long the aim keeps its last target (aimTimerUpdate).
struct sAimTimer {
  f32 mTime;
  cOrderUnit* mpTarget;         // moved to mpPreviousTarget when the time is up
  cOrderUnit* mpPreviousTarget;
  u8 mFlag;
};

class cAimTargetSearch {
public:
    cAimTargetSearch();
  cPlayerController* mpPlayerController;       // stores its second argument here (not cPlayerAim::mpController)
  int mMarkMask;                  // the third argument (cPlayerAim::mPlayerMask)
  cOrderUnit* mpBestUnit;         // the object the search picked
  f32 mBestAngleScore;
  u8 pad_10[8];
  sVector4 mViewForward;        // the viewer's forward when the candidate was scored
  u8 mbSkipMarkedUnits;                   // skip the units marked in mMarkMask while set
  u8 pad_29[3];
  s32 mSkippedMarkedCount;                  // cleared by the search, which walks the list again when it is positive
  sSegment mSegment;           // hands out its start, copies it

  f32 mLength;                 // the segment's length
  u32 mMask;                   // the search's mask
  f32 mRange;                  // the search's range ...
  f32 mTanRange;               // ... and its tangent
  cOrderUnit* mpViewer;          // an object the search never takes
  cOrderUnit* mpSearcher;          // the searching unit, or the unit in seat 0 of the carrier it is in
  cOrderUnit* mpExcludedObject;          // the search's object argument
  tAimScore mScore;            // the search's scorer
  u8 mbCloseUnitTaken;
  u8 mbPrimarySearch;                   // the search's flag argument
  u8 pad_7A[2];
  f32 mBestUnitTime;
  sAimTimer mTimer;
  u8 mbPointerPickHasRun;                   // set by the pointer pick
  u8 pad_91[0x98 - 0x91];
  sVector4 mAimDirection;      // the aim scorers of cUnit take its dot with the offset
  u32 mpPrimaryTarget;                  // the viewing object
    u8 pad_AC[0xB0 - 0xAC];
    sVector4 mOffsetToCandidate;             // the offset to the candidate (normalised by the scorers)
    f32 mBestScore;
    f32 mBestDistanceSq;
};

#endif
