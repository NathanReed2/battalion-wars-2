// cUnitGroupFilter::matches and cReflectedUnitGroup (the reflected unit group a level places).
#include "game/cReflectedUnitGroup.h"
#include "game/sUnitGroupData.h"
#include "game/cUnitGroupFilter.h"
#include "game/cUnitGroupItem.h"
#include "game/cUnitGroupManager.h"
#include "game/cUnit.h"
#include "game/cWorld.h"
#include "game/gNoObject.h"
#include "game/cGroundProbe.h"
#include "game/cPhysicsObject.h"
#include "game/cFixedPoolLists.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/script_calls.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cArmyAllegiance.h"

extern cUnitGroupPoolList gUnitGroupPoolList;

inline void* operator new(unsigned long size, cFixedPoolListBase& list) {
    return list.alloc(size);
}

bool cUnitGroupFilter::matches(cUnit* unit) {
    u32 health = unit->getHealthPercent();
    if ((f32)health >= mMinHealth && (f32)health <= mMaxHealth) {
        u32 armies = mArmies;
        u32 mine = armyGetMask(unit->mOwnerArmy);
        if (mine & armies) {
            u32 type = mType;
            if (type == unit->getUnitIcon() || type == 0) {
                return true;
            }
        }
    }
    if (mpOthers) {
        mpOthers->addUnit(unit);
    }
    return false;
}

REFLECT_REGISTER_PROPERTY(cReflectedUnitGroup)

REFLECT_SAVE(cReflectedUnitGroup)

REFLECT_CREATE(cReflectedUnitGroup)

REFLECT_ISKINDOF(cReflectedUnitGroup, cScriptable)

REFLECT_RESOLVE(cReflectedUnitGroup, cScriptable)

REFLECT_GET_CLASS(cReflectedUnitGroup)

REFLECT_PROPERTIES(cReflectedUnitGroup, cScriptable)

// ---- the owner object and the group heap ----

extern cUnitGroupManagerBase* gUnitGroupManagerInstance;                 // the object, while it exists

inline cUnitGroupManagerBase::cUnitGroupManagerBase() {
    gUnitGroupManagerInstance = this;
}

cUnitGroupManager::cUnitGroupManager() {
}

cUnitGroupManager::~cUnitGroupManager() {
}

extern "C" void unitGroupItemCreateHeap(void*) {
    cUnitGroupItem::createHeap();
}

// gives the nodes back, then frees the group heap
extern "C" void unitGroupItemDestroyHeap(void*) {
    while (gUnitGroupPoolList.mRing.mpBegin != gUnitGroupPoolList.mRing.mpEnd) {
        delete (cPoolItem*)gUnitGroupPoolList.mRing.mpBegin;
    }
    cUnitGroupItem::destroyHeap();
}

extern "C" sUnitGroup unitGroupCreate(const void*, int force) {
    if (force || (int)(gUnitGroupPoolList.mTotal - gUnitGroupPoolList.mCount) > 3) {
        return sUnitGroup(new (gUnitGroupPoolList) sUnitGroupData);
    }
    return sUnitGroup((sUnitGroupData*)0);
}

cReflectedUnitGroup::cReflectedUnitGroup() : mRadius(0.0f), mCollideType(0), mGroup((sUnitGroupData*)0) {
    for (int i = 0; i < 5; i++) {
        mUnits[i] = 0;
    }
}

int cReflectedUnitGroup::getPool() {
    return 0;
}

void cReflectedUnitGroup::endCreate() {
}

void cReflectedUnitGroup::onLevelLoaded() {
    u32 mask = mCollideType;
    mGroup = unitGroupCreate(&gUnitGroupManager, 0);
    if (mGroup.mpGroup) {
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, &mPosition);
        sVector4 sphere;
        psCopyVec4Pairs(sphere, &mPosition);
        sphere.y = probe.trace(0);
        sphere.w = mRadius;
        worldQuerySphere(gWorld, &sphere, mask, groupQueryAddOwnerUnitCallback, &mGroup, 3);
        mGroup.setScript((int)mpScript);
        for (u32 i = 0; i < 5; i++) {
            if (mUnits[i]) {
                mGroup.addUnit(mUnits[i]);
            }
        }
    }
}

// (the query passes &shape->mSphere, as countInArea in scriptBindings does)
extern "C" bool groupQueryAddOwnerUnitCallback(sVector4* sphere, void* user) {
    sCollisionShape* shape = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50);
    cUnit* unit = reinterpret_cast<cUnit*>(shape->mpOwner);
    if (unit) {
        static_cast<sUnitGroup*>(user)->addUnit(unit);
    }
    return true;
}

cUnitGroupManagerBase::~cUnitGroupManagerBase() {
    gUnitGroupManagerInstance = 0;
}

cReflectedUnitGroup::~cReflectedUnitGroup() {
}

// ---- reflection statics and property tables ----

REFLECT_STATICS(cReflectedUnitGroup, cScriptable, cReflectedUnitGroup::create, cTypeLink("cUnit"))

REFLECT_REGISTRAR(cReflectedUnitGroupRegistrar, sReflectedUnitGroupRegistrar)

inline cReflectedUnitGroupRegistrar::cReflectedUnitGroupRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedUnitGroup, "sFloat", mRadius, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cReflectedUnitGroup, "sUInt32", mCollideType, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cReflectedUnitGroup, "cUnit", mUnits, 5, 4);
}

cUnitGroupManager gUnitGroupManager;                          // (declared in cUnitGroupManager.h)
cUnitGroupManagerBase* gUnitGroupManagerInstance;
