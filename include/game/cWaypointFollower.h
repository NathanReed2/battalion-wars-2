// A follower of the waypoint chain: a spline through four points, with the position on its middle
// segment; embedded in the camera objects. It has no vtable.
#ifndef GAME_CWAYPOINTFOLLOWER_H
#define GAME_CWAYPOINTFOLLOWER_H

#include "game/sVector4.h"

class cWaypoint;

class cWaypointFollower {
public:
    int start(cWaypoint* waypoint);                     // 1 when there is a waypoint
    void carryOver();
    void resetProgress();
    void reset();
    int update();                                       // 0 / 1 (chain ended) / 2 (moved)
    sVector4 evaluate(f32 t);                           // on the middle segment
    void updatePosition();
    int advance(bool carry);                            // 0 none, 1 no waypoint after, 2 moved on

  sVector4 mPoints[4];                     // the spline: before, from, to, after
  u8 pad_40[0x10];
  s32 mState;                              // 3 after reset
  u8 pad_54[4];
  f32 mProgress;                           // 0..1 along the middle segment
  f32 mWait;                               // seconds left at the waypoint
  sVector4 mPosition;
  cWaypoint* mpTo;
  cWaypoint* mpFrom;
  u32 mFlags;                              // bit 0: straight line (the waypoint's flag 0x20 clears it)
  u32 mSteps;                              // incremented by each start / advance
};

#endif
