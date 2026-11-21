// Pooled element with a second base: cPoolItem, then cRenderableInterface. Most
// virtuals forward to the object it stands for.
#ifndef GAME_CWORLDOBJECTPOOLENTRY_H
#define GAME_CWORLDOBJECTPOOLENTRY_H

#include "game/cGrowPoolListBase.h"
#include "game/cPoolItem.h"
#include "game/cRenderableInterface.h"

class cWorldObjectPoolEntry : public cPoolItem, public cRenderableInterface {
public:
    cWorldObjectPoolEntry(cRenderableInterface*);
    virtual ~cWorldObjectPoolEntry();
    virtual void acceptVisitor(cPoolVisitor* visitor);
    virtual void updateSortKey() {}
    virtual u32 getSortKey() {
        return mpTarget->getDrawKey();
    }
    // overrides of cRenderableInterface
    virtual void draw();
    virtual cAnimatedModel* getModel() { return mpTarget->getModel(); }
    virtual cAnimatedModel* getCollisionModel() { return mpTarget->getModel(); }
    virtual void setModel(cAnimatedModel* model) { mpTarget->setModel(model); }
    virtual int getDrawKey() { return 0x10000000; }

    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  cRenderableInterface* mpTarget;      // the world object it stands for (its second base)
};

#endif
