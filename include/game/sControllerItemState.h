#ifndef GAME_SCONTROLLERITEMSTATE_H
#define GAME_SCONTROLLERITEMSTATE_H

#include "game/gtypes.h"

// A controller item's state bits (ReadControllerState 1 to 3).
struct sControllerItemState {
    u8 pad : 4;
    u8 mState4 : 1;                                         // bit 3: set for a second press within the item's timer
    u8 mState3 : 1;                                         // bit 2
    u8 mState1 : 1;                                         // bit 1
    u8 mState2 : 1;                                         // bit 0
};

#endif
