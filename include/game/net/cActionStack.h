// The action stack of a unit's behaviour: the top action is mpCurrent, the ones below it hang off
// cOrder::mpBelow. actionStackGetAttackTarget, actionStackIsAttacking and actionStackGetBottomActionTarget are declared in script_calls.h.
#ifndef GAME_NET_CACTIONSTACK_H
#define GAME_NET_CACTIONSTACK_H

#include "game/net/cOrder.h"

struct cObjectId;

class cUnit;
struct sActionData;

extern "C" {
void actionStackUpdate(cActionStack* actions, cUnit* unit);
int actionStackPushAction(cActionStack* actions, cOrder* action);
int actionStackStopCurrent(cActionStack* actions);
int actionStackStopCurrentOfKind5(cActionStack* actions);
int actionStackInsertUnderCurrent(cActionStack* actions, cOrder* action);
int actionStackClearUnderCurrent(cActionStack* actions);
void actionStackPopToBottomAction(cActionStack* actions);
void actionUnlink(cOrder* action);
int actionStackPopTop(cActionStack* actions, sActionStack* from, int keep);
int actionStackLinkOnTop(cActionStack* actions, cOrder* action, sActionStack* to);
int actionStackPopAll(cActionStack* actions, sActionStack* from);
int actionStackIsLinked(cActionStack* actions, cOrder* action);
cOrder* actionStackGetBottomAction(cActionStack* actions);
cOrder* actionStackFindBottomAction(cActionStack* actions);
int actionStackFindFirstAnswer(cActionStack* actions, cReflect** target, int fromBottom);
void actionStackForwardToBottomAction(cActionStack* actions, cReflect* a, cReflect* b, bool c);
int actionStackQueryBottomAction(cActionStack* actions);
cOrder* actionStackFindFirstVf60NotOne(cActionStack* actions);
void actionStackReplaceWith(cActionStack* actions, cOrder* action);
void actionStackDeleteFinished();
sActionData* actionStackGetActionData(cActionStack* actions);
void actionStackGetBottomActionTarget(cObjectId* target, void* actions);
void actionStackGetAttackTarget(cObjectId* target, void* __restrict actions, int* kind);
}

#endif
