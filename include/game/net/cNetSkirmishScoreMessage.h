// Network message. Type id from cNetSkirmishScoreMessageBase::getType.
#ifndef GAME_CNETSKIRMISHSCOREMESSAGE_H
#define GAME_CNETSKIRMISHSCOREMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetSkirmishScoreMessageBase.h"

class cNetSkirmishScoreMessage : public cNetObjectMessage, public cNetSkirmishScoreMessageBase {
public:
    cNetSkirmishScoreMessage() {
        for (int i = 0; i < 7; i++) {
            mScores[i] = 0;
            for (int j = 0; j < 4; j++) {
                mKills[i][j] = 0;
            }
        }
    }
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetSkirmishScoreMessageBase& readNew(cBitStream* stream);

  u32 mScores[7];   // 14 bits each
  u32 mKills[7][4];  // 8 bits each
};

#endif
