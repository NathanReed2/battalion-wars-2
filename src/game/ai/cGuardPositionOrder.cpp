// Three small functions of the standing behaviours cGuardOrder and cGuardPositionOrder: the destructor of the latter, the empty slot 0xAC of
// the former, and the static initialiser of a handler list nothing else refers to.
#include "game/net/cGuardPositionOrder.h"

inline cGuardOrder::~cGuardOrder() {}

cGuardPositionOrder::~cGuardPositionOrder() {}

void cGuardOrder::preUpdate(f32) {}

cMsgClassId gGuardPositionOrderMsgClassId(&gGuardOrderMsgClassId);
