// The co-op markers: each of the two co-op players owns one
// cObjectiveMarker that points at a unit (friend, enemy, capture point, mannable building) and tells the partner
// through KNET; the partner answers yes / no. The script functions "coopMarker<Kind>" and "coopMarkerYes / No" are
// called with the player index. Set up by a script command.
#ifndef GAME_NET_CCOOPMARKERS_H
#define GAME_NET_CCOOPMARKERS_H

#include "game/gtypes.h"

class cObjectiveMarker;
class cNetObject;
struct lua_State;

// The marker kinds; the name table of cCoopMarkers is indexed by them. COOP_PLACE is also the "no marker" state.
enum eCoopMarkerKind {
    COOP_FRIEND,
    COOP_ENEMY,
    COOP_CAPTURE_POINT,
    COOP_MGN,
    COOP_PLACE,
    COOP_KIND_5     // never set by the code; coOpMarkerUpdate has a case for it
};

#define COOP_MARKER_PLAYERS 4               // the arrays have 4 entries; only players 0 and 1 are ever set up (2 players)

class cCoopMarkers {
public:
    cCoopMarkers();
    static int getLocalPlayer();                                // my player index, -1 when none
    void init(lua_State* script, cObjectiveMarker* first, cObjectiveMarker* second, f32 value);
    void initArmies();
    void reset();
    void answer(int player, u8 agree);
    void clearForUnit(cNetObject* unit);
    void clear(int player);
    void setVisible(int player, int show);
    void setVisibleForUnit(cNetObject* unit, int show);
    void place(int player, cNetObject* target);
    void placeAt(int player, const f32* position);              // (empty)
    void placeSelected(int player);
    bool isShown(int player) const;
    static int getKind(cNetObject* target);
    void callScript(int player, const char* name);
    bool isMarking(int player, cNetObject* target) const;
    void playFeedback();

  cObjectiveMarker* mMarker[COOP_MARKER_PLAYERS];  // the marker of each player
  s32 mState[COOP_MARKER_PLAYERS];                 // eCoopMarkerKind; COOP_PLACE: no marker
  s32 mArmy[COOP_MARKER_PLAYERS];                  // army of each player, -1 until initArmies
  u8 mAnswered;                                    // 0 while the partner's marker waits for an answer
  u8 pad_31[3];
  lua_State* mpScript;                             // the state the marker functions run
  f32 mMarkerRangeSq;                                      // third argument of the set-up command; default 225.0
  f32 mTime;                                       // game time of the next marker on the selected unit
  u8 pad_40[8];
};

extern cCoopMarkers gCoopMarkers;

#endif
