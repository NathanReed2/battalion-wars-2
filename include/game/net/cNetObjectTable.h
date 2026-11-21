// Table of the networked game objects, indexed by their one-byte net id; also the KNET message
// bookkeeping: last-seen time per message type and object, and the types' id counter.
#ifndef GAME_CNETOBJECTTABLE_H
#define GAME_CNETOBJECTTABLE_H

#include "game/gtypes.h"
#include "game/net/cNetTypeSlot.h"
#include "game/net/cMsgTarget.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/sNetVec3.h"
#include "game/net/sNetVec4.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cNetDamageBatchMessage.h"

#include "game/net/sNetTime.h"
#include "game/net/cNetRelayHandler.h"
class cNetObject;
class cNetThrowUnitMessage;
class cNetPathingMessage;
class cCoverObject;
class cNetInstallationArmyMessage;
class cNetDamageMessage;
class cNetLocalControlGrantMessage;
class cNetLocalControlRequestMessage;
class cNetUnitReviveMessage;
class cNetUnitDeactivateMessage;
class cNetMessageDispatcher;

class cNetObjectTable : public cMsgTarget {
public:
    cNetObjectTable(cNetMessageDispatcher* knet);
    virtual ~cNetObjectTable();
    virtual void* getClassId();                     // &gNetObjectTableMsgClassId
    void update(const sNetTime& now);               // destroys objects, sends the accumulators once a second
    cNetObject* getObject(u8 id) const;             // null for 0xFF
    cNetTypeSlot* getTypeSlot(u8 index) const;
    u32 addObject(cNetObject* object);              // new id, 0xFF when full
    u32 addTypeSlot(cNetTypeSlot* slot);                    // new index, 0xFF when full
    void clearObjects();
    void clearTypeSlots();
    void clearLastTimes();
    void clearAccumulators();
    void reset();
    void sendPickupDrop(u8 objectId, u8 flag, const sNetVec4* first, const sNetVec4* second, u8 last);
    int sendThrowUnit(const cNetObject* object, const sNetVec3* position);                                   // also counts the use in a profiler zone
    void sendPickupRemove(const void* unit);                                              // unit id of the unit object
    void sendDestroyableKill(u16 value);
    void sendMissionComplete(u8 a, u8 b, u16 c);                                             // packet mode 0
    void sendSkirmishScore(int);                                                           // the world arrays, filled on the other side
    void sendSkill(f32 a, f32 b);
    void sendSlotRequestForUnit(const cNetObject* source, cNetObject* target, u8 slot);
    void sendSlotRequestForCover(const cNetObject* source, cCoverObject* group, u8 slot);
    void sendSlotRequest(const cNetObject* source, u16 id, u8 slot, u8 on);
    void sendSlotOccupant(const cNetObject* source, u16 id, u8 slot, u8 on);
    void sendSlotVacateForUnit(const cNetObject* source, cNetObject* target, u8 slot, u8 extra);
    void sendSlotVacateForCover(const cNetObject* source, cCoverObject* group, u8 slot);
    void sendSlotVacate(const cNetObject* source, u16 id, u8 slot, u8 on, u8 extra);
    bool relayMotion(cNetMotionMessage& msg);       // the relay handlers send the message on
    static cMsgHandler* relayMotionHandler(cNetRelayHandler<cNetMotionMessage>& handler) { return &handler; }
    bool relayAirVehicleMotion(cNetAirVehicleMotionMessage& msg);
    static cMsgHandler* relayAirVehicleMotionHandler(cNetRelayHandler<cNetAirVehicleMotionMessage>& handler) { return &handler; }
    bool relayPathing(cNetPathingMessage& msg);       // also counts the use in a profiler zone
    static cMsgHandler* relayPathingHandler(cNetRelayHandler<cNetPathingMessage>& handler) { return &handler; }
    bool relayCharacterState(cNetCharacterStateMessage& msg);
    static cMsgHandler* relayCharacterStateHandler(cNetRelayHandler<cNetCharacterStateMessage>& handler) { return &handler; }
    bool relayGroundVehicleState(cNetGroundVehicleStateMessage& msg);
    static cMsgHandler* relayGroundVehicleStateHandler(cNetRelayHandler<cNetGroundVehicleStateMessage>& handler) { return &handler; }
    bool relayWaterVehicleState(cNetWaterVehicleStateMessage& msg);
    static cMsgHandler* relayWaterVehicleStateHandler(cNetRelayHandler<cNetWaterVehicleStateMessage>& handler) { return &handler; }
    bool relayAirVehicleState(cNetAirVehicleStateMessage& msg);
    static cMsgHandler* relayAirVehicleStateHandler(cNetRelayHandler<cNetAirVehicleStateMessage>& handler) { return &handler; }
    bool relayBuildingState(cNetBuildingStateMessage& msg);
    static cMsgHandler* relayBuildingStateHandler(cNetRelayHandler<cNetBuildingStateMessage>& handler) { return &handler; }
    bool relayProjectileShot(cNetProjectileShotMessage& msg);
    static cMsgHandler* relayProjectileShotHandler(cNetRelayHandler<cNetProjectileShotMessage>& handler) { return &handler; }
    bool relayScatterShot(cNetScatterShotMessage& msg);
    static cMsgHandler* relayScatterShotHandler(cNetRelayHandler<cNetScatterShotMessage>& handler) { return &handler; }
    void queueDamage(const cNetDamageMessage& msg);          // adds to the accumulator of the object's player
    void sendUnitSpawnEvent(cNetObject* object);
    void sendUnitSpawnAt(cNetObject* object, const sNetVec4* position, cNetObject* target,
                         u32 count, cNetObject** units);                                                  // command 3, or 1 without a target
    void sendUnitSpawnInCarrier(cNetObject* object, cNetObject* other);
    void sendUnitRevive(cNetObject* object, const sNetVec4* block);
    void sendCarrierRevive(cNetObject* object, const sNetVec4* block, u32 count, cNetObject** units);
    void sendUnitKilled(cNetObject* source, cNetObject* target, int flag);
    void sendKillBonus(const cNetObject* source, const cNetObject* target);
    void sendLocalControlRequest(cNetObject* source);
    void sendLocalControlGrant(cNetObject* source);
    void receive(int sender, cNetDamageBatchMessage& msg);
    void sendUnitDeactivate(cNetObject* source, u8 value);
    void sendInstallationArmy(cNetObject* source, u32 value);
    void receive(int sender, cNetUnitKilledMessage msg);
    void receive(int sender, const cNetProjectileShotMessage& msg);     // dispatches msg to its object
    void receive(int sender, const cNetScatterShotMessage& msg);     // dispatches msg to its object
    void receive(int sender, cNetKillBonusMessage msg);
    void receive(int sender, const cNetThrowUnitMessage& msg);
    void receive(int sender, cNetUnitSpawnMessage msg);
    void receive(int sender, const cNetCarrierReviveMessage& msg);
    void receive(int sender, cNetLocalControlRequestMessage msg);
    void receive(int sender, cNetLocalControlGrantMessage msg);
    void receive(int sender, const cNetUnitReviveMessage& msg);
    void receive(int sender, cNetUnitDeactivateMessage msg);
    void receive(int sender, cNetInstallationArmyMessage msg);

  cNetObject* mObjects[255];         // 255 ids (0xFF = none)
  u32 mObjectCount;
  cNetTypeSlot* mTypeSlots[16];
  u32 mTypeSlotCount;
  cNetMessageDispatcher* mpKnet;                 // handed to the packet writer
  u32 mLastTime[16][255];            // per message type and object
  u32 mNextTypeId;
  u8 mbDamageQueued;                       // cleared by clearAccumulators
  cNetDamageBatchMessage mAccumulators[4];
  s32 mLastSendTime;                 // time of the last accumulator send
};

#endif
