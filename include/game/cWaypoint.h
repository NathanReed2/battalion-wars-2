// Reflected class.
#ifndef GAME_CWAYPOINT_H
#define GAME_CWAYPOINT_H

#include "game/cWorldObject.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;

class cWaypoint : public cWorldObject {
public:
    REFLECT_DECLARE(cWaypoint)
    virtual ~cWaypoint();
    virtual void onLevelLoaded();                  // files the waypoint in the waypoint list, puts one without a height on the ground
    virtual int onUpdate();                   // returns 1
    virtual int getDrawKey() { return 0x20000000; }
    virtual int getUpdateKey() { return 0x20000000; }

    // the bits of mFlags: the items of the registered enum "eWaypointFlags"
    enum {
        WP_TOP_SPEED = 0x01,
        WP_FACE_DIRECTION_ON_PAUSE = 0x02,
        WP_FACE_DIRECTION_ON_STOP = 0x04,
        WP_ROAD_WAYPOINT = 0x08,
        WP_PAUSE_AT_WAYPOINT = 0x10,
        WP_CAMERA_WAYPOINT = 0x20,
        WP_ROAD_INFANTRY_ONLY = 0x40,
        WP_ROAD_INFO_DELETE_ADJACENT = 0x80
    };

    static cTypeList sBaseTypes;

    cWaypoint();
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  cWaypoint* mNextWP;          // properties "NextWP", "mOptionalNextWP1", "mOptionalNextWP2": the next
  cWaypoint* mOptionalNextWP1; // waypoints
  cWaypoint* mOptionalNextWP2;
  s32 mOwnerId;                  // gNoObject after construction; nothing reads it
  u32 mFlags;                  // bits 0, 1, 2, 4 and 0x10 are tested
  f32 mPauseTime;              // added to the game time when the unit arrives; property "mPauseTime"
  f32 mSpeed;                  // interpolated along the segment, divides the step
};

extern "C" f32 waypointGetPositionY(cWaypoint*);
extern "C" cWaypoint* waypointChooseNext(cWaypoint*, cWaypoint*);  // (waypoint, previous)

extern "C" {
void waypointDrawDebug();
}

#endif
