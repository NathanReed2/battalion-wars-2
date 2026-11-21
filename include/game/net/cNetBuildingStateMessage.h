// Network message. Type id from cNetBuildingStateMessageBase::getType.
#ifndef GAME_CNETBUILDINGSTATEMESSAGE_H
#define GAME_CNETBUILDINGSTATEMESSAGE_H

#include "game/net/cNetUnitStateMessage.h"
#include "game/net/cNetBuildingStateMessageBase.h"
#include "game/net/sNetByteList.h"

class cNetBuildingStateMessage : public cNetUnitStateMessage, public cNetBuildingStateMessageBase {
public:
    cNetBuildingStateMessage() : mYaw(0.0f), mbCapturePoint(0), mFlagHeightPercent(0), mHolderArmy(0) {
        for (int i = 0; i < 9; i++) {
            mSlotTargetIds.mTargetIds[i] = 0xFF;
        }
        mSlotTargetIds.mCount = 0;
    }
#ifdef NETGAME_MESSAGE_SLOTS_LATE
    ~cNetBuildingStateMessage();
#else
    ~cNetBuildingStateMessage() {}
#endif
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetBuildingStateMessageBase& readNew(cBitStream* stream);

  f32 mYaw;  // yaw, sent when mbCapturePoint is 0
  u8 mbCapturePoint;  // bool
  u8 mFlagHeightPercent;
  s8 mHolderArmy;
  sNetByteList mSlotTargetIds;  // sent when mbCapturePoint is 0
};

#endif
