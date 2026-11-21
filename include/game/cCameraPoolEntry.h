// Pooled element with a second base: primary base cPoolItem, then cUpdatable. The
// same shape as cUpdateHandle.
#ifndef GAME_CCAMERAPOOLENTRY_H
#define GAME_CCAMERAPOOLENTRY_H

#include "game/cGrowPoolListBase.h"
#include "game/cPoolItem.h"
#include "game/cUpdatable.h"

class cCameraPoolEntry : public cPoolItem, public cUpdatable {
public:
    cCameraPoolEntry(void* owner) { mpOwner = owner; }
    virtual ~cCameraPoolEntry();                    // the key function
    virtual void acceptVisitor(cPoolVisitor* visitor);
    virtual int onUpdate();
    virtual int getUpdateKey() { return 9 << 28; }                        // the type code 9 in bits 28-31

    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }
};

#endif
