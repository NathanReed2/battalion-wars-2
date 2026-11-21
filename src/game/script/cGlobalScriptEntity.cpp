// Reflection functions of cInitialisationScriptEntity and cGlobalScriptEntity.
#include "game/cInitialisationScriptEntity.h"
#include "game/cGlobalScriptEntity.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cGameScriptResource.h"
#include "game/cEnumPropertyDef.h"
#include "game/cUpdateHandle.h"
#include "game/net/cObjectPoolList.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/cHUD.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"

extern cObjectPoolList gPausedUpdateHandlePoolList;

inline void* operator new(unsigned long size, cObjectPoolList& list) {
    return list.alloc(size);
}

inline cUpdateHandle::cUpdateHandle(cUpdatable* part) {
    mpOwner = part;
}

REFLECT_REGISTER_PROPERTY(cInitialisationScriptEntity)

REFLECT_SAVE(cInitialisationScriptEntity)

inline cInitialisationScriptEntity::cInitialisationScriptEntity() {
}

REFLECT_CREATE(cInitialisationScriptEntity)

REFLECT_ISKINDOF(cInitialisationScriptEntity, cEntity)

REFLECT_RESOLVE(cInitialisationScriptEntity, cEntity)

REFLECT_GET_CLASS(cInitialisationScriptEntity)

REFLECT_PROPERTIES(cInitialisationScriptEntity, cEntity)

// cGlobalScriptEntity
REFLECT_SUPER_RESOLVE(cGlobalScriptEntity)

REFLECT_REGISTER_PROPERTY(cGlobalScriptEntity)

REFLECT_SUPER_PROPERTIES(cGlobalScriptEntity)

REFLECT_SAVE(cGlobalScriptEntity)

REFLECT_CREATE(cGlobalScriptEntity)

REFLECT_ISKINDOF(cGlobalScriptEntity, cEntity)

REFLECT_RESOLVE(cGlobalScriptEntity, cEntity)

REFLECT_GET_CLASS(cGlobalScriptEntity)

REFLECT_PROPERTIES(cGlobalScriptEntity, cEntity)

void cInitialisationScriptEntity::onLevelLoaded() {
    if (mpScript) {
        mpScript->runForEntity(this);
        mpScript->finishRun();
    }
}

int cInitialisationScriptEntity::getPool() {
    return 0;
}

void cInitialisationScriptEntity::endCreate() {
}

cGlobalScriptEntity::cGlobalScriptEntity() {
    mbAlive = 1;
    m_UpdateWhenPaused = 0;
    mpHandle = 0;
    setHandle(1);
}

cGlobalScriptEntity::~cGlobalScriptEntity() {
    if (mpHandle) {
        delete mpHandle;
        mpHandle = 0;
    }
}

int cGlobalScriptEntity::onUpdate() {
    if (gGame.mIsNetworkGame || gGame.mpGameLoop->mMode != 3 || (hudGetByPlayerIndex(0) && hudGetByPlayerIndex(0)->mpMenu && hudGetByPlayerIndex(0)->mpMenu->mbTutorialPause)) {
        if (mpScript && mbAlive) {
            mpScript->runForEntity(this);
        }
    }
    return 1;
}

int cGlobalScriptEntity::getPool() {
    return 0;
}

void cGlobalScriptEntity::endCreate() {
}

void cGlobalScriptEntity::onLevelLoaded() {
    if (m_UpdateWhenPaused) {
        mpHandle = new (gPausedUpdateHandlePoolList) cUpdateHandle(this);
    }
}

// ---- reflection statics and property tables ----

// The script member's definition
inline cGameScriptResource::cGameScriptResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                                int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_STATICS(cInitialisationScriptEntity, cEntity, cInitialisationScriptEntity::create, cTypeLink(0))

REFLECT_REGISTRAR(cInitialisationScriptEntityRegistrar, sInitialisationScriptEntityRegistrar)

inline cInitialisationScriptEntityRegistrar::cInitialisationScriptEntityRegistrar() {
    REFLECT_PROPERTY(cGameScriptResource, cInitialisationScriptEntity, "cGameScript", mpScript, 1, 4);
}

REFLECT_STATICS(cGlobalScriptEntity, cEntity, cGlobalScriptEntity::create, cTypeLink(0))

REFLECT_REGISTRAR(cGlobalScriptEntityRegistrar, sGlobalScriptEntityRegistrar)

inline cGlobalScriptEntityRegistrar::cGlobalScriptEntityRegistrar() {
    REFLECT_PROPERTY(cGameScriptResource, cGlobalScriptEntity, "cGameScript", mpScript, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGlobalScriptEntity, "eBoolean", m_UpdateWhenPaused, 1, 4);
}
