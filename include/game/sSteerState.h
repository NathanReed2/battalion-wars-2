// What a unit controller's steering and hit responses write (unitSteering): the speed limit, the push away
// obstacles, the goal push, the eight probe weights and their ring index. cCharacterMovementController holds it (from
// mSpeedLimit), and so does cSurfaceVehicleController (mSteerState; cHitHandler's view calls it mHitList).
#ifndef GAME_SSTEERSTATE_H
#define GAME_SSTEERSTATE_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cHitHandler;
class cMovementController;
struct sContactEvent;
class sTargetNode;

struct sSteerState {
  f32 mSpeedLimit;                 // cCharacterMovementController::mSpeedLimit
  u8 pad_04[4];
  sVector4 mPush;                  // away from what the unit touches
  sVector4 mGoal;                  // towards the waypoint
  sVector4 mAhead;                 // the route ahead
  f32 mProbe[8];                   // blocked weight per probe direction, 1 blocked, 0 free
  s8 mProbeIndex;                  // the direction probed next
  u8 mFlag;                        // set when a unit is hit from the side
  u8 pad_5A[6];
  sVector4 mToGoal;                // the flat vector to the position steered to
  f32 mBrakeWeight;
};

// the steering and hit responses that other files call
void vectorShorten(sVector4*, f32);
void hitRespondKind3(cHitHandler*, sContactEvent*, sSteerState*);
void hitRespondKind2(cHitHandler*, sContactEvent*, sSteerState*);
void hitRespondDefault(cHitHandler*, sContactEvent*, sSteerState*);
bool hitRespondCharacter(cHitHandler*, sContactEvent*, sSteerState*);
void steerAround(sSteerState*, const sVector4*, f32);
void steerAheadAcross(const sVector4*, const sVector4*, f32*, f32*);
void steerSeek(cMovementController*, const sVector4*, sSteerState*);
void steerFollowSegment(cMovementController*, const sTargetNode*, sSteerState*);
void steerRouteAhead(cMovementController*, const sTargetNode*, sSteerState*);
void steerHeadForSegmentEnd(cMovementController*, const sTargetNode*, sSteerState*);
int steerProbe(cMovementController*, sSteerState*, int, int, f32);

#endif
