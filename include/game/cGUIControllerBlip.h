// Reflected class. A short rumble the front end's pages
// ask for (the page stack's mpBlip): it fires once its time passed and runs the first player view's rumble.
#ifndef GAME_CGUICONTROLLERBLIP_H
#define GAME_CGUICONTROLLERBLIP_H

#include "game/cEntity.h"

class cTypeList;
struct cObjectCreateArgs;

class cGUIControllerBlip : public cEntity {
public:
    REFLECT_DECLARE(cGUIControllerBlip)

    cGUIControllerBlip();
    virtual ~cGUIControllerBlip() {}
    virtual void onLevelLoaded();                                          // becomes the page stack's blip

    static cTypeList sBaseTypes;
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

  u8 mPending;                                         // fires it and clears this
  u8 pad_15[3];
  f32 mDuration;                                       // property mDuration ("sFloat32")
  u8 mStartStrength;                                   // property mStartStrength
  u8 mEndStrength;                                     // property mEndStrength
  u8 pad_1E[2];
  f32 mTimeout;                                        // property mTimeout: the least time between two blips
  f32 mLastTime;                                       // time of the last blip
};

extern "C" {
void controllerBlipReset(cGUIControllerBlip* blip);
void controllerBlipStopRumble(cGUIControllerBlip* blip);
void controllerBlipUpdate(cGUIControllerBlip* blip, f32 time);
}

#endif
