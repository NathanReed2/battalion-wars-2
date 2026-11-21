// The damage batch message and the net object table; the receivers and the player units are
// cNetPlayerUnits.cpp.
#include "game/cObject.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetMessage.h"
#include "game/net/cNetObject.h"
// the message classes the table relays, in the table header's order (it only forward-declares the throw and pathing
// messages, so a file that includes it does not parse their type ids)
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/sNetVec3.h"
#include "game/net/sNetVec4.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetRelayHandler.h"
#include "game/net/cMsgClassId.h"
#include "game/net/cNetLobby.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cNetPickupDropMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetInstallationArmyMessage.h"
#include "game/net/cNetLocalControlGrantMessage.h"
#include "game/net/cNetLocalControlRequestMessage.h"
#include "game/net/cNetUnitReviveMessage.h"
#include "game/net/cNetUnitDeactivateMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetSkillMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetPlayerUnitMessage.h"
#include "game/net/cNetDamageBatchMessage.h"
#include "game/cProfileCounter.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cGame.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/cNetPickupRemoveMessage.h"
#include "game/net/cNetDestroyableKillMessage.h"
#include "game/net/cNetMissionCompleteMessage.h"
#include "game/net/cNetSkirmishScoreMessage.h"
#include "game/net/cNetSlotRequestMessage.h"
#include "game/net/cNetSlotOccupantMessage.h"
#include "game/net/cNetSlotVacateMessage.h"
#include "game/net/cCoverObject.h"
#include "game/net/cNetCutsceneSkipMessage.h"
#include "game/net/cNetCoopMarkerClearMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessage.h"
#include "game/net/cNetCoopMarkerAnswerMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/cNetCoopMarkerPositionMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetVariableBoolMessage.h"
#include "game/net/cNetVariableNumberMessage.h"
#include "game/net/cDespawnMessage.h"
#include "game/net/cNetTypeSlot.h"
#include "game/cStrategicInstallation.h"
#include "game/net/cNetTarget.h"
#include "game/cDamagedMessage.h"
#include "game/net/cSpawnMessage.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cNetMessageDispatcher.h"
#include "game/cReflectionManager.h"
#include "game/cCapturePoint.h"
#include "game/cTroop.h"
#include "game/cUnitCarrier.h"
#include "game/net/net6_calls.h"
#include "game/cDestroyableObject.h"
#include "game/cCutsceneSkip.h"
#include "game/kuju_ps.h"

cNetDamageBatchMessage::cNetDamageBatchMessage()
{
    clear();
}

void cNetDamageBatchMessage::clear()
{
    memset(mAmount, 0, sizeof(mAmount));
    mEmpty = 1;
}

static inline u32 streamPosition(const cBitStream* stream) { return stream->mPosition; }

void cNetDamageBatchMessage::write(cBitStream* stream) const
{
    u32 startPos = streamPosition(stream);
    stream->writeRangeU(0u, 0u, 0xFFu); // count, patched below
    if (!mEmpty) {
        u8 count = 0;
        for (u32 id = 0; id < 255; id++) {
            if (mAmount[id] > 0.0f) {
                count++;
                stream->writeRangeU(id, 0u, 0xFFu);
                stream->writeFloat(mAmount[id]);
                stream->writeBits(mValue[id], 8);
            }
        }
        u32 endPos = streamPosition(stream);
        stream->mPosition = startPos;
        stream->writeRangeU(count, 0u, 0xFFu);
        stream->mPosition = endPos;
    }
}

void cNetDamageBatchMessage::read(cBitStream* stream)
{
    clear();
    u8 count = stream->readRangeU(0u, 0xFFu);
    for (int i = 0; i < count; i++) {
        u8 id = stream->readRangeU(0u, 0xFFu);
        mAmount[id] = stream->readFloat();
        mValue[id] = stream->readBits(8);
    }
}

void cNetDamageBatchMessage::add(cNetDamageMessage msg)
{
    if (msg.mDamage > 0.0f) {
        mAmount[msg.mObjectId] += msg.mDamage;
        mValue[msg.mObjectId] = msg.mAttackerId;
        mEmpty = 0;
    }
}

int cNetDamageBatchMessage::isEmpty() const
{
    return mEmpty;
}

void cNetDamageBatchMessage::dispatchTo(cNetObjectTable* table) const
{
    for (u32 id = 0; id < 255; id++) {
        if (mAmount[id] > 0.0f) {
            cNetObject* object = table->getObject(id);
            if (object) {
                cNetDamageMessage msg;
                msg.mObjectId = id;
                msg.mDamage = mAmount[id];
                msg.mAttackerId = mValue[id];
                msg.dispatch(&object->mQueue);
            }
        }
    }
}

cNetObjectTable::cNetObjectTable(cNetMessageDispatcher* knet)
    : mNextTypeId(0)
    , mbDamageQueued(0)
    , mLastSendTime(0)
{
    mpKnet = knet;
    clearObjects();
    clearTypeSlots();
}

// the accumulators are tested and cleared in the member array and sent through a pointer to the table
void cNetObjectTable::update(const sNetTime&) // time argument unused
{
    for (u32 i = 0; i < mObjectCount; i++) {
        if (mObjects[i])
            objectIsLive(reinterpret_cast<cObject*>(mObjects[i])); // result unused
    }
    if (mbDamageQueued) {
        sNetTime now;
        getTimeMs(&now.mTicks);
        if ((now.mTicks - mLastSendTime) * 0.001f >= 1.0f) {
            cNetDamageBatchMessage* accumulators = mAccumulators;
            for (int i = 0; i < 4; i++) {
                if (!mAccumulators[i].isEmpty()) {
                    sNetMask mask;
                    mask.mBits = 1 << i;
                    mpKnet->send1(&accumulators[i], mask);
                    mAccumulators[i].clear();
                }
            }
            mbDamageQueued = 0;
            sNetTime sent;
            getTimeMs(&sent.mTicks);
            mLastSendTime = sent.mTicks;
        }
    }
}

void cNetObjectTable::reset()
{
    clearObjects();
    clearTypeSlots();
    clearLastTimes();
    clearAccumulators();
}

void cNetObjectTable::clearObjects()
{
    for (int i = 0; i < 255; i++)
        mObjects[i] = 0;
    mObjectCount = 0;
}

void cNetObjectTable::clearTypeSlots()
{
    for (int i = 0; i < 16; i++)
        mTypeSlots[i] = 0;
    mTypeSlotCount = 0;
}

void cNetObjectTable::clearLastTimes()
{
    memset(mLastTime, 0, sizeof(mLastTime));
}

void cNetObjectTable::clearAccumulators()
{
    for (int i = 0; i < 4; i++)
        mAccumulators[i].clear();
    mbDamageQueued = 0;
}

cNetObject* cNetObjectTable::getObject(u8 id) const
{
    if (id == 0xFF)
        return 0;
    return mObjects[id];
}

cNetTypeSlot* cNetObjectTable::getTypeSlot(u8 index) const
{
    if (index == 0xFF)
        return 0;
    return mTypeSlots[index];
}

u32 cNetObjectTable::addObject(cNetObject* object)
{
    if (mObjectCount < 255) {
        u32 id = mObjectCount;
        mObjects[id] = object;
        mObjectCount++;
        return id;
    }
    return 0xFF;
}

u32 cNetObjectTable::addTypeSlot(cNetTypeSlot* slot)
{
    if (mTypeSlotCount < 16) {
        u32 index = mTypeSlotCount;
        mTypeSlots[index] = slot;
        mTypeSlotCount++;
        return index;
    }
    return 0xFF;
}

void cNetUnitKilledMessage::write(cBitStream* stream) const
{
    stream->writeBits(mVictimId, 8);
    stream->writeBits(mKillerId, 8);
    stream->writeBit(mbAwardDeathScore);
    stream->writeBits(mSequence, 4);
}

void cNetUnitKilledMessage::read(cBitStream* stream)
{
    mVictimId = stream->readBits(8);
    mKillerId = stream->readBits(8);
    mbAwardDeathScore = stream->readBit();
    mSequence = stream->readBits(4);
}

void cNetObjectTable::sendUnitKilled(cNetObject* source, cNetObject* target, int flag)
{
    cNetUnitKilledMessage msg;
    msg.mVictimId = source->mNetId;
    msg.mKillerId = target ? target->mNetId : 0xFF;
    msg.mbAwardDeathScore = flag;
    msg.mSequence = source->mSpawnCounter;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&msg, mask);
}

void cNetObjectTable::sendKillBonus(const cNetObject* source, const cNetObject* target)
{
    u8 sourceId = source->mNetId;
    u8 targetId = target->mNetId;
    cNetKillBonusMessage msg;
    msg.mVictimId = sourceId;
    msg.mKillerId = targetId;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(0);
    knet->send1(&msg, mask);
}

void cNetObjectTable::receive(int sender, cNetKillBonusMessage msg)
{
    cNetObject* a = getObject(msg.mVictimId);
    cNetObject* b = getObject(msg.mKillerId);
    if (a && b)
        a->mDeathScore += gMissionData->captureBonus(a, b);
}

void cNetObjectTable::sendLocalControlRequest(cNetObject* source)
{
    cNetLocalControlRequestMessage msg;
    msg.mObjectId = source->mNetId;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&msg, mask);
}

void cNetObjectTable::receive(int sender, cNetLocalControlRequestMessage msg)
{
    cNetObject* object = getObject(msg.mObjectId);
    if (object && object->canTransferControl()) {
        object->becomeRemote();
        sendLocalControlGrant(object);
    }
}

void cNetObjectTable::sendLocalControlGrant(cNetObject* source)
{
    cNetLocalControlGrantMessage msg;
    msg.mObjectId = source->mNetId;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&msg, mask);
}

// Static initialiser: the class descriptor of the table and the ten relay handlers, in the order of the message ids.
cMsgClassId gNetObjectTableMsgClassId(&gMsgQueueMsgClassId);

static cNetRelayHandler<cNetMotionMessage> sNetMotionMessageRelay(&cNetObjectTable::relayMotion);
static cNetRelayHandler<cNetAirVehicleMotionMessage> sNetAirVehicleMotionMessageRelay(&cNetObjectTable::relayAirVehicleMotion);
static cNetRelayHandler<cNetPathingMessage> sNetPathingMessageRelay(&cNetObjectTable::relayPathing);
static cNetRelayHandler<cNetCharacterStateMessage> sNetCharacterStateMessageRelay(&cNetObjectTable::relayCharacterState);
static cNetRelayHandler<cNetGroundVehicleStateMessage> sNetGroundVehicleStateMessageRelay(&cNetObjectTable::relayGroundVehicleState);
static cNetRelayHandler<cNetWaterVehicleStateMessage> sNetWaterVehicleStateMessageRelay(&cNetObjectTable::relayWaterVehicleState);
static cNetRelayHandler<cNetAirVehicleStateMessage> sNetAirVehicleStateMessageRelay(&cNetObjectTable::relayAirVehicleState);
static cNetRelayHandler<cNetBuildingStateMessage> sNetBuildingStateMessageRelay(&cNetObjectTable::relayBuildingState);
static cNetRelayHandler<cNetProjectileShotMessage> sNetProjectileShotMessageRelay(&cNetObjectTable::relayProjectileShot);
static cNetRelayHandler<cNetScatterShotMessage> sNetScatterShotMessageRelay(&cNetObjectTable::relayScatterShot);

void cNetObjectTable::receive(int sender, cNetLocalControlGrantMessage msg)
{
    cNetObject* object = getObject(msg.mObjectId);
    if (object)
        object->becomeLocal();
}

bool cNetObjectTable::relayMotion(cNetMotionMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetMotionMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayAirVehicleMotion(cNetAirVehicleMotionMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetAirVehicleMotionMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayPathing(cNetPathingMessage& msg)
{
    static cProfileCounter zone("NetworkPathing");
    zone.mCount++;
    zone.addTime(0.0f);
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetPathingMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayCharacterState(cNetCharacterStateMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetCharacterStateMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayGroundVehicleState(cNetGroundVehicleStateMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetGroundVehicleStateMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayWaterVehicleState(cNetWaterVehicleStateMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetWaterVehicleStateMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayAirVehicleState(cNetAirVehicleStateMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetAirVehicleStateMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayBuildingState(cNetBuildingStateMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(&static_cast<cNetBuildingStateMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayProjectileShot(cNetProjectileShotMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&static_cast<cNetProjectileShotMessageBase&>(msg), mask);
    return true;
}

bool cNetObjectTable::relayScatterShot(cNetScatterShotMessage& msg)
{
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&static_cast<cNetScatterShotMessageBase&>(msg), mask);
    return true;
}

void cNetObjectTable::sendPickupDrop(u8 objectId, u8 flag, const sNetVec4* first, const sNetVec4* second, u8 last)
{
    cNetPickupDropMessage msg;
    msg.mObjectId = objectId;
    msg.mBaseIndex = flag;
    psCopyVec4(&msg.mPosition, first);
    psCopyVec4(&msg.mVelocity, second);
    msg.mbAirDrop = last;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(static_cast<cNetPickupDropMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendPickupRemove(const void* unit)
{
    cNetPickupRemoveMessage msg;
    msg.mObjectId = pickupGetNetIndex(unit);
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send0(static_cast<cNetPickupRemoveMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendDestroyableKill(u16 value)
{
    cNetDestroyableKillMessage msg;
    msg.mIndex = value;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetDestroyableKillMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendMissionComplete(u8 a, u8 b, u16 c)
{
    cNetMissionCompleteMessage msg;
    msg.mPlayer = a;
    msg.mbWon = b;
    msg.mReasonForDefeat = c;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(0);
    knet->send1(static_cast<cNetMissionCompleteMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendSkirmishScore(int)
{
    cNetSkirmishScoreMessage msg;
    for (int i = 0; i < 7; i++) {
        msg.mScores[i] = gMissionData->mScores[(u32)i].mCur[3];
        msg.mKills[i][0] = gMissionData->mKills[(u32)i].mType[0].mCur[1];
        msg.mKills[i][1] = gMissionData->mKills[(u32)i].mType[1].mCur[1];
        msg.mKills[i][2] = gMissionData->mKills[(u32)i].mType[2].mCur[1];
        msg.mKills[i][3] = gMissionData->mKills[(u32)i].mType[3].mCur[1];
    }
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetSkirmishScoreMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendSkill(f32 a, f32 b)
{
    cNetSkillMessage msg;
    msg.mSkill = a;
    msg.mSkillUncertainty = b;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetSkillMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendSlotRequestForUnit(const cNetObject* source, cNetObject* target, u8 slot)
{
    sendSlotRequest(source, target->mNetId, slot, 1);
}

void cNetObjectTable::sendSlotRequestForCover(const cNetObject* source, cCoverObject* group, u8 slot)
{
    sendSlotRequest(source, group->mId, slot, 0);
}

void cNetObjectTable::sendSlotRequest(const cNetObject* source, u16 id, u8 slot, u8 on)
{
    cNetSlotRequestMessage msg;
    msg.mObjectId = source->mNetId;
    msg.mHolderId = id;
    msg.mSlot = slot;
    msg.mbHolderIsObject = on;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(2);
    knet->send1(static_cast<cNetSlotRequestMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendSlotOccupant(const cNetObject* source, u16 id, u8 slot, u8 on)
{
    cNetSlotOccupantMessage msg;
    msg.mObjectId = source->mNetId;
    msg.mHolderId = id;
    msg.mSlot = slot;
    msg.mbHolderIsObject = on;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetSlotOccupantMessageBase*>(&msg), mask);
}

void cNetObjectTable::sendSlotVacateForUnit(const cNetObject* source, cNetObject* target, u8 slot, u8 extra)
{
    sendSlotVacate(source, target->mNetId, slot, 1, extra);
}

void cNetObjectTable::sendSlotVacateForCover(const cNetObject* source, cCoverObject* group, u8 slot)
{
    sendSlotVacate(source, group->mId, slot, 0, 0);
}

void cNetObjectTable::sendSlotVacate(const cNetObject* source, u16 id, u8 slot, u8 on, u8 extra)
{
    cNetSlotVacateMessage msg;
    msg.mObjectId = source->mNetId;
    msg.mHolderId = id;
    msg.mSlot = slot;
    msg.mbHolderIsObject = on;
    msg.mbNotifyHolder = extra;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetSlotVacateMessageBase*>(&msg), mask);
}

int cNetObjectTable::sendThrowUnit(const cNetObject* object, const sNetVec3* position)
{
    cNetThrowUnitMessage msg;
    msg.mUnitId = object->mNetId;
    msg.mImpulseX = position->x;
    msg.mImpulseY = position->y;
    msg.mImpulseZ = position->z;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    int result = knet->send0(static_cast<cNetThrowUnitMessageBase*>(&msg), mask);
    static cProfileCounter zone("ThrowUnit");
    zone.addTime((f32)(mpKnet->mLastBits * mpKnet->mLastPeers) / 8.0f);   // scale from the KNET tick product to the zone time
    zone.mCount++;
    return result;
}

void cNetObjectTable::receive(int sender, const cNetThrowUnitMessage& msg)
{
    cNetObject* object = getObject(msg.mUnitId);
    if (object && object->mRemote && object->isKindOf(&cTroop::sClass)) {
        cNetTarget* target = unitGetActions(object)->mpTarget;
        if (target)
            target->requestJump(&msg.mImpulseX);
    }
}

void cNetObjectTable::receive(int sender, cNetUnitKilledMessage msg)
{
    cNetObject* object = getObject(msg.mVictimId);
    cNetObject* other = getObject(msg.mKillerId);
    if (!object)
        return;
    u8 counter = object->mSpawnCounter;
    u8 sequence = msg.mSequence;
    if (sequence == (u32)((counter + 1) & 0xF) || sequence == counter) {
        if (object->mRemote) {
            cObjectId id;
            id.mValue = object->mContainerId;
            cReflect* reflect = static_cast<cReflect*>(cReflectionManager::get().findObject(id));
            cNetObject* found = reflect ? static_cast<cNetObject*>(reflect) : 0;
            if (found) {
                cNetObject* slot = found->seatListRemoveUnitFromSeat(object->mSeatIndex);
                slot->mbKilledInSeat = 1;
            }
        }
        cDamagedMessage event(other, msg.mbAwardDeathScore);
        event.cDamagedMessage::send(&object->mQueue);
    }
}

// the accumulator of object's player
static inline cNetDamageBatchMessage& accumulatorOf(cNetObjectTable* table, cNetObject* object)
{
    cNetGame* session = gGame.mpSession;
    return table->mAccumulators[session->findPlayerByAid(objectGetArmyPlayerId(object))];
}

void cNetObjectTable::queueDamage(const cNetDamageMessage& msg)
{
    cNetObject* object = getObject(msg.mObjectId);
    if (object) {
        accumulatorOf(this, object).add(msg);
        mbDamageQueued = 1;
    }
}

void cNetObjectTable::receive(int sender, const cNetProjectileShotMessage& msg)
{
    cNetObject* object = getObject(msg.mObjectId);
    if (object)
        const_cast<cNetProjectileShotMessage&>(msg).cNetProjectileShotMessage::dispatch(&object->mQueue);
}

void cNetObjectTable::receive(int sender, const cNetScatterShotMessage& msg)
{
    cNetObject* object = getObject(msg.mObjectId);
    if (object)
        const_cast<cNetScatterShotMessage&>(msg).cNetScatterShotMessage::dispatch(&object->mQueue);
}

void cNetObjectTable::sendUnitSpawnEvent(cNetObject* object)
{
    cNetUnitSpawnMessage msg;
    msg.mUnitId = object->mNetId;
    msg.mKind = 0;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

void cNetObjectTable::sendUnitSpawnAt(cNetObject* object, const sNetVec4* position, cNetObject* target,
                                   u32 count, cNetObject** units)
{
    cNetUnitSpawnMessage msg;
    msg.mUnitId = object->mNetId;
    psCopyVec4(&msg.mBlock, position);
    if (target) {
        msg.mKind = 3;
        msg.mTargetId = target->mTypeSlot;
        msg.mCount = count;
        for (u32 i = 0; i < count; i++)
            msg.mUnitIds[i] = units[i]->mNetId;
    } else {
        msg.mKind = 1;
        msg.mTargetId = 0xFF;
    }
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

void cNetObjectTable::sendUnitSpawnInCarrier(cNetObject* object, cNetObject* other)
{
    cNetUnitSpawnMessage msg;
    msg.mUnitId = object->mNetId;
    msg.mKind = 2;
    msg.mTargetId = other->mNetId;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

void cNetObjectTable::receive(int sender, cNetUnitSpawnMessage msg)
{
    cNetObject* object = getObject(msg.mUnitId);
    sNetVec4 block(msg.mBlock); // never read
    if (!object)
        return;
    switch (msg.mKind) {
    case 0: {
        cSpawnMessage event;
        event.cSpawnMessage::dispatch(&object->mQueue);
        break;
    }
    case 1:
        unitSpawnAtSpot(object, &msg.mBlock, 0);
        break;
    case 2: {
        cNetObject* other = getObject(msg.mTargetId);
        if (other && other->isKindOf(&cUnitCarrier::sClass))
            unitSpawnInCarrier(object, other, 0);
        break;
    }
    case 3: {
        cNetTypeSlot* slot = getTypeSlot(msg.mTargetId);
        cNetObject* units[10];
        for (u32 i = 0; i < msg.mCount; i++) // count from the wire, not clamped: overruns units[] above 10
            units[i] = getObject(msg.mUnitIds[i]);
        if (slot) // the type slot is the installation (addTypeSlot is called from cStrategicInstallation); object and units stand for cUnit here
            reinterpret_cast<cStrategicInstallation*>(slot)->reviveUnit(reinterpret_cast<cUnit*>(object), reinterpret_cast<const sReviveSpot*>(&msg.mBlock), msg.mCount, reinterpret_cast<cUnit**>(units));
        break;
    }
    }
}

void cNetObjectTable::sendUnitRevive(cNetObject* object, const sNetVec4* block)
{
    cNetUnitReviveMessage msg;
    msg.mUnitId = object->mNetId;
    msg.mbHasSpot = block != 0;
    msg.mSequence = object->mSpawnCounter;
    if (block)
        psCopyVec4(&msg.mBlock, block);
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

// a const reference, as the overload
void cNetObjectTable::receive(int sender, const cNetUnitReviveMessage& msg)
{
    cNetObject* object = getObject(msg.mUnitId);
    if (object && msg.mSequence == (u32)((object->mSpawnCounter + 1) & 0xF)) {
        if (msg.mbHasSpot)
            unitReviveAtSpot(object, &msg.mBlock.x);
        else
            unitReviveAtSpot(object, 0);
    }
}

void cNetObjectTable::sendCarrierRevive(cNetObject* object, const sNetVec4* block, u32 count, cNetObject** units)
{
    cNetCarrierReviveMessage msg;
    msg.mCarrierId = object->mNetId;
    msg.mbHasSpot = block != 0;
    msg.mSequence = object->mSpawnCounter;
    if (block)
        psCopyVec4(&msg.mBlock, block);
    msg.mCount = count;
    for (u32 i = 0; i < count; i++)
        msg.mUnitIds[i] = units[i]->mNetId;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

// a const reference, as the overload
void cNetObjectTable::receive(int sender, const cNetCarrierReviveMessage& msg)
{
    cNetObject* object = getObject(msg.mCarrierId);
    if (!object)
        return;
    if (msg.mSequence != (u32)((object->mSpawnCounter + 1) & 0xF))
        return;
    if (!object->isKindOf(&cUnitCarrier::sClass))
        return;
    cNetObject* units[10];
    for (u32 i = 0; i < msg.mCount; i++) // count from the wire, not clamped: overruns units[] above 10
        units[i] = getObject(msg.mUnitIds[i]);
    if (msg.mbHasSpot) {
#if BUILD_VERSION >= BW2_EU   // EU: kept for a retry; carrierRevive clears it when it works
        unitSetRevivePending(reinterpret_cast<cUnit*>(object), reinterpret_cast<const sReviveSpot*>(&msg.mBlock), msg.mCount,
                             reinterpret_cast<cUnit**>(units));
#endif
        carrierRevive(reinterpret_cast<cUnitCarrier*>(object), reinterpret_cast<const sReviveSpot*>(&msg.mBlock), msg.mCount,
                      reinterpret_cast<cUnit**>(units));
    } else {
#if BUILD_VERSION >= BW2_EU
        unitSetRevivePending(reinterpret_cast<cUnit*>(object), 0, msg.mCount, reinterpret_cast<cUnit**>(units));
#endif
        carrierRevive(reinterpret_cast<cUnitCarrier*>(object), 0, msg.mCount, reinterpret_cast<cUnit**>(units));
    }
}

void cNetObjectTable::sendUnitDeactivate(cNetObject* source, u8 value)
{
    cNetUnitDeactivateMessage msg;
    msg.mUnitId = source->mNetId;
    msg.mbKeepOnMap = value;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

// the byte read before the event is built
void cNetObjectTable::receive(int sender, cNetUnitDeactivateMessage msg)
{
    cNetObject* object = getObject(msg.mUnitId);
    if (object) {
        u8 value = msg.mbKeepOnMap;
        cDespawnMessage event;
        event.mbKeepOnMap = value;
        event.cDespawnMessage::dispatch(&object->mQueue);
    }
}

void cNetObjectTable::sendInstallationArmy(cNetObject* source, u32 value)
{
    cNetInstallationArmyMessage msg;
    msg.mTypeSlotIndex = source->mTypeSlot;
    msg.mArmy = value;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send3(&msg, mask);
}

void cNetObjectTable::receive(int sender, cNetInstallationArmyMessage msg)
{
    cNetTypeSlot* slot = getTypeSlot(msg.mTypeSlotIndex);
    if (slot) {
        cStrategicInstallation* installation = reinterpret_cast<cStrategicInstallation*>(slot);   // the slot is the installation
        installationSetArmy(installation, msg.mArmy, 0);
        if (installation->mCapturePoint)
            installation->mCapturePoint->mHolderArmy = msg.mArmy;
    }
}

void cNetObjectTable::receive(int sender, cNetDamageBatchMessage& msg)
{
    msg.dispatchTo(this);
}

void* cNetObjectTable::getClassId()
{
    return &gNetObjectTableMsgClassId;
}

cNetObjectTable::~cNetObjectTable()
{
}

// The ten invoke thunks of the handlers:
