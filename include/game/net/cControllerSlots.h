// cControllerSlots: bit masks over the four Wii Remote channels (the Wii's channel count, not a player limit) and the
// controller table they index.
#ifndef GAME_NET_CCONTROLLERSLOTS_H
#define GAME_NET_CCONTROLLERSLOTS_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/cControllerTable.h"       // CONTROLLER_SLOTS, gControllerTable
#include "game/sWiiRemoteState.h"

// One Wii Remote controller.
struct cWiiRemote {
  sVector3 mAcceleration;
  sWiiRemoteState mState;     // cleared by the constructor
    int mExtraButtons;
    u8 mMotorRequest[4];            // {0, 0, 1, 0} after cControllerTable::resetStates
    u8 mChannel;
    u8 pad_C1[3];
    int mConnectionState;              // 0 = connected
    int mDisconnectFrames;
    int mReconnectFrames;
#if BUILD_VERSION >= BW2_EU
    // EU: who holds the remote to the HOME button, a mask (HOME_ONLY_WATCHER, HOME_ONLY_MENU) in place of one flag
  u32 mHomeButtonOnlyMask;
    bool isHomeButtonOnly() const { return mHomeButtonOnlyMask != 0; }
  u8 mbDpdEnabled;
  u8 pad_D5[3];
#else
    u8 mbHomeButtonOnly;              // set by the controller watcher while it has the game paused
    u8 mbDpdEnabled;
    u8 pad_D2[2];
#endif
  int mDeviceKind;              // 1 = none (EU)
  f32 mMeanDist;               // mean dist of the samples read last; padCreateFreelist makes 0xDC-byte blocks (EU 0xE0)
};

#if BUILD_VERSION >= BW2_EU
enum {
    HOME_ONLY_WATCHER = 1 << 0,  // the controller watcher has the game paused
    HOME_ONLY_MENU = 1 << 1,     // the HOME Menu is open
};
#endif

class cControllerSlots {
public:
    static cWiiRemote** getControllers();
    int getReadyMask() const;
    int getMismatchMask(u32 value) const;

  u16 mMaskA : 4;           // slots counted as ready
    u16 mMaskB : 4;                     // slots that are expected
    u16 pad_0 : 8;
  u16 mCount;
  u32 mValue;
};

#endif
