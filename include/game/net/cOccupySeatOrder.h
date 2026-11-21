// A behaviour of a unit that is sent to another unit (derived: cOccupyCarrierOrder, the
// behaviour in cOccupyCapturePointOrder): it listens to four message classes, the boarding request among them.
#ifndef GAME_COCCUPYSEATORDER_H
#define GAME_COCCUPYSEATORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/sVector4.h"
#include "game/net/cMsgNode.h"

struct cModelNode;
class cExitCarrierMessage;
class cControlTransferMessage;
class cOutOfBoundsMessage;
class cFallingMessage;

extern cMsgClassId gOccupySeatOrderMsgClassId;                // handler list of this class

class cOccupySeatOrder : public cOrder {
public:
    cOccupySeatOrder(cOrderUnit* owner, cOrderUnit* target);
    virtual bool update(f32);
    virtual ~cOccupySeatOrder() {}
    virtual void* getClassId();
    virtual int getMarkerState() const;
    virtual int getOrderType() const;

    MSG_HANDLER(cOccupySeatOrder, cExitCarrierMessage, onMessage)
    MSG_HANDLER(cOccupySeatOrder, cControlTransferMessage, onMessage)
    MSG_HANDLER(cOccupySeatOrder, cOutOfBoundsMessage, onMessage)
    MSG_HANDLER(cOccupySeatOrder, cFallingMessage, onMessage)

    void updateOffset();
    bool reserveSeat();
    void findAttachment();
    void releaseUnit();

  cOrderUnit* mpTarget;                         // the constructor's second argument
  u8 mReserved;                                // reserveSeat()'s result
  u8 pad_55[3];
  cModelNode* mpAttachment;                    // the owner's attachment node for the target
  u8 mPosted;                               // cOccupyCapturePointOrder sets it after posting its event and tests it in update
  u8 mStarting;                                // 1 from the constructor until update has run once
  u8 mHasAttachment;
  u8 mOffsetSet;
  sVector4 mOffset;                            // updateOffset(): the attachment's position in the owner's frame
};

#endif
