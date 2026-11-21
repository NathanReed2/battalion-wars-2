// The GX write-gather pipe: the hardware register that vertex data and GX commands are written to (the SDK's GXWGFifo, with the game's member names).
#ifndef GAME_GX_FIFO_H
#define GAME_GX_FIFO_H

#include "game/gtypes.h"

union sGxFifo {
    u8 uc;
    u16 us;
    u32 ui;
    f32 f;
};

#define GX_FIFO_ADDRESS 0xCC008000u         // hardware register, as the SDK's WGPIPE

extern volatile sGxFifo gGxFifo : GX_FIFO_ADDRESS;  // volatile: a hardware register; every store goes to the pipe, none may merge or drop

#endif
