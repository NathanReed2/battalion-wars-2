// The state object that cCharacter creates in a network game:
// the motion state cMotionNetSender, a cNetCharacterStateMessage message and a word.
#ifndef GAME_CCHARACTERNETSTATE_H
#define GAME_CCHARACTERNETSTATE_H

#include "game/cMotionNetSender.h"
#include "game/net/cNetCharacterStateMessage.h"

class cCharacterNetState : public cMotionNetSender {
public:
    cCharacterNetState(cUnit* owner) : cMotionNetSender(owner), mUnchangedSendCount(0) {}
    virtual ~cCharacterNetState();
    virtual f32 getStateSendInterval(int slow);
    virtual void sendState();

  cNetCharacterStateMessage mMessage2;
  u32 mUnchangedSendCount;                      // how many times in a row the same state was sent
};

#endif
