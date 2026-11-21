// One of the 96 mixer slots of the audio engine; slot i belongs to the
// AX voice of sAxChannel i.
#ifndef GAME_SVOICESLOT_H
#define GAME_SVOICESLOT_H

#include "game/gtypes.h"

struct sVoice;

struct sVoiceSlot {
  sVoice* mpVoice;         // the voice that plays on the slot
  u8 mBusy;                // the AX voice is taken
  u8 mPaused;              // stopped near its end and started again
  u8 mVolumeDirty;         // set by the volume changes
  u8 pad_07;
  f32 mLevel;              // the volume given to the AX voice
};

#endif
