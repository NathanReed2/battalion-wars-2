// cStopAndGuardOrder: the order that walks a unit to a position and (for a character) plays its animation 0x1C while it waits there.
#ifndef GAME_CSTOPANDGUARDORDER_H
#define GAME_CSTOPANDGUARDORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cRunOverWarningMessage;
class cWorldObject;

extern cMsgClassId gStopAndGuardOrderMsgClassId;                        // handler list of this class (parent: the base's list)

class cStopAndGuardOrder : public cOrder {
public:
    cStopAndGuardOrder(cOrderUnit* owner, int kind, const sVector4* position, f32 radius);   // the position is the target with the radius (at least 5.0) around it
    cStopAndGuardOrder(cOrderUnit* owner, int kind, cOrderUnit* target);   // the order to go to the object (to a capture point's position)
    virtual ~cStopAndGuardOrder();
    virtual int getLinkGroup() { return 3; }
    virtual int getOrderType() const { return 2; }
    virtual bool isLinkable() { return *(bool*)&mbLinkable; }
    virtual void* getClassId() { return &gStopAndGuardOrderMsgClassId; }
    virtual bool update(f32);
    virtual int getMarkerState() const;
    virtual int sendOrderTo(cWorldObject*) const;
    virtual sActionData* getActionData() const;                  // the action data 2, its second argument 1 when the target is farther than the model's reach

    bool onRunOverWarningMessage(cRunOverWarningMessage*);                  // the only message the class handles
    void resetAnimation();                              // a character's animation state 0x1C / 0x1D goes back to 0x1B
    void startAnimation();                              // a character's animation state becomes 0x1C unless it is 0x1C or 0x1D

  u8 mbStayNearPoint;                               // 1 in the constructor
  u8 mbLinkable;                               // 1 in the constructor; isLinkable returns it
  u8 pad_52[2];
  s32 mEntryIndex;                              // -1 in the constructor
};

extern "C" {
bool moveOrderStartTakeCover(cStopAndGuardOrder* self);
bool moveOrderTakeCapturePoint(cStopAndGuardOrder* self);
void moveOrderDisbandLinkNearTarget(cStopAndGuardOrder* self, f32 distanceSq);
}

#endif
