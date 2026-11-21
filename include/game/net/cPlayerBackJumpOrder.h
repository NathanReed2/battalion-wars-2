// A behaviour attached to an entity. It handles two messages:
// the node lists are built by its static initialiser.
#ifndef GAME_CPLAYERBACKJUMPORDER_H
#define GAME_CPLAYERBACKJUMPORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

struct sMsgA;
struct sMsgB;

extern cMsgClassId gPlayerBackJumpOrderMsgClassId;               // handler list of this class (parent: gOrderMsgClassId, the base class's list)

class cPlayerBackJumpOrder : public cOrder {
public:
    cPlayerBackJumpOrder(cOrderUnit* owner);
    virtual ~cPlayerBackJumpOrder();
    virtual bool update(f32);

    virtual int getOrderType() const {
        return 0x18;
    }

    virtual void* getClassId() {
        return &gPlayerBackJumpOrderMsgClassId;
    }

    MSG_HANDLER(cPlayerBackJumpOrder, sMsgA, onMsgA)
    MSG_HANDLER(cPlayerBackJumpOrder, sMsgB, onMsgB)
};

#endif
