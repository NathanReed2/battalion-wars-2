// Base of the entity behaviours; derives from cMsgTarget
// (getClassId overrides its own, getOwner is its getOwner); update and getOrderType are pure, objects come from the pool of
#ifndef GAME_CORDER_H
#define GAME_CORDER_H

#include "game/gtypes.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cMsgClassId.h"
#include "game/net/cMsgNode.h"
#include "game/net/cMsgTarget.h"
#include "game/net/sTargetRef.h"
#include "game/sVector4.h"

class cMovementController;
struct sTargetRef;
struct sVector4;

class cOrder;

extern "C" {
bool orderReplaceActionsFromMessage(cOrder*, void*, int);              // cIdleOrder's handler calls it with 0
void orderPushActionForOwner(cOrder*);                          // cWaitOrder's handler calls it
bool orderIgnoreMessage(void*, void*);                         // called by the handlers that ignore a message
f32 orderGetTime(cOrder* order);
void orderReplaceActions(cOrder* order, cOrder* action);
void* actionHeapAlloc(u32 size);
void actionHeapFree(void* block);
}

// the message classes of the base's handler list
class cFallingMessage;
class cIncomingProjectileMessage;
class cDamagedMessage;
class cPushMessage;
class cUnusedUnitEvent;
class cAttackTargetOrderMessage;
class cEnemyNotificationMessage;
class cPassengerEnteredMessage;
class cPassengerLeftMessage;
class cControlTransferMessage;
class cBoardRequestMessage;
class cObjectInReachMessage;
class cLandOrderMessage;
class cBeachOrderMessage;
class cAerialManoeuvreOrderMessage;
class cUnitRevivedMessage;
class cSteepSlopeMessage;
class cMoveFailedMessage;
class cPlacedOnGroundMessage;
class cEnterCapturePointOrderMessage;
class cDrowningMessage;
class cOutOfBoundsMessage;
class cRunOverWarningMessage;
class cUnusedOrderMessageC;
class cStopAndGuardOrderMessage;
class cMissionEndMessage;
class cSubmarineDiveMessage;
class cProjectileDodgeEvent;
class cFollowObjectOrderMessage;
class cGoToAreaOrderMessage;
class cFollowWaypointOrderMessage;
class cEnterVehicleOrderMessage;
class cUnusedOrderMessageA;
class cUnloadPassengersOrderMessage;
class cUnusedOrderMessageB;
class cGuardPositionOrderMessage;
class cWaitOrderMessage;
class cVictoryDanceOrderMessage;
class cBraceOrderMessage;
class cCowerOrderMessage;
class cIdleOrderMessage;
class cFollowLeaderOrderMessage;

class cWorldObject;
class cUnit;
class cReflect;
class cPlayerController;
struct sMatrix;
struct sActionData;

// The ground record an action is asked about: a block of the movement controller (steerRaiseQueryHeight)
struct sActionQuery {
  int mQueryId;
  f32 mHeight;                                 // the height the best action asked for so far
  u8 pad_08[8];
  sVector4 mDirection;                         // the direction that went with it
};

// An action stack as the extern "C" actionStack functions see it: plain data, so the stack is a
// zero-initialised global
struct sActionStack {
  cOrder* mpCurrent;                    // the top action of the stack (the next ones below it through cOrder::mpBelow)
  f32 mLastUpdateTime;                                 // game time of the last update (actionStackReset sets -1, actionStackUpdate stores the time)
};

// The current action of a behaviour.
class cActionStack : public sActionStack {
public:
    cActionStack();                                        // (the stack empty, the clock -1)
    ~cActionStack();                                       // pops every action
};

extern cMsgClassId gOrderMsgClassId;                           // handler list of this class (parent of the derived classes' lists)

class cOrder : public cMsgTarget {                  // the order base (cBuilding::createDefaultOrder returns it)
public:
    cOrder(cOrderUnit* owner, int kind, s16 flags);
    int getKind() const { return mKind; }
    virtual ~cOrder();
    virtual void* getClassId();                              // returns &gOrderMsgClassId, the handler list
    virtual int getActionMode();                                     // returns mActionMode
    virtual bool update(f32 dt) = 0;                        // pure; actionStackUpdate calls it with the time since the last update and ends the action when it returns 1
    virtual f32 getDamageScale(int) const;                            // returns 1.0f; cPlayerSwimOrder's tests the argument against 0xC
    virtual void onReplaced();                                    // empty
    virtual void onTargetSwapped(cReflect*, cReflect*, bool);          // empty; cFollowObjectOrder's re-aims or drops the target when it is the object (second, set)
    virtual bool isPlayerCommanded();                                    // returns 0; cFollowObjectOrder's: the target is a unit with a player; cFollowLeaderOrder::isPlayerCommanded tests the leader's actions
    virtual bool allowsRevive();                                    // returns 0 (cDeathOrder's returns mFlags == 2)
    virtual int allowsPassingAttacks();                                     // returns 0
    virtual void* findCoverAgainst(const sVector4*) const;              // returns 0; overrides take a nullable position
    virtual int isInHighCover();                                     // returns 0
    virtual f32 getCoverProgress() const;                               // returns 0.0f
    virtual bool mayRecordPosition();                                    // returns 1
    virtual bool isInJump();                                    // returns 0
    virtual bool isFalling();                                    // returns 0
    virtual int isFollowingWaypoints();                                     // returns 0
    virtual bool runsLocalMovement();                                    // returns 0
    virtual int checksSteepSlopes();                                     // returns 0
    virtual int getMarkerState() const;                               // returns 0
    virtual f32 getActionWeight();                                     // returns 1.0f
    virtual int getLinkGroup();                                     // returns 1
    virtual int getOrderType() const = 0;                                 // every derived class overrides it
    virtual int isDefensive() const;                         // returns 0
    virtual f32 getPriority();                                     // returns 0.0f
    virtual int sendOrderTo(cWorldObject*) const;            // returns 0; overrides send the behaviour as an order to the unit
    virtual void setCoverValue(int);                                 // empty; cAttackOrder's stores the argument
    virtual void requestJump(const sVector4*);                     // empty; cRemoteCharacterOrder's forwards the argument, a position, to its beginJump
    virtual bool isLinkable();                                    // returns 1; overrides return their linkable flag
    virtual bool adjustOwnerPlacement(sMatrix* placement) const;                  // returns 0
    virtual int allowsFollowerUpdate();                                     // returns 1
    virtual int isFlanking();                                     // returns 0
    virtual f32 getRequestedHeight(sActionQuery* query, sVector4* up);   // sets up = gAxisY, returns 0.0f; steerRaiseQueryHeight asks the current action and keeps the largest height with its direction
    virtual void noteEnemy(int, int, cOrderUnit*, int);           // passes (msg+8, 4, msg+4, 0)
    virtual cOrder* requestOrder(cOrderUnit*, int, cUnit*, int, int);   // asks the owner for an order of the given kind and sets it up; cGuardOrder state 5 starts the result with actionStackPushAction
    virtual bool usesDefensiveRadius(cOrderUnit*, int, cUnit*);             // true when the owner is not in a seat (unitGetAttackStyle) and the flag (2nd argument) is 0
    virtual bool ignoresOrders();                                    // a flag of the owner's controller
    virtual int canTransferPlayer();                                     // returns 1
    virtual bool tryTransferPlayer(cPlayerController*);                       // returns 0 or 1; the owner's controller is passed (cDeathOrder state 1)
    virtual sActionData* getActionData() const;             // returns 0; actionStackGetActionData takes the first non-null one along the chain; cFollowObjectOrder's picks it by distance, cFollowLeaderOrder's is the leader's

    bool onMsgA(void* msg);

    // The base's handlers of its 42 messages.
    MSG_HANDLER(cOrder, cFallingMessage, onMessage)
    MSG_HANDLER(cOrder, cFollowObjectOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cGoToAreaOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cFollowWaypointOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cEnterVehicleOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cEnterCapturePointOrderMessage, onMessage)
    MSG_HANDLER(cOrder, const cAttackTargetOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cOrder, cDamagedMessage, onMessage)
    MSG_HANDLER(cOrder, cPushMessage, onMessage)
    MSG_HANDLER(cOrder, cUnusedUnitEvent, onMessage)                                // returns 1
    MSG_HANDLER(cOrder, cObjectInReachMessage, onMessage)
    MSG_HANDLER(cOrder, cUnusedOrderMessageA, onMessage)
    MSG_HANDLER(cOrder, cEnemyNotificationMessage, onMessage)
    MSG_HANDLER(cOrder, cPassengerEnteredMessage, onMessage)
    MSG_HANDLER(cOrder, cPassengerLeftMessage, onMessage)
    MSG_HANDLER(cOrder, cControlTransferMessage, onMessage)
    MSG_HANDLER(cOrder, cBoardRequestMessage, onMessage)
    MSG_HANDLER(cOrder, cLandOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cBeachOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cAerialManoeuvreOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cUnloadPassengersOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cUnusedOrderMessageB, onMessage)
    MSG_HANDLER(cOrder, cSteepSlopeMessage, onMessage)
    MSG_HANDLER(cOrder, cMoveFailedMessage, onMessage)                          // returns 0
    MSG_HANDLER(cOrder, cUnitRevivedMessage, onMessage)                         // returns 1
    MSG_HANDLER(cOrder, cGuardPositionOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cWaitOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cUnusedOrderMessageC, onMessage)
    MSG_HANDLER(cOrder, cStopAndGuardOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cPlacedOnGroundMessage, onMessage)                      // returns 1
    MSG_HANDLER(cOrder, cDrowningMessage, onMessage)
    MSG_HANDLER(cOrder, cOutOfBoundsMessage, onMessage)
    MSG_HANDLER(cOrder, cRunOverWarningMessage, onMessage)
    MSG_HANDLER(cOrder, cMissionEndMessage, onMessage)
    MSG_HANDLER(cOrder, cVictoryDanceOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cBraceOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cCowerOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cIdleOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cSubmarineDiveMessage, onMessage)
    MSG_HANDLER(cOrder, cFollowLeaderOrderMessage, onMessage)
    MSG_HANDLER(cOrder, cProjectileDodgeEvent, onMessage)

    static void* operator new(u32 size) {
        return actionHeapAlloc(size);
    }

    static void operator delete(void* block) {
        actionHeapFree(block);
    }

  s32 mActionMode;                                  // the base constructor stores 0; cVictoryDanceOrder stores 0xC, cDeathOrder 13; cStunnedOrder: 4 when its countdown ends, 0 again when animation 0xB plays
  sTargetRef mTarget;                           // base constructor: targetRefInit, then targetRefSetPosition(owner position, 0)
  u8 pad_2C[4];
  s16 mFlags;                                  // the constructor's `flags`; a signed phase / state
  u8 pad_32[2];
  cOrderUnit* mpOwner;
  f32 mfPhaseEnd;                              // the base constructor stores 0.0f; cVictoryDanceOrder stores the time its phase ends
  cOrder* mpAbove;                       // the action above this one in the stack (actionUnlink unlinks)
  cOrder* mpBelow;                       // tested by cGoToAreaOrder::onReachedTarget
  cActionStack* mpActions;
  u8 mbFinished;
  u8 pad_49[3];
  s32 mKind;
};

extern "C" {
bool orderReplaceActionsFromMessageKeepLink(cOrder* order, cFollowLeaderOrderMessage* message);
const sVector4* targetRefGetPosition(const sTargetRef* target);  // the target's position
int orderSubOrderKind(int kind);
int orderGetTargetOrderKind(cOrder* order);
int orderHeadForTarget(cOrder* order, f32 a, f32 b);
int targetRefCountUnitsWithCloseTarget(sTargetRef* target, cMovementController* controller, u32* count, u32* blocked);
int targetRefsAreClose(sTargetRef* a, const sTargetRef* b);
void orderRaiseKindToLink(cOrder* order);  // cOrder
void targetRefClear(sTargetRef* target);
void targetRefSetObject(sTargetRef* target, cReflect* object, f32 radius, const sVector4* offset);
void targetRefSetPosition(sTargetRef* target, const sVector4* position, f32 radius);  // the target becomes the position
int targetRefResolvePosition(const sTargetRef* target, sVector4* out);  // the target's position with its offset
}
#endif
