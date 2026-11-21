// A parameter of a Tequila node: a value, and the node that drives it when there is
// one. The nodes embed them;
// the readers keep one on the stack (the file reader fills it), the writers store it whole (tequilaWriteParam).
#ifndef GAME_STEQUILAPARAM_H
#define GAME_STEQUILAPARAM_H

#include "game/gtypes.h"
#include "game/tequilaAlloc.h"

class cTequilaNode;

struct sTequilaParam : sTequilaAllocated {
    sTequilaParam() : mfValue(0.0f), mpNode(0), mMode(0), mfPeriod(100.0f), mRandomPhase(0), mfTimeScale(1.0f), mChannel(0), mPhaseOffset(0) {}

    // freed with the engine's tequilaFree
    static void operator delete(void* block) { tequilaFree(block); }

  f32 mfValue;                 // the constant, or the scale of the node's value
  cTequilaNode* mpNode;        // the node the parameter is taken from (detach clears it)
  s32 mMode;                 // how the node is driven: 0 by the time, 1 by the particle's looping life, 2 by a frame intensity channel, 3 constant
  f32 mfPeriod;                 // the period of mode 1
  s32 mRandomPhase;                 // mode 1: the particle's random number shifts the phase
  f32 mfTimeScale;
  s32 mChannel;                 // mode 2: the channel of the frame's intensities
  s32 mPhaseOffset;
};

#endif
