// An entity behaviour with three message handlers: it works
// through the unit's animation block in states 0 to 3 and starts actions on messages.
#ifndef GAME_CCOMBATDIVEORDER_H
#define GAME_CCOMBATDIVEORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

struct sMsg3D8;
struct sMsg660;
struct sMsgB;

extern cMsgClassId gCombatDiveOrderMsgClassId;                // handler list of this class (parent: gOrderMsgClassId, the base class's list)

class cCombatDiveOrder : public cOrder {
public:
    cCombatDiveOrder(cOrderUnit* owner, bool value);
    virtual ~cCombatDiveOrder() {}
    virtual void* getClassId();
    virtual bool update(f32);
    virtual bool mayRecordPosition();
    virtual int getOrderType() const;

    MSG_HANDLER(cCombatDiveOrder, sMsg3D8, onMsg3D8)
    MSG_HANDLER(cCombatDiveOrder, sMsg660, onMsg660)
    MSG_HANDLER(cCombatDiveOrder, sMsgB, onMsgB)

  u8 mbDiveRight;
  u8 pad_51[7];
};

#endif
