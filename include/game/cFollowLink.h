// The unit's order link and the list of
// linked orders behind it. A unit leads the list it owns or follows
// the list of another unit; the lists keep their nodes sorted by the unit's group type.
#ifndef GAME_CFOLLOWLINK_H
#define GAME_CFOLLOWLINK_H

#include "game/gtypes.h"

class cUnit;
class cFollowLink;
class cFollowerList;
class sTargetNode;

// The links of the follower list B: the pointers lead to the next node, which has its own links.
struct sOrderLinks {
    cFollowLink* mpNext;
    cFollowLink* mpPrev;
};

class cFollowLink {
public:
    cFollowLink(cUnit*);
    virtual ~cFollowLink();

    void disband();
    void update();                                           // once a frame from the unit's tick
    void handOver();                                         // a leader with followers passes them to its successor
    void releaseFollowers(int mode);                         // detaches every follower (mode 1: gives each a fresh order), then itself
    bool createFollowers();                                  // a list from the game's pool, nonzero when there was one
    void leave();                                            // detaches when it leads or follows
    void detach();
    int getLinkKind();                                       // 1 leads a list, 2 follows one, 0 neither
    void moveFollowers(cFollowLink*);                       // detaches every follower and gives it to the other
    void follow(cFollowLink*);
    void replaceWith(cFollowLink*);
    sTargetNode* getCurrentWaypoint();                       // node number mCurrentWaypointIndex of the followed list

  sOrderLinks mLinks;                           // while it follows a list
  cUnit* mpUnit;
  cFollowerList* mpFollowers;                    // the list this unit leads
  cFollowerList* mpFollowing;                    // the list it follows
  int mCurrentWaypointIndex;
  int mRefreshCountdown;
  int mJoinDelay;
};

extern "C" {
cFollowLink* orderListPickSuccessor(cFollowerList* list);
f32 mathTwiceAPlusB(f32 a, f32 b);
int orderListUpdateSummary(cFollowerList* list);
sTargetNode* orderListAddWaypoint(cFollowerList* list);  // a new waypoint at the end of list A, 0 when the pool is empty
void orderListAssignWaypoints(cFollowerList* list);
}

#endif
