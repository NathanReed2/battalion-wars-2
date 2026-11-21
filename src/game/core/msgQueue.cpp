// Heap blocks with a header, the broadcast of an order to the message queues of the objects in a circle, and the
// message dispatcher that walks a queue's class chain for the handlers of a message type.
#include "game/gtypes.h"
#include "game/kuju_ps.h"
#include "game/sAllocHeader.h"
#include "game/sVector4.h"
#include "game/sAreaCylinder.h"
#include "game/cWorld.h"
#include "game/cReflect.h"
#include "game/cUnit.h"
#include "game/cWorldObject.h"
#include "game/cPhysicsObject.h"
#include "game/cMsgQueueVisitor.h"
#include "game/net/cMsgQueue.h"
#include "game/net/cMsgHandler.h"
#include "game/sHeapArena.h"
#include "game/msgQueue.h"

int gScopedAllocationNextKey = 0xF0F07;  // the next scoped allocation's arena key (cScopedAllocation.h)

extern "C" {
bool unitQueryBottomAction(cUnit* unit);                                      // under player command (cUnit)
}

extern "C" void* heapAllocWithHeader(u32 heap, u32 size, u32 pool) {
    sAllocHeader* header = (sAllocHeader*)heapAlloc(size + sizeof(sAllocHeader), heap, (2 << pool) | 8);
    header->init(size, heap);
    return header + 1;
}

extern "C" void heapMarkBlockReleased(void* object) {
    if (object) {
        ((sAllocHeader*)object)[-1].mReleased = 1;
    }
}

// What the circle query hands to the callback below
struct sBroadcast {
  cMsgQueueVisitor* mpVisitor;
  cReflect* mpTarget;          // the object the order is about: its own queue is skipped
  u8 mCheckCommand;
};

static bool broadcastToObject(sVector4* sphere, void* user);

extern "C" void msgQueueVisitObjectsInRadius(cMsgQueueVisitor* visitor, sVector4* centre, f32 radius, cReflect* target, u32 flags,
                            bool checkCommand) {
    sBroadcast broadcast;
    broadcast.mpVisitor = visitor;
    broadcast.mpTarget = target;
    broadcast.mCheckCommand = checkCommand;
    sAreaCylinder cylinder;
    psCopyVec4Pairs(cylinder.mCentre, centre);
    cylinder.mRadius = radius;
    cylinder.mRadiusSquared = radius * radius;
    cylinder.mBottom = 0.0f;
    cylinder.mHeight = 3.402823466e+38f;
    worldQueryCylinder(gWorld, &cylinder, flags, broadcastToObject, &broadcast, 3);
}

// the circle query's callback: every object but the target gets the visitor, unless the target is a unit
// under player command and the broadcast checks for that
static bool broadcastToObject(sVector4* sphere, void* user) {
    sBroadcast* broadcast = static_cast<sBroadcast*>(user);
    cReflect* owner = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50)->mpOwner;   // the query passes &shape->mSphere
    if (broadcast->mpTarget != owner) {
        if (broadcast->mCheckCommand == 1 && broadcast->mpTarget->isKindOf(&cUnit::sClass) &&
            unitQueryBottomAction(static_cast<cUnit*>(broadcast->mpTarget))) {
            return true;
        }
        cMsgQueue& queue = *static_cast<cWorldObject*>(owner);
        broadcast->mpVisitor->visit(&queue);
    }
    return true;
}

extern "C" void msgClassPushHandler(cMsgClassId* classId, cMsgHandler* handler) {
    handler->mpNext = classId->mpHandlers;
    classId->mpHandlers = handler;
}

// gives the message to the handlers of its type, those of the queue's class first, then those of the base
// classes (a handler that returns false stops the walk); then the same for the queue's owner
static inline cMsgQueue* asQueue(void* object) {
    return static_cast<cMsgQueue*>(object);
}

extern "C" void msgQueueDispatch(void* queue, void* msg, int typeId) {
    cMsgClassId* classId = static_cast<cMsgClassId*>(asQueue(queue)->getClassId());
    cMsgHandler* handler = 0;
    while (msgQueueFindNextHandler(queue, typeId, &classId, &handler)) {
        if (!handler->invoke(asQueue(queue), msg)) {
            break;
        }
    }
    void* owner = asQueue(queue)->getOwner();
    if (owner) {
        msgQueueDispatch(owner, msg, typeId);
    }
}

// the next handler of the type: on from the current one, then up through the parent classes
static inline void advance(cMsgClassId*& classId, cMsgHandler*& handler) {
    if (handler == 0) {
        handler = classId->mpHandlers;
    } else {
        handler = handler->mpNext;
    }
    while (handler == 0 && classId != 0) {
        classId = classId->mpParent;
        if (classId != 0) {
            handler = classId->mpHandlers;
        }
    }
}

extern "C" bool msgQueueFindNextHandler(void*, u32 typeId, cMsgClassId** pClass, cMsgHandler** pHandler) {
    do {
        advance(*pClass, *pHandler);
    } while (*pClass != 0 && typeId != (*pHandler)->mTypeId);
    return *pClass != 0;
}

int gNetTypeCounter;                          // ++ by the first dispatch of each message type
cMsgClassId gMsgQueueMsgClassId(0);                // the class descriptor of cMsgQueue
