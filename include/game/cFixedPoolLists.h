// The seven fixed pool lists of cPoolListRegistry: element classes and list classes. The objects are
// cPoolListRegistry's .bss and its static initialiser makes them (the constructors are inline there); makes their nodes
// (cGame::init). cPoolListsImpl.h holds the destructors, deleteAll, getElementSize and the template code.
#ifndef GAME_CFIXEDPOOLLISTS_H
#define GAME_CFIXEDPOOLLISTS_H

#include "game/cFixedPoolList.h"
#include "game/cPickup.h"

// The element type of a fixed pool list (the real classes are defined by other units).
#define FIXED_POOL_ITEM(ITEM)                                                                                      class ITEM : public cPoolItem {                                                                    public:                                                                                                            virtual ~ITEM();                                                                               };

FIXED_POOL_ITEM(cScriptedEffectPoolItem)
FIXED_POOL_ITEM(cUnitGroupPoolItem)
// the elements of this list are pickups (cWorldObject with the pool item)
typedef cPickup cPickupPoolItem;
FIXED_POOL_ITEM(cExplosionPoolItem)
FIXED_POOL_ITEM(cFlameProjectilePoolItem)
FIXED_POOL_ITEM(cProjectilePoolItem)
FIXED_POOL_ITEM(cDebrisPoolItem)

// The list classes: one class template, each list's destructor, deleteAll() and getElementSize() a specialisation
// (cPoolListsImpl.h).
template <class T>
class cTypedFixedPoolList : public cFixedPoolList<T> {
public:
    inline cTypedFixedPoolList();               // cPoolListsImpl.h
    virtual ~cTypedFixedPoolList();
    virtual void deleteAll();
    virtual u32 getElementSize();
};

#define FIXED_POOL_LIST(LIST, ITEM)                                                                                   typedef cTypedFixedPoolList<ITEM> LIST;                                                                           template <> cTypedFixedPoolList<ITEM>::~cTypedFixedPoolList();                                                    template <> void cTypedFixedPoolList<ITEM>::deleteAll();                                                          template <> u32 cTypedFixedPoolList<ITEM>::getElementSize();

FIXED_POOL_LIST(cDebrisPoolList, cDebrisPoolItem)
FIXED_POOL_LIST(cProjectilePoolList, cProjectilePoolItem)
FIXED_POOL_LIST(cFlameProjectilePoolList, cFlameProjectilePoolItem)
FIXED_POOL_LIST(cExplosionPoolList, cExplosionPoolItem)
FIXED_POOL_LIST(cPickupPoolList, cPickupPoolItem)
FIXED_POOL_LIST(cUnitGroupPoolList, cUnitGroupPoolItem)
FIXED_POOL_LIST(cScriptedEffectPoolList, cScriptedEffectPoolItem)

#endif
