// The audio engine's state for one AX voice.
#ifndef GAME_SAXCHANNEL_H
#define GAME_SAXCHANNEL_H

#include "game/gtypes.h"
#include "game/sDspHeader.h"

typedef struct _AXVPB AXVPB;

struct sAxChannel {
  u8 pad_00[4];
  AXVPB* mpVoice;          // from AXAcquireVoice, 0: none
  sDspHeader mHeader;      // the sample's header, handed to the AX voice
  u32 mData;               // the sample's data address (cSample::mData)
};

#endif
