// A troop's voice player: queues the
// lines (cTroopVoiceMessageBase) its manager knows by id, three queues by priority, and plays them one at a time.
#ifndef GAME_CTROOPVOICEPLAYER_H
#define GAME_CTROOPVOICEPLAYER_H

#include "game/gtypes.h"

class cTroopVoiceManagerBase;
class cTroopVoiceMessageBase;
class cTroopVoiceMessageQueueItem;
class cUnit;
class sVector4;

class cTroopVoicePlayer {
public:
    cTroopVoicePlayer(cTroopVoiceManagerBase* manager, int slot, cUnit* owner);
    void update(const sVector4* position);                          // once per frame
    void queue(int id);                                             // puts the message in its priority's queue
    cTroopVoiceMessageBase* getMessage(int id);
    void play(cTroopVoiceMessageBase* message, int id, f32 now);
    cTroopVoiceMessageQueueItem* popQueued();                                  // the first of the queues, most urgent first
    bool hasQueued(u32 priorities);                                 // a message waits in the first n queues
    void stop();                                                    // cuts the voice off
    void dropExpired(f32 now);                                      // removes the queued messages that timed out
    bool isInRange(f32 range);                                      // the position is nearer to a listener than this
    void startRadio(int id);
    static void voiceEnded(void* voice, cTroopVoicePlayer* player);      // the voice's end callback

  cTroopVoiceManagerBase* mManager;
  u32 mHandle;                    // the voice playing (0: none)
  cTroopVoiceMessageQueueItem* mPlaying;     // the queue entry it plays
  const sVector4* mPosition;      // the troop's position
  cTroopVoiceMessageQueueItem* mQueueHead[3];    // by priority
  cTroopVoiceMessageQueueItem* mQueueTail[3];
  f32 mNextPlay[47];              // by message id: the time it may play again
  u8 mQueued[47];                 // by message id: entries in the queues and the one playing
  int mInstance;                  // counted up by the constructor
  int mSlot;                      // indexes sPlaying
  int mRadioId;                   // message id of the radio line in effect (0x30: none)
  f32 mRadioEnd;                  // when it ends
  f32 mDelay;                     // the delay before the playing message starts
  cUnit* mOwner;
};

#endif
