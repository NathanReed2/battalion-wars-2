// Filter for incoming "CV" battle-chatter messages.
#ifndef GAME_CARMYVOICEFILTER_H
#define GAME_CARMYVOICEFILTER_H

#include "game/gtypes.h"

// Network message with the 'CV' tag (0x4356); the cue name starts at +6.
struct sCommsMessage {
  u16 mTag;
  u8 pad_02;
  s8 mArmyCode;
  u8 pad_04[2];
  char mCue[1];
};

class cArmyVoiceFilter {
public:
    cArmyVoiceFilter() {
        for (int i = 0; i < 4; i++) {
            mArmyCode[i] = 0;
            mVariantCode[i] = 0;
        }
        mActive = 0;
    }
    virtual bool accepts(const sCommsMessage* message);        // tag 'CV', army code not ours, cue in the table
    void set(int slot, int army);
    bool hasCode(s8 code) const;

  s8 mArmyCode[4];         // one letter per player (WXTSUMA)
  s8 mVariantCode[4];      // second letter per player ('L' for index 4)
  u8 mActive;
};

extern cArmyVoiceFilter gCommsFilter;

#endif
