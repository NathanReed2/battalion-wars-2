// Element classes of the pool lists.
#ifndef GAME_CPOOLELEMENT_H
#define GAME_CPOOLELEMENT_H

#include "game/cGrowPoolList.h"

// A pooled element's operator delete gives the element back to the list that owns its node.
#define POOL_ELEMENT_DELETE static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

// The element type of a grow pool list: a polymorphic pool item of SIZE bytes.
#define POOL_ITEM(ITEM, SIZE)                                                                                  \
    class ITEM : public cPoolItem {                                                                            \
    public:                                                                                                    \
        virtual ~ITEM();                                                                                       \
        u8 mData[SIZE - 4];                                                                                    \
    };

// push and remove of a grow pool list that one unit defines and the other only refers to:
// the unit that refers to them declares the explicit specialisations, the defining unit instantiates the template.
#define POOL_LIST_REFER_PUSH_REMOVE(ITEM)                                                                      \
    template <> void cGrowPoolList<ITEM>::push(void* element);                                                 \
    template <> void cGrowPoolList<ITEM>::remove(void* element);

#define POOL_LIST_DEFINE_PUSH_REMOVE(ITEM)                                                                     \
    template void cGrowPoolList<ITEM>::remove(void* element);                                                 \
    template void cGrowPoolList<ITEM>::push(void* element);

#endif
