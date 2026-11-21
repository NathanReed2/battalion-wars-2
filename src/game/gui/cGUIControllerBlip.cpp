// cGUIControllerBlip: a short rumble of the first player view that a front-end page asks for.
#include "game/cGUIControllerBlip.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cFrontendPageStack.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/frontend_pages_calls.h"
#include "game/net/cPlayerInput.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/gameLoop_calls.h"
#include "game/cViewControls.h"

REFLECT_REGISTER_PROPERTY(cGUIControllerBlip)

REFLECT_SAVE(cGUIControllerBlip)

REFLECT_CREATE(cGUIControllerBlip)

REFLECT_ISKINDOF(cGUIControllerBlip, cEntity)

REFLECT_RESOLVE(cGUIControllerBlip, cEntity)

REFLECT_GET_CLASS(cGUIControllerBlip)

REFLECT_PROPERTIES(cGUIControllerBlip, cEntity)

int cGUIControllerBlip::getPool() {
    return 0;
}

void cGUIControllerBlip::endCreate() {}

void cGUIControllerBlip::onLevelLoaded() {
    gFrontendPageStack.mpBlip = this;
}

cGUIControllerBlip::cGUIControllerBlip() : mDuration(0.15f), mStartStrength(100), mEndStrength(100), mTimeout(0.35f) {
    controllerBlipReset(this);
}

extern "C" void controllerBlipReset(cGUIControllerBlip* blip) {
    blip->mPending = 0;
    blip->mLastTime = 0.0f;
    controllerBlipStopRumble(blip);
}

extern "C" void controllerBlipUpdate(cGUIControllerBlip* blip, f32 time) {
    cPlayerInput* view = gPlayerViews[0];
    if (blip->mPending && view) {
        if (time > blip->mLastTime + blip->mTimeout) {
            blip->mLastTime = time;
            viewStartRumble(view, blip->mStartStrength, blip->mEndStrength, time, blip->mDuration, 1);
            blip->mPending = 0;
        }
    }
}

extern "C" void controllerBlipStopRumble(cGUIControllerBlip* blip) {
    cPlayerInput* view = gPlayerViews[0];
    if (view) {
        controlsStopRumble(view, 1);
    }
}

REFLECT_STATICS(cGUIControllerBlip, cEntity, cGUIControllerBlip::create, cTypeLink(0))

#define BLIP_PROPERTY(DefClass, TypeName, Member, ElemSize) \
    REFLECT_PROPERTY(DefClass, cGUIControllerBlip, TypeName, Member, 1, ElemSize)

REFLECT_REGISTRAR(cGUIControllerBlipRegistrar, sGUIControllerBlipRegistrar)

inline cGUIControllerBlipRegistrar::cGUIControllerBlipRegistrar() {
    BLIP_PROPERTY(cSUInt8PropertyDef, "sUInt8", mStartStrength, 1);
    BLIP_PROPERTY(cSUInt8PropertyDef, "sUInt8", mEndStrength, 1);
    BLIP_PROPERTY(cSFloatPropertyDef, "sFloat32", mDuration, 4);
    BLIP_PROPERTY(cSFloatPropertyDef, "sFloat", mTimeout, 4);
}
