// What msgQueueVisitObjectsInRadius hands to the message queues of the objects in a circle: its first virtual is called once per queue.
#ifndef GAME_CMSGQUEUEVISITOR_H
#define GAME_CMSGQUEUEVISITOR_H

#include "game/net/cMsgQueue.h"

class cMsgQueueVisitor {
public:
    virtual void visit(cMsgQueue*) = 0;
};

class cReflect;
struct sVector4;

// every object queue within radius of the centre but the target's gets the visitor
extern "C" void msgQueueVisitObjectsInRadius(cMsgQueueVisitor* visitor, sVector4* centre, f32 radius, cReflect* target, u32 flags,
                                             bool checkCommand);

#endif
