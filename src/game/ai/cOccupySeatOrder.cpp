// Three behaviours of a unit (cOrder): cFollowLeaderOrder walks to the current point of the order list, cOccupySeatOrder is sent
// to another unit and answers four messages (the boarding request among them), cOccupyCarrierOrder derives from it.
#include "game/cUnitBrain.h"
#include "game/net/cOccupyCarrierOrder.h"
#include "game/net/cFollowLeaderOrder.h"
#include "game/cFollowLink.h"
#include "game/cFollowerList.h"
#include "game/net/cControlTransferMessage.h"
#include "game/net/cPassengerLeftMessage.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cJumpOrder.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/net/cGoToAreaOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cPlayerController.h"
#include "game/cPathWorldQuery.h"
#include "game/net/event_ids.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cGame.h"
#include "game/net/cNetObject.h"
#include "game/cMovingUnit.h"
#include "game/cAnimatedModel.h"
#include "game/cCharacter.h"
#include "game/cSurfaceVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cCapturePoint.h"
#include "game/cLevelSettings.h"
#include "game/cUnitGroupSelector.h"
#include "game/findObject.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/net/cDriveOffCarrierOrder.h"
#include "game/net/cActionStack.h"
#include "game/vec_ops.h"
#include "game/net/cOrder.h"
#include "game/cUnitAnimationCommand.h"
#include "game/pathTileGrid.h"
#include "game/cUnit.h"
#include "game/cPlayerSettings.h"

extern "C" {
cActionStack* unitGetActions(cReflect* unit);                              // the same
void* unitGetMovement(cOrderUnit* unit);
void* unitGetAnimation(cOrderUnit* unit);
void* unitGetWeapons(cOrderUnit* unit);                                     // of the block
bool unitQueryBottomAction(cReflect* unit);
int unitFindFirstActionAnswer(cReflect* unit, int a, int b);
void unitStopMovement(void* block, int stop);                                // stops the movement
void unitHeadForPosition(void* block, const sVector4* position, f32 a, f32 speed, int c);   // heads for the position
void unitSetMoveGoal(void* block, sTargetNode* point, const sVector4* position, f32 speed);
void unitTurnToPosition(void* block, f32 value, const sVector4* position);
void unitSetMovePlacement(void* block, sMatrix* placement);
void characterResetMovement(void* block);
void* weaponTableFindFirstSlotTarget(void* list, s16* index);
void* weaponTableGetWeapon(void* list, s16 index);
int weaponCanTurnToTarget(void* a, void* b);
void unitTryBanter(cOrderUnit* unit);
void unitReleaseShadow(cOrderUnit* unit);
void unitSetVelocity(cOrderUnit* unit, const sVector4* velocity);
void unitSetAngularVelocity(cOrderUnit* unit, const sVector4* angularVelocity);
bool characterPlaySeatAnimation(cOrderUnit* unit, cOrderUnit* target, u8 seat);
int seatHasNoExit(cOrderUnit* seat);
}

// type ids of the messages (the statics live with the senders)
extern s8 gOutOfBoundsMessageTypeIdGuard;
extern s32 gOutOfBoundsMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;
extern f32 gFollowRangeExtra;  // a distance added to the follow range

// the leader's reach to the order: 8 + its range + twice the model's size
static inline f32 orderReach(f32 range, const f32& bodySize) {
    return 8.0f + range + 2.0f * bodySize;
}

// the same reach through a named result
static inline f32 namedOrderReach(f32 range, const f32& bodySize) {
    f32 reach = 8.0f + range + 2.0f * bodySize;
    return reach;
}

// the point is reset twice, by its constructor and here
cFollowLeaderOrder::cFollowLeaderOrder(cOrderUnit* owner, int kind) : cOrder(owner, kind, 0), mFailedTries(0), mRetryDelay(0) {
    f32 height;
    f32 stamp, time;
    time = mpOwner->getStaggerDelay();
    stamp = mpOwner->mLastCombatTime;
    if (orderGetTime(this) - stamp < 5.0f) {
        time += 8.0f;
    }
    mfPhaseEnd = time + orderGetTime(this);
    unitStopMovement(unitGetMovement(mpOwner), 0);
    mPoint.reset(0.0f);
    mHasPoint = 0;
    cOrder* current = unitGetActions(mpOwner)->mpCurrent;
    if (current) {
        height = current->mTarget.mReachRadius;
        targetRefSetPosition(&mTarget, targetRefGetPosition(&current->mTarget), height);
    } else {
        cOrderUnit* unit = mpOwner;
        targetRefSetPosition(&mTarget, &unit->mPosition, unit->getInfo()->mDefensiveRadius);
    }
}

int cFollowLeaderOrder::getMarkerState() const {
    cFollowerList* link = mpOwner->mOrderLink.mpFollowing;
    if (link) {
        return unitFindFirstActionAnswer(static_cast<cMovingUnit*>(link->mpOwner->mpUnit), 0, 0);
    }
    return 0;
}

// heads for the order list's current point, or stops; never ends
bool cFollowLeaderOrder::update(f32) {
    f32 speed;
    sTargetNode* point = mpOwner->mOrderLink.getCurrentWaypoint();
    if (point && mRetryDelay <= 0) {
        if (isClear()) {
            mFailedTries = 0;
            mPoint.mPlace = point->mPlace;
            mPoint.mbSkipPlacement = point->mbSkipPlacement;
            mHasPoint = 1;
        } else {
            mFailedTries++;
        }
        mRetryDelay = 0;
    } else {
        mRetryDelay--;
    }
    mFlags = getMode();
    int kind = 0;
    sActionData* data = getActionData();
    int result = 0;
    cMovingUnit* leader;
    cFollowerList* link = mpOwner->mOrderLink.mpFollowing;
    sVector4 dest = mpOwner->mPosition;
    if (point) {
        dest.x = point->mPlace.mPos.x;
        dest.z = point->mPlace.mPos.z;
    } else if (link) {
        leader = static_cast<cMovingUnit*>(link->mpOwner->mpUnit);
        psCopyVec4(&dest, &leader->mPosition);
    }
    f32 range = mTarget.mReachRadius * mTarget.mReachRadius;
    if (lengthSqXZ(psSub3(mpOwner->mPosition, dest)) <= range && link) {
        cOrder* order = unitGetActionStack(static_cast<cMovingUnit*>(link->mpOwner->mpUnit))->mpCurrent;
        if (order) {
            leader = static_cast<cMovingUnit*>(link->mpOwner->mpUnit);
            const sVector4* position = targetRefGetPosition(&order->mTarget);
            f32 reach = lengthSqXZ(psSub3Pairs(*position, leader->mPosition));
            // the reach is squared
            cAnimatedModel* body = static_cast<cMovingUnit*>(link->mpOwner->mpUnit)->getCollisionModel();
            f32 radius = order->mTarget.mReachRadius;
            if (reach < orderReach(order->mTarget.mReachRadius, static_cast<cMovingUnit*>(link->mpOwner->mpUnit)->getCollisionModel()->mBoundingRadius) * namedOrderReach(radius, body->mBoundingRadius)) {
                kind = order->getOrderType();
                // the goal of the order's own kind: its owner goal; none when the order's mKind is 4
                sTargetRef* goal = &mTarget;
                if (kind == 0x2B) {
                    goal = order->mKind != 4 ? &static_cast<cFollowWaypointOrder*>(order)->mOwnerGoal : 0;
                }
                if (kind == 0x14) {
                    goal = order->mKind != 4 ? &static_cast<cGoToAreaOrder*>(order)->mOwnerGoal : 0;
                }
                if (goal && kind != 9) {
                    result = brainEngageThreat(mpOwner->mpAnim, data, goal);
                }
                if (result == 0 && (kind == 2 || kind == 1 || kind == 9 || kind == 0x2B || kind == 0x14)) {
                    result = brainReactToThreat(mpOwner->mpAnim);
                }
            }
        }
    }
    if (result == 0) {
        result = brainCheckPickupsAndMarkers(mpOwner->mpAnim, data);
    }
    if (result == 1) {
        return false;
    }
    switch (mFlags) {
    case 0: {
        sVector4 target(point->mPlace.mPos.x, 0.0f, point->mPlace.mPos.z, 1.0f);
        if (mpOwner->isKindOf(&cWaterVehicle::sClass)) {
            sVector4 here = mpOwner->mPosition;
            if (psDot3(&psSub3Pairs(target, here), &mpOwner->mForward) < 0.0f) {
                psCopyVec4(&target, &here);
            }
        }
        speed = mpOwner->getForwardSpeed();
        unitHeadForPosition(unitGetMovement(mpOwner), &target, 0.0f, speed, 0);
        break;
    }
    case 1:
        unitStopMovement(unitGetMovement(mpOwner), 0);
        break;
    case 2:
        if (mHasPoint) {
            sVector4 target(mPoint.mPlace.mPos.x, 0.0f, mPoint.mPlace.mPos.z, 1.0f);
            speed = mpOwner->getForwardSpeed();
            unitSetMoveGoal(unitGetMovement(mpOwner), &mPoint, &target, speed);
        } else {
            speed = mpOwner->getForwardSpeed();
            unitSetMoveGoal(unitGetMovement(mpOwner), point, &dest, speed);
        }
        break;
    }
    if (result == 0 && kind == 9 && mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        s16 index = -1;
        cOrderUnit* other = (cOrderUnit*)weaponTableFindFirstSlotTarget(unitGetWeapons(mpOwner), &index);
        if (other) {
            if (!weaponCanTurnToTarget(weaponTableGetWeapon(unitGetWeapons(mpOwner), index), other)) {
                unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &other->mPosition);
            }
        }
    }
    if (result == 0 && mpOwner->mOrderLink.mpFollowing) {
        unitChooseSubmarineDiveOrSurface(mpOwner->mpAnim, static_cast<cMovingUnit*>(mpOwner->mOrderLink.mpFollowing->mpOwner->mpUnit));
    }
    if (kind == 2 || kind == 1 || kind == 9) {
        unitTryBanter(mpOwner);
    }
    return false;
}

sActionData* cFollowLeaderOrder::getActionData() const {
    cFollowerList* link = mpOwner->mOrderLink.mpFollowing;
    if (link) {
        return actionStackGetActionData(unitGetActionStack(static_cast<cMovingUnit*>(link->mpOwner->mpUnit)));
    }
    return gLevelSettings->getActionData(9, 0);
}

// the squared length over x and z
static inline f32 lengthSqXZ(const sVectorXZ& vec) {
    sVectorXZ v = vec;
    sVectorXZ c;
    c.x = v.x;
    c.z = v.z;
    return c.x * c.x + c.z * c.z;
}

static inline sVectorXZ operator-(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ r;
    r.x = a.x - b.x;
    r.z = a.z - b.z;
    return r;
}

// the squared ground distance from b to a
static inline f32 lengthSqOfXZ(const sVectorXZ& vec) {
    return lengthSqXZ(vec);
}
static inline f32 flatDistanceSq(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ delta = a - b;
    return lengthSqOfXZ(delta);
}

// 1 without a point, 2 close to it with fewer than 5 failed tries, else 0
int cFollowLeaderOrder::getMode() {
    sTargetNode* point = mpOwner->mOrderLink.getCurrentWaypoint();
    if (!point) {
        return 1;
    }
    cOrderUnit* owner = mpOwner;
    sVectorXZ here;
    here.set(owner->mPosition.x, owner->mPosition.z);
    f32 extra = gFollowRangeExtra;
    cFollowerList* following = owner->orderLink()->mpFollowing;
    f32 range = following->mSpacing + extra;
    if (flatDistanceSq(point->mPlace.mPos, here) < range * range) {
        return mFailedTries >= 5 ? 0 : 2;
    }
    return 0;
}

bool cFollowLeaderOrder::isPlayerCommanded() {
    cFollowerList* link = mpOwner->mOrderLink.mpFollowing;
    if (link) {
        return unitQueryBottomAction(static_cast<cMovingUnit*>(link->mpOwner->mpUnit));
    }
    return false;
}

int cFollowLeaderOrder::getOrderType() const {
    cFollowerList* link = mpOwner->mOrderLink.mpFollowing;
    if (link) {
        cMovingUnit* leader = static_cast<cMovingUnit*>(link->mpOwner->mpUnit);
        if (leader) {
            return leader->getActionState();
        }
    }
    return 0xB;
}

// isClear's tail: both units on the same ground, or neither on any and the line between them free
static inline bool sameGroundOrClearLine(cPathWorld* world, cPathWorldQuery* query, const sVector4* here, sVector4* dest,
                                         u32 hit, u32 ground) {
    if (hit && ground) {
        if (hit == ground) {
            return true;
        }
        return false;
    }
    if (hit || ground) {
        return false;
    }
    return tileGridGetQueryLineCost(&world->mZones, query, here, dest) < 3.402823466e+38f;
}

// nothing blocks the way from the unit to the point (the world's ray query)
// dest.w is stored by neither (it stays undefined)
bool cFollowLeaderOrder::isClear() {
    sTargetNode* point = mpOwner->mOrderLink.getCurrentWaypoint();
    if (!point) {
        return false;
    }
    const sVector4* here = &mpOwner->mPosition;
    sVectorXZ flat;  // stored and never read
    sVector4 dest;                              // w is not stored: the callees get what the stack held
    sTileRef out50;
    flat.x = point->mPlace.mPos.x;
    flat.z = point->mPlace.mPos.z;
    f32 y = here->y;                            // read before dest's stores, which would hold the load back
    dest.x = flat.x;
    dest.y = y;
    dest.z = flat.z;
    f32 flatSq = flat.lengthSq();
    f32 radius = mpOwner->getModel()->mpResource->mSize;
    int maxWaterDepth = mpOwner->getPathFindingMaxWaterDepth();
    int minWaterDepth = mpOwner->getPathFindingMinWaterDepth();
    int maxGradient = mpOwner->getPathFindingMaxGradient();
    cPathWorldQuery query(*here, dest, radius, maxGradient, minWaterDepth, maxWaterDepth);
    cPathWorld* world = gGame.mpPathWorld;
    int out38;
    int out3C;
    u32 out58;
    out50.mpTile = 0;
    out50.mSubTile = 0;
    if (!pathWorldProbeGround(world, &out38, &out3C, &out50, &out58, &query, &dest, 0)) {
        return false;
    }
    return sameGroundOrClearLine(world, &query, here, &dest, out58, mpOwner->getMoveController()->mMoveWatch.mpGroundEdge);
}

cFollowLeaderOrder::~cFollowLeaderOrder() {}

// the order ignores these messages
bool cOccupySeatOrder::onMessage(cOutOfBoundsMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cOccupySeatOrder::onMessage(cFallingMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cOccupySeatOrder::cOccupySeatOrder(cOrderUnit* owner, cOrderUnit* target) : cOrder(owner, 5, 0) {
    mpTarget = target;
    mReserved = 0;
    mpAttachment = 0;
    mPosted = 0;
    mStarting = 1;
    mHasAttachment = 0;
    mOffsetSet = 0;
}

// v turned by the rows of m (a direction: no translation)
static inline void turnDirection(sVector4* out, const sVector4* v, const sVector4* m) {
    psXformDirWAfter(out, v, m);
}

// the inverse of the node's rigid placement: the rotation transposed (w 0), the translation turned back
static inline void invertRigid(sVector4* inverse, const cModelNode* node) {
    inverse[0].x = node->mRight.x;
    inverse[0].y = node->mUp.x;
    inverse[0].z = node->mForward.x;
    inverse[0].w = 0.0f;
    inverse[1].x = node->mRight.y;
    inverse[1].y = node->mUp.y;
    inverse[1].z = node->mForward.y;
    inverse[1].w = 0.0f;
    inverse[2].x = node->mRight.z;
    inverse[2].y = node->mUp.z;
    inverse[2].z = node->mForward.z;
    inverse[2].w = 0.0f;
    turnDirection(&inverse[3], &node->mPosition, inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
}

// diff in the node's axes: one routine around the inverse and the turn
static inline void turnIntoNodeFrame(sVector4* out, const sVector4* diff, const cModelNode* node) {
    sVector4 inverse[4];
    invertRigid(inverse, node);
    turnDirection(out, diff, inverse);
}

// the offset of the attachment from the owner's model node, in the node's axes (the owner is read above the
// attachment test; node->mPosition's pairs and w are loaded once for the difference, the inverse and the result)
void cOccupySeatOrder::updateOffset() {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        if (mHasAttachment) {
            cOrderUnit* owner = mpOwner;
            if (mpAttachment) {
                owner->refreshModelPlacement(1);
                cModelNode* attach = mpAttachment;
                cModelNode* node = mpOwner->mpModel->mpNode;
                sVector4 diff = psSub3Pairs(node->mPosition, attach->mPosition);
                turnIntoNodeFrame(&mOffset, &diff, node);
            } else {
                psCopyVec4(&mOffset, &gOrigin);
            }
            mOffsetSet = 1;
        }
    } else {
        mOffsetSet = 1;
    }
}

bool cOccupySeatOrder::update(f32) {
    if (mStarting) {
        if (getMarkerState() == 0x12 || getMarkerState() == 0x10) {
            cPlayerController* player = unitFindLocalPlayer(mpOwner);
            if (player) {
                reinterpret_cast<cUnitGroupSelector*>(player->mpCursorState)->startIfEnabled();   // sCursorState is this class (cUnitGroupSelector.h)
            }
        }
        mStarting = 0;
    }
    if (!mOffsetSet) {
        updateOffset();
    }
    return false;
}

// the jump's step is one expression per branch: 12 units along the direction or against the facing, times the message's
// scale.
// the unit is told to leave its seat (cExitCarrierMessage, the exit): a character jumps out (cJumpOrder), a vehicle drives off
bool cOccupySeatOrder::onMessage(cExitCarrierMessage* msg) {
    cActionStack* actions = mpActions;
    if (mpOwner->mSeatIndex == -1) {
        return true;
    }
    int seat = seatHasNoExit(mpTarget->getSeat(mpOwner->mSeatIndex));
    mpTarget->unloadSeat(mpOwner->mSeatIndex, reinterpret_cast<const sVector4*>(&msg->mDirectionX), msg->mExitScale, msg->mbEject);   // mDirectionX..Z are the position
    sVector4 direction;
    direction.x = msg->mDirectionX;
    direction.y = msg->mDirectionY;
    direction.z = msg->mDirectionZ;
    direction.w = msg->mDirectionW;
    divideByLength(direction, psSqrtNewton(psLengthSq3(&direction)));
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        cOrderUnit* character = mpOwner;
        character->mDrawFlags |= 4;
        releaseUnit();
        mPosted = 1;
        actionStackPopAll(actions, actions);
        if (msg->mJumpScale) {
            f32 scale = msg->mJumpScale;
            sVector4 step;
            if (msg->mbBackwards) {
                psCopyVec4(&step, &psScale4(psScale4(psNeg3Pairs(mpOwner->mForward), 12.0f), scale));
            } else {
                psCopyVec4(&step, &psScale4(psScale4(direction, 12.0f), scale));
            }
            step.y = msg->mJumpScale * character->getTypeData()->mJumpHeight;
            f32 delay = seat ? 0.5f : 0.0f;
            actionStackPushAction(actions, new cJumpOrder(mpOwner, &step.x, msg->mbBackwards, 0, delay, reinterpret_cast<cMovingUnit*>(mpTarget)));
        } else {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0xA);
            actionStackPushAction(actions, new cWaitOrder(mpOwner, 0, &mpOwner->mPosition, 0.0f));
        }
    }
    if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        cOrderUnit* vehicle = mpOwner;
        actionStackPopAll(actions, actions);
        actionStackPushAction(actions, vehicle->createDefaultOrder(0));
        actionStackPushAction(actions, new cDriveOffCarrierOrder(mpOwner, mpTarget));
    }
    cPassengerLeftMessage event(mpOwner);
    u8* queue = mpTarget->mMessages;
    msgQueueDispatch(queue, &event, getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId));
    return true;
}

// the unit takes a seat in the target (characters only)
bool cOccupySeatOrder::reserveSeat() {
    if (!mpOwner->isKindOf(&cCharacter::sClass)) {
        return true;
    }
    return characterPlaySeatAnimation(mpOwner, mpTarget, mpOwner->mSeatIndex);
}

void cOccupySeatOrder::findAttachment() {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        mpAttachment = mpOwner->showSeatJoints(mpTarget);
        mHasAttachment = 1;
    }
}

void cOccupySeatOrder::releaseUnit() {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        mpOwner->showAllJoints();
    }
}

// true when the message is about another unit
bool cOccupySeatOrder::onMessage(cControlTransferMessage* msg) {
    return mpOwner != msg->mpUnit;
}

// 0x10 for a capture point, 0x12 for the one kind of object, else 2
int cOccupySeatOrder::getMarkerState() const {
    cObjectId capture;
    capture.mValue = mpOwner->mContainerId;
    if (findObject(capture)->isKindOf(&cCapturePoint::sClass)) {
        return 0x10;
    }
    cObjectId id;
    id.mValue = mpOwner->mContainerId;
    if (static_cast<cOrderUnit*>(findObject(id))->getGroupType() == 0x19) {
        return 0x12;
    }
    return 2;
}

cOccupyCarrierOrder::cOccupyCarrierOrder(cOrderUnit* owner, cOrderUnit* target) : cOccupySeatOrder(owner, target) {
    mbFirstUpdate = 1;
}

bool cOccupyCarrierOrder::update(f32 time) {
    cOccupySeatOrder::update(time);
    if (mbFirstUpdate) {
        findAttachment();
        unitReleaseShadow(mpOwner);
        mpOwner->mDrawFlags &= ~4;
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            characterResetMovement(unitGetMovement(mpOwner));
            psCopyVec4HiFirst(&mpOwner->mLocalVelocity, &gOrigin);
            unitSetVelocity(mpOwner, &gOrigin);
            unitSetAngularVelocity(mpOwner, &gOrigin);
        }
        mbFirstUpdate = 0;
    }
    if (!mReserved) {
        mReserved = reserveSeat();
    }
    return false;
}

// the placement matrix of a character on a vehicle is moved by the attachment's offset
bool cOccupyCarrierOrder::adjustOwnerPlacement(sMatrix* placement) const {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        cModelNode* attach = mpAttachment;
        if (attach) {
            sVector4 shift;
            if (mOffsetSet) {
                psXformDirWAfterHigh(&shift, &mOffset, placement);
            } else {
                cModelNode* node = mpOwner->mpModel->mpNode;
                sVector4 diff = psSub3(node->mPosition, attach->mPosition);
                psCopyVec4(&shift, &diff);
            }
            psAddVec3To(&placement->mRow[3], &shift);
        }
        unitSetMovePlacement(unitGetMovement(mpOwner), placement);
        return true;
    }
    if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        unitSetMovePlacement(unitGetMovement(mpOwner), placement);
        return true;
    }
    return false;
}

int cOccupySeatOrder::getOrderType() const {
    return 0x12;
}

void* cOccupySeatOrder::getClassId() {
    return &gOccupySeatOrderMsgClassId;
}

cOccupyCarrierOrder::~cOccupyCarrierOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cJumpOrder's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cExitCarrierMessage>() { return cExitCarrierMessage::typeId(); }
template <> inline s32 msgTypeId<cControlTransferMessage>() { return getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId); }
template <> inline s32 msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline s32 msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

// the handler list and the four message nodes
cMsgClassId gOccupySeatOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cOccupySeatOrder, cExitCarrierMessage> sExitCarrierMessageNode(gOccupySeatOrderMsgClassId, &cOccupySeatOrder::onMessage);
static cMsgNode<cOccupySeatOrder, cControlTransferMessage> sControlTransferMessageNode(gOccupySeatOrderMsgClassId, &cOccupySeatOrder::onMessage);
static cMsgNode<cOccupySeatOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gOccupySeatOrderMsgClassId, &cOccupySeatOrder::onMessage);
static cMsgNode<cOccupySeatOrder, cFallingMessage> sFallingMessageNode(gOccupySeatOrderMsgClassId, &cOccupySeatOrder::onMessage);
