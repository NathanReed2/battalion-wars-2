// Network message. Type id from cNetSkillMessageBase::getType.
#ifndef GAME_CNETSKILLMESSAGE_H
#define GAME_CNETSKILLMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetSkillMessageBase.h"

class cNetSkillMessage : public cNetObjectMessage, public cNetSkillMessageBase {
public:
    cNetSkillMessage() : mSkill(0.0f), mSkillUncertainty(1.0f) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetSkillMessageBase& readNew(cBitStream* stream);

  f32 mSkill;
  f32 mSkillUncertainty;
};

#endif
