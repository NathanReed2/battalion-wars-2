// Objective markers: the shared settings (cObjectiveMarkerBase) and the world object that shows an objective on the
// map and in the world (cObjectiveMarker: effects, radar entry, co-op markers).
#include "game/cObject.h"
#include "game/cObjectiveMarkerBase.h"
#include "game/msgQueue.h"
#include "game/cObjectiveMarker.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/pathTileGrid.h"
#include "game/script_calls.h"
#include "game/cObjective.h"
#include "game/cUnit.h"
#include "game/cUnitCarrier.h"
#include "game/cWorldObject.h"
#include "game/cHandleOwner.h"
#include "game/cWorld.h"
#include "game/cNodeHierarchy.h"
#include "game/cEffectDef.h"
#include "game/cAttachPoint.h"
#include "game/cCapturePoint.h"
#include "game/kuju_ps.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/placement_new.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cAnimatedModel.h"
#include "game/cCompoundFileLoader.h"

extern "C" {

float objectQueryGroundHeight(cWorldObject* object);

bool armiesAreAllied(int army, int other);
}

extern f32 gGameTime;                                           // game time (seconds)

// mAttachedTo is a world object; NET's cNetObject is the same object
static inline cUnit* unitOf(cObjectiveMarker* marker) {
    return reinterpret_cast<cUnit*>(marker->mAttachedTo);
}

static inline cWorldObject* worldObjectOf(cObjectiveMarker* marker) {
    return reinterpret_cast<cWorldObject*>(marker->mAttachedTo);
}

#include "game/cWorldQuadtree.h"
#include "game/cHUD.h"

// cObjectiveMarkerBase: registerProperty, save, create, isKindOf, getClass, getClassName and resolve
REFLECT_REGISTER_PROPERTY(cObjectiveMarkerBase)
REFLECT_SAVE(cObjectiveMarkerBase)
REFLECT_CREATE(cObjectiveMarkerBase)
REFLECT_ISKINDOF(cObjectiveMarkerBase, cBase)
REFLECT_RESOLVE(cObjectiveMarkerBase, cBase)
REFLECT_GET_CLASS(cObjectiveMarkerBase)
REFLECT_PROPERTIES(cObjectiveMarkerBase, cBase)

// cObjectiveMarker: registerProperty, save, create, isKindOf, getClass, getClassName and resolve
REFLECT_REGISTER_PROPERTY(cObjectiveMarker)
REFLECT_SAVE(cObjectiveMarker)
REFLECT_CREATE(cObjectiveMarker)
REFLECT_ISKINDOF(cObjectiveMarker, cWorldObject)
REFLECT_RESOLVE(cObjectiveMarker, cWorldObject)
REFLECT_GET_CLASS(cObjectiveMarker)
REFLECT_PROPERTIES(cObjectiveMarker, cWorldObject)

void cObjectiveMarkerBase::onLevelLoaded() {
}

int cObjectiveMarkerBase::getPool() {
    return 0;
}

void cObjectiveMarkerBase::endCreate() {
}

int cObjectiveMarker::getPool() {
    return 0;
}

void cObjectiveMarker::endCreate() {
}

cObjectiveMarker::cObjectiveMarker()
    : mBase(0), mAttachedTo(0), mFlags(0), mHeightAboveTarget(0.0f), mParent(0), mbTriggered(0), mpEffect(0),
      mpEffectOverride(0), mbCoopMarker(0) {
    worldObjectSetPoolItem(this, 1);
    setHandle(1);
}

void cObjectiveMarker::onLevelLoaded() {
    if (mBase->mModel) {
        mpModel = static_cast<cAnimatedModel*>(new cModelInstance(mBase->mModel, this, 0));
    }
    modelSetShapeFlags(mpModel, 0x8000);
    if (mFlags & OBJECTIVE_MARKER_VISIBLE) {
        mFlags &= ~OBJECTIVE_MARKER_VISIBLE;
        objectiveMarkerSetVisible(this, 1, 0, 1);
    }
}

int cObjectiveMarker::onUpdate() {
    if ((mFlags & OBJECTIVE_MARKER_VISIBLE) && gGame.mIsNetworkGame && mParent) {
        if (!objectiveHasPlayer(mParent, gGame.mpSession->getLocalPlayer())) {
            objectiveMarkerSetVisible(this, 0, 0, 1);
        }
    }
    if (mFlags & (OBJECTIVE_MARKER_VISIBLE | 0x20)) {
        if (mFlags & OBJECTIVE_MARKER_VISIBLE) {
            if (gGameTime > mRunningEffectTime) {
                if (mpEffectOverride == 0) {
                    objectiveMarkerPlayEffect(this, mBase->mRunningEffect, 0);
                } else {
                    objectiveMarkerPlayEffect(this, mpEffectOverride, 0);
                }
            }
        }
        if (mAttachedTo) {
            if (mbCoopMarker && mAttachedTo->isKindOf(&cUnit::sClass)) {
                unitComputeMarkerPosition(unitOf(this), &mPosition);
            } else {
                psCopyVec4(&mPosition, &worldObjectOf(this)->mPosition);
                mPosition.y += mHeightAboveTarget;
            }
            cObject::mFlags |= 0x60000;
        } else if (!(mFlags & 0x10)) {
            mPosition.y = objectProbeGroundHeight(this);
            if (mbCoopMarker) {
                f32 floor = objectQueryGroundHeight(this);
                if (mPosition.y < floor) {
                    mPosition.y = floor;
                }
            }
            if (mPosition.y >= 0.0f) {
                mPosition.y += mHeightAboveTarget;
                mFlags |= 0x10;
                cObject::mFlags |= 0x60000;
            }
        }
        if (mbCoopMarker) {
            coOpMarkerUpdate(this);
        }
        if ((mFlags & OBJECTIVE_MARKER_AUTOINVISIBLE) && mAttachedTo) {
            if (!objectIsLive(unitOf(this))) {
                objectiveMarkerSetVisible(this, 0, 0, 1);
            } else if (mbCoopMarker && mAttachedTo->isKindOf(&cUnit::sClass) && !unitOf(this)->State) {
                objectiveMarkerSetVisible(this, 0, 0, 1);
            }
        } else if (mParent && (mParent->mFlags & 2)) {
            objectiveMarkerSetVisible(this, 0, 0, 1);
        }
    }
    if (mEmitter.mpEffect) {
        mEmitter.setActiveInRange(this, &mPosition, 2.0f);
        objectiveMarkerReattachEffect(this, mBase->mRunningEffect, 1);
        objectiveMarkerReattachEffect(this, mBase->mStartEffect, 1);
        objectiveMarkerReattachEffect(this, mBase->mEndEffect, 1);
        objectiveMarkerReattachEffect(this, mpEffectOverride, 1);
    }
    if (cObject::mFlags & 0x40000) {
        if (mpModel) {
            worldPlaceModel(gWorld, mpModel, &mRight, 1);
        }
        cObject::mFlags &= ~0x40000;
    }
    return 1;
}

void cObjectiveMarker::draw() {
    if (mFlags & OBJECTIVE_MARKER_VISIBLE) {
        cWorldObject::draw();
    }
}

// instant: no start effect; notify: tell the radars
void objectiveMarkerSetVisible(cObjectiveMarker* self, int show, int instant, int notify) {
    if (show) {
        if (!(self->mFlags & OBJECTIVE_MARKER_VISIBLE)) {
            if (!instant) {
                if (self->mpEffectOverride == 0) {
                    objectiveMarkerPlayEffect(self, self->mBase->mStartEffect, 1);
                } else {
                    objectiveMarkerPlayEffect(self, self->mpEffectOverride, 0);
                }
            }
            f32 delay = self->mBase->mRunningEffectStartTime;
            f32 now = gGameTime;
            self->mRunningEffectTime = now + delay;
            self->mFlags |= OBJECTIVE_MARKER_VISIBLE;
        }
        objectiveMarkerAddToRadars(self);
    } else {
        if (self->mFlags & OBJECTIVE_MARKER_VISIBLE) {
            if (self->mpEffectOverride == 0) {
                objectiveMarkerStopEffect(self, self->mBase->mRunningEffect);
                objectiveMarkerPlayEffect(self, self->mBase->mEndEffect, 1);
            } else {
                objectiveMarkerStopEffect(self, self->mpEffectOverride);
            }
            self->mFlags &= ~OBJECTIVE_MARKER_VISIBLE;
        }
        if (notify) {
            objectiveMarkerRemoveFromRadars(self);
        }
    }
}

void objectiveMarkerAddToRadars(cObjectiveMarker* self) {
    int kind;
    if (self->mbCoopMarker) {
        kind = 2;
    } else {
        int urgent = (self->mParent && (self->mParent->mFlags & 4)) ? 1 : 0;
        kind = urgent != 0;
    }
    if (gGame.mIsNetworkGame) {
        int me = gGame.mpSession->getLocalPlayer();
        if (self->mbCoopMarker || (self->mParent && objectiveHasPlayerBit(self->mParent, me))) {
            cHUD* hud = hudGetByPlayerIndex(0);
            const sU8Color& colour = self->mBase->mRadarColour;
            cObjectId id = {self->mId};
            hudAddRadarEdgeObject(hud, id, colour, kind);
            self->mFlags |= 0x20;
        }
    } else {
        for (int player = 0; player < 4; player++) {
            if (self->mbCoopMarker || (self->mParent && objectiveHasPlayer(self->mParent, player))) {
                if (hudGetByPlayerIndex(player)) {
                    cHUD* hud = hudGetByPlayerIndex(player);
                    const sU8Color& colour = self->mBase->mRadarColour;
                    cObjectId id = {self->mId};
                    hudAddRadarEdgeObject(hud, id, colour, kind);
                    self->mFlags |= 0x20;
                }
            }
        }
    }
}

void objectiveMarkerRemoveFromRadars(cObjectiveMarker* self) {
    if (gGame.mIsNetworkGame) {
        int me = gGame.mpSession->getLocalPlayer();
        if (self->mbCoopMarker || (self->mParent && objectiveHasPlayerBit(self->mParent, me))) {
            cObjectId id = {self->mId};
            hudRemoveRadarEdgeObject(hudGetByPlayerIndex(0), id);
            self->mFlags &= ~0x20;
        }
    } else {
        for (int player = 0; player < 4; player++) {
            if (self->mbCoopMarker || (self->mParent && objectiveHasPlayer(self->mParent, player))) {
                if (hudGetByPlayerIndex(player)) {
                    cObjectId id = {self->mId};
                    hudRemoveRadarEdgeObject(hudGetByPlayerIndex(player), id);
                    self->mFlags &= ~0x20;
                }
            }
        }
    }
}

void objectiveMarkerSetPosition(cObjectiveMarker* self, const sVector4* position) {
    self->mAttachedTo = 0;
    psCopyVec4(&self->mPosition, position);
    self->mFlags &= ~0x10;
}

void coOpMarkerUpdate(cObjectiveMarker* self) {
    int player = self == gCoopMarkers.mMarker[1];
    switch (gCoopMarkers.mState[player]) {
    case COOP_CAPTURE_POINT:
        coOpCapturePointMarkerUpdate(self);
        break;
    case COOP_FRIEND:
        if (!objectIsLive(unitOf(self))) {
            gCoopMarkers.clear(player);
        }
        break;
    case COOP_ENEMY:
        coOpEnemyMarkerUpdate(self);
        break;
    case COOP_MGN:
        coOpMgnMarkerUpdate(self);
        break;
    case COOP_PLACE:
    case COOP_KIND_5:
        break;
    }
}

void coOpEnemyMarkerUpdate(cObjectiveMarker* self) {
    int player = self == gCoopMarkers.mMarker[1];
    cUnit* target = reinterpret_cast<cUnit*>(self->mAttachedTo);
    if (!objectIsLive(target)) {
        gCoopMarkers.clear(player);
    }
    if (target->mbInvisible) {
        if (!unitIsInvisDetectedByArmy(target, gCoopMarkers.mArmy[0]) && !unitIsInvisDetectedByArmy(target, gCoopMarkers.mArmy[1])) {
            gCoopMarkers.clear(player);
        }
    }
}

void coOpCapturePointMarkerUpdate(cObjectiveMarker* self) {
    int me = cCoopMarkers::getLocalPlayer();
    cCapturePoint* point = reinterpret_cast<cCapturePoint*>(self->mAttachedTo);
    if (point->mActive) {
        if (armiesAreAllied(gCoopMarkers.mArmy[me], self->mAttachedTo->mOwner)) {
            gCoopMarkers.clear(self == gCoopMarkers.mMarker[1]);
        }
    }
}

void coOpMgnMarkerUpdate(cObjectiveMarker* self) {
    int me = cCoopMarkers::getLocalPlayer();
    cNetObject* target = self->mAttachedTo;
    if (!objectIsLive(unitOf(self))) {
        gCoopMarkers.clear(self == gCoopMarkers.mMarker[1]);
    } else if (target->seatListIsManned()) {
        if (armiesAreAllied(gCoopMarkers.mArmy[me], target->mOwner)) {
            gCoopMarkers.clear(self == gCoopMarkers.mMarker[1]);
        }
    }
}

void objectiveMarkerPlayEffect(cObjectiveMarker* self, cTequilaEffect* effect, int flag) {
    if (effect != self->mpEffect) {
        objectiveMarkerStopEffect(self, self->mpEffect);
        self->mpEffect = 0;
        if (effect) {
            self->mEmitter.init(reinterpret_cast<const cEffectDef*>(effect), 0, 1, flag);
            self->mEmitter.setAttach(reinterpret_cast<const cAttachPoint*>(&self->mRight));
            self->mpEffect = effect;
        }
    }
}

void objectiveMarkerStopEffect(cObjectiveMarker* self, cTequilaEffect* effect) {
    if (effect && self->mpEffect == effect) {
        self->mEmitter.clear();
        self->mpEffect = 0;
        self->mFlags &= ~0x10;
    }
}

void objectiveMarkerReattachEffect(cObjectiveMarker* self, cTequilaEffect* effect, int attach) {
    if (attach && effect && self->mpEffect == effect) {
        self->mEmitter.setAttach(reinterpret_cast<const cAttachPoint*>(&self->mRight));
    }
}

int cObjectiveMarker::isRadarFlashing() {
    int result = 1;
    if (!(cObject::mFlags & 0x40)) {
        bool visible = false;
        if (mAttachedTo) {
            if (mAttachedTo->isRadarFlashing()) {
                visible = true;
            }
        }
        if (!visible) {
            result = 0;
        }
    }
    return result;
}

cObjectiveMarkerBase::~cObjectiveMarkerBase() {
}

cObjectiveMarker::~cObjectiveMarker() {
}

#include "game/cObjectiveMarkerImpl.h"

// ---- reflection statics and property tables ----

// The resource members' definitions
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define MARKER_FLAG(flag) cFlagValue(#flag, flag)

// The flags of cObjectiveMarker::mFlags
static cFlagsDescriptor sObjectiveMarkerFlags("eObjectiveMarkerFlags",
    MARKER_FLAG(OBJECTIVE_MARKER_VISIBLE) | MARKER_FLAG(OBJECTIVE_MARKER_AUTOINVISIBLE)
    | MARKER_FLAG(OBJECTIVE_MARKER_START_EFFECT_MOVES) | MARKER_FLAG(OBJECTIVE_MARKER_END_EFFECT_MOVES));

REFLECT_STATICS(cObjectiveMarkerBase, cBase, cObjectiveMarkerBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cObjectiveMarkerBaseRegistrar, sObjectiveMarkerBaseProperties)

inline cObjectiveMarkerBaseRegistrar::cObjectiveMarkerBaseRegistrar() {
    REFLECT_PROPERTY(cNodeHierarchyResource, cObjectiveMarkerBase, "cNodeHierarchy", mModel, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cObjectiveMarkerBase, "cTequilaEffect", mStartEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cObjectiveMarkerBase, "cTequilaEffect", mRunningEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cObjectiveMarkerBase, "cTequilaEffect", mEndEffect, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cObjectiveMarkerBase, "sU8Color", mRadarColour, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cObjectiveMarkerBase, "sFloat", mRunningEffectStartTime, 1, 4);
}

REFLECT_STATICS(cObjectiveMarker, cWorldObject, cObjectiveMarker::create,
                cTypeLink("cObjectiveMarkerBase") | cTypeLink("cObjective"))

REFLECT_REGISTRAR(cObjectiveMarkerRegistrar, sObjectiveMarkerProperties)

inline cObjectiveMarkerRegistrar::cObjectiveMarkerRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cObjectiveMarker, "cObjectiveMarkerBase", mBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cObjectiveMarker, "cWorldObject", mAttachedTo, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cObjectiveMarker, "cObjective", mParent, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cObjectiveMarker, "sUInt32", mFlags, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cObjectiveMarker, "sFloat", mHeightAboveTarget, 1, 4);
}
