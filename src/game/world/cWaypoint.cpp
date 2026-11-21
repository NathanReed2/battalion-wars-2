// cWaypoint with its reflection data and the inline functions of its vtables.
#include "game/cWaypointPoolEntry.h"
#include "game/cObject.h"
#include "game/cWaypoint.h"
#include "game/cAnimatedModel.h"
#include "game/cGroundProbe.h"
#include "game/cGrowPoolLists.h"
#include "game/cObjectCreateArgs.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPoolElement.h"
#include "game/cReflectionManager.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/kuju_ps.h"
#include "game/net/placement_new.h"
#include "game/tequilaCalls.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"

extern s32 gNoObject[2];

void* waypointMsgQueueClassId(cMsgQueue* queue) {
    queue->getOwner();
    return queue->getClassId();
}

void cWaypoint::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cWaypoint::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cWaypoint::create(const cObjectCreateArgs* args) {
    cWaypoint* object = new (gReflectedTag, getPool()) cWaypoint;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cWaypoint::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cWorldObject::isKindOf(descriptor);
}

REFLECT_RESOLVE(cWaypoint, cWorldObject)

const cClassDescriptor* cWaypoint::getClass() const {
    return &sClass;
}

const cFxString* cWaypoint::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cWaypoint, cWorldObject)

extern cWaypointPoolList gWaypointPoolList;               // the waypoint list (cPoolListRegistry)
extern u16 gWaypointLoadCount;                        // counts the calls of cWaypoint::onLevelLoaded (defined below)

void cWaypoint::onLevelLoaded() {
    gWaypointLoadCount++;
    cWaypointPoolList* list = &gWaypointPoolList;
    new (list->alloc(8)) cWaypointPoolEntry(this);
    if (mPosition.y == 0.0f) {
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, &mPosition);
        mPosition.y = (f64)probe.trace(0);
        mPosition.y += 5.0f;
    }
}

cWaypoint::cWaypoint() {
    mNextWP = 0;
    mOptionalNextWP1 = 0;
    mOptionalNextWP2 = 0;
    mOwnerId = gNoObject[0];
    mFlags = 0;
    mPauseTime = 0.0f;
    mSpeed = 10.0f;
}

int cWaypoint::getPool() {
    return 0;
}

void cWaypoint::endCreate() {
}

cWaypoint::~cWaypoint() {
}

int cWaypoint::onUpdate() {
    return 1;
}

// empty; sceneCullFirst calls it before cullListsCullFirst
extern "C" void waypointDrawDebug() {
}

extern "C" f32 waypointGetPositionY(cWaypoint* waypoint) {
    return waypoint->mPosition.y;
}

// mNextWP when there are no optional ones
extern "C" cWaypoint* waypointChooseNext(cWaypoint* waypoint, cWaypoint* previous) {
    if (waypoint->mOptionalNextWP1 || waypoint->mOptionalNextWP2) {
        cWaypoint* candidates[3];
        int count = 0;
        if (waypoint->mNextWP && waypoint->mNextWP != previous) {
            candidates[count++] = waypoint->mNextWP;
        }
        if (waypoint->mOptionalNextWP1 && waypoint->mOptionalNextWP1 != previous) {
            candidates[count++] = waypoint->mOptionalNextWP1;
        }
        if (waypoint->mOptionalNextWP2 && waypoint->mOptionalNextWP2 != previous) {
            candidates[count++] = waypoint->mOptionalNextWP2;
        }
        return candidates[(u32)rand() % (u32)count];
    }
    return waypoint->mNextWP;
}

// the static initialiser, the reflection data of cWaypoint
// the flags of mFlags
#define WAYPOINT_FLAG(flag) cFlagValue(#flag, cWaypoint::flag)

static cFlagsDescriptor sWaypointFlags("eWaypointFlags",
    WAYPOINT_FLAG(WP_TOP_SPEED) | WAYPOINT_FLAG(WP_FACE_DIRECTION_ON_PAUSE) | WAYPOINT_FLAG(WP_FACE_DIRECTION_ON_STOP) |
    WAYPOINT_FLAG(WP_PAUSE_AT_WAYPOINT) | WAYPOINT_FLAG(WP_ROAD_WAYPOINT) | WAYPOINT_FLAG(WP_CAMERA_WAYPOINT) |
    WAYPOINT_FLAG(WP_ROAD_INFANTRY_ONLY) | WAYPOINT_FLAG(WP_ROAD_INFO_DELETE_ADJACENT));

REFLECT_STATICS(cWaypoint, cWorldObject, cWaypoint::create, cTypeLink(0))

REFLECT_REGISTRAR(cWaypointRegistrar, sWaypointRegistrar)

inline cWaypointRegistrar::cWaypointRegistrar() {
    static cObjectPropertyDef sNextWP("cWaypoint", "NextWP", cWaypoint::registerProperty, offsetof(cWaypoint, mNextWP), 1, 4);
    static cSUInt32PropertyDef sFlags("sUInt32", "Flags", cWaypoint::registerProperty, offsetof(cWaypoint, mFlags), 1, 4);
    static cSFloatPropertyDef sPauseTime("sFloat", "mPauseTime", cWaypoint::registerProperty, offsetof(cWaypoint, mPauseTime), 1, 4);
    static cSFloatPropertyDef sSpeed("sFloat", "mSpeed", cWaypoint::registerProperty, offsetof(cWaypoint, mSpeed), 1, 4);
    static cObjectPropertyDef sOptionalNextWP1("cWaypoint", "mOptionalNextWP1", cWaypoint::registerProperty, offsetof(cWaypoint, mOptionalNextWP1), 1, 4);
    static cObjectPropertyDef sOptionalNextWP2("cWaypoint", "mOptionalNextWP2", cWaypoint::registerProperty, offsetof(cWaypoint, mOptionalNextWP2), 1, 4);
}

u16 gWaypointLoadCount;
u8 gWaypointDrawFlag;                                // set by (cWaypoint)

