// the network damage sender
#include "game/cMovingUnit.h"
#include "game/net/cGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cOrder.h"
#include "game/cNetDamageSender.h"
#include "game/net/cNetDamageMessage.h"

// sends the owner's byte and the value to the other machines
void cNetDamageSender::sendDamage(u8 flag, f32 value) {
    cNetDamageMessage message;
    message.mObjectId = mpOwner->mUnitNumber;
    message.mDamage = value;
    message.mAttackerId = flag;
    if (gGame.mIsNetworkGame) {
        gGame.mpSession->mpMessages->queueDamage(message);
    }
}
