// The grow pool list of the effect manager's definitions; elements
// come from the resource heap. It is a template instance like the 15 in cPoolListRegistry; sort() is its key function.
#ifndef GAME_CEFFECTDEFLIST_H
#define GAME_CEFFECTDEFLIST_H

#include "game/cEffectDef.h"
#include "game/cGrowPoolList.h"

class cEffectDefList : public cGrowPoolList<cEffectDef> {
public:
    cEffectDefList();                               // inline in cEffectManager
    cEffectDefList(cMemTag* tag);                   // inline in cEffectManager: the manager's destructor rebuilds the list empty
    virtual void sort();

    // empties the rings and zeroes the counts (the constructor and the destructor run the same stores)
    void reset(cMemTag*);
};

#endif
