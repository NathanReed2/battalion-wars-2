// Lobby message base with a ranged int, a float and four bytes; the
// next base follows. Its write/read call cNetObjectMessage's first.
#ifndef GAME_CNETUNITSTATEMESSAGE_H
#define GAME_CNETUNITSTATEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/knet_pools.h"
#include "game/net/cNetObjectMessage.h"

class cNetUnitStateMessage : public cNetObjectMessage {
public:
    cNetUnitStateMessage() : mMode(0), mElevation(0.0f), mTargetObjectId(0xFF), mHealthStep(0xF), mSequence(0), mbFiredThisFrame(0) {}
    virtual void dispatch(void* ctx);       // registers the object under a type id taken from a shared counter
    void write(cBitStream* stream) const;
    void read(cBitStream* stream);
    static void operator delete(void* block) { getObjectPool()->free(block); }

  int mMode;                   // [0, 3]: 2-bit value
  f32 mElevation;                  // [-pi/2, pi/2] in 8 bits
  u8 mTargetObjectId;
  u8 mHealthStep;
  u8 mSequence;                   // 4 bits
  u8 mbFiredThisFrame;                   // bool
};

#endif
