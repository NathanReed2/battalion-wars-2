// The four Wii Remote controllers and the timer alarm that polls them.
#ifndef GAME_CCONTROLLERTABLE_H
#define GAME_CCONTROLLERTABLE_H

#include "game/gtypes.h"

#define CONTROLLER_SLOTS 4      // Wii Remote channels

struct cWiiRemote;       // one controller (net/cControllerSlots.h)
struct OSAlarm;
struct OSContext;

class cControllerTable {
public:
    cControllerTable();
    ~cControllerTable();
    void create();
    void destroy();
    static void onAlarm(OSAlarm*, OSContext*);
    void startPolling(u32);
    void stopPolling();
    void shutdown();
    void resetStates();
    void update();
    void resetIdleTime();
    void setIdleTimeout(f32);

  cWiiRemote* mpController[CONTROLLER_SLOTS];
  f32 mIdleTime;
  int mbIdleTimedOut;
  f32 mIdleTimeout;            // -1 = none
  u32 mPollsPerFrame;          // 0 = the alarm is not created yet
};

extern cControllerTable gControllerTable;

#endif
