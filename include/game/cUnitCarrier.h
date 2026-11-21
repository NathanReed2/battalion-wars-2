// Reflected class.
#ifndef GAME_CUNITCARRIER_H
#define GAME_CUNITCARRIER_H

#include "game/cUnit.h"
#include "game/cSeatList.h"

class cUnit;
struct sReviveSpot;

struct sSeat;

class cUnitCarrierBase;
class cSeatBase;
class cTypeList;

// A unit that carries others in up to ten seats. The cSeatList virtuals it overrides are named after the calls the
// script bindings make.
class cUnitCarrier : public cUnit, public cSeatList {
public:
    cUnitCarrier();
    virtual ~cUnitCarrier();                                        // the ten seats, then ~cUnit
    // cUnit overrides
    virtual void queueVoice(int); virtual bool isRadioLineActive(); virtual cAttachedWeapon* getPrimaryWeapon(); virtual bool isTransferable(); virtual int takeAboard(cUnit*); virtual void onAddToWorld(); virtual void onRemoveFromWorld();
    REFLECT_DECLARE(cUnitCarrier)
    REFLECT_DECLARE_SUPER(cUnitCarrier)
    static cTypeList sBaseTypes;
    void addSeatWeapons();                                          // the seats' weapons into the unit's weapon table
    void removeSeatWeapons();
    cUnit* clearSeat(u8 index);                                     // empties the seat and the counts only: no onSeatVacated, the unit's container and action untouched
    void updateLocalPlayerSeat();                                   // mpPlayerPassenger, the first seated unit of the local player's army
    virtual cUnitCarrierBase* getCarrierBase() = 0;
    virtual void initSeats(cSeatBase** seatBases);
    virtual u32 getCount();                                        // mSeatCount
    virtual u32 getSeatCount();                                    // the free seats (GetNumSeatsFree)
    virtual u32 getPassengerCount();                               // mPassengerCount
    virtual bool hasPassengers();
    virtual bool isManned();                                          // the carrier has seats and passengers or automatic seats
    virtual bool hasNoPassengers();
    virtual bool isEmpty();
    virtual bool isFull();
    virtual sSeat* getSeat(u32 index);
    virtual bool isDriverSeatOccupied();
    virtual bool hasOccupiedGunSeat();
    virtual bool hasDriver();                                         // seat 0 exists and is taken
    virtual bool isSeatTaken(int seat);                                // whether the given seat is taken
    virtual sSeat* getRandomExitSeat();
    virtual bool putInSeat(u8 seat, cUnit* unit, void* seatData);   // PutUnitInVehicle
    virtual cUnit* removeUnitFromSeat(u8 index);
    virtual int findFreeSeat();
    virtual bool isSeatFree(int seat);                             // false when the seat is taken
    virtual int findFreeSeatForVehicle();
    virtual int findOccupiedSeat(int first);
    virtual int getVehicleSeatCount();                                           // mbVoiceOverPending
    virtual cObjectIdRef getSeatUnitId(int seat);
    virtual cUnit* getSeatUnit(int seat);
    virtual int findVehicleSeat();
    virtual int chooseSeatForUnit(cUnit* unit, int flag);                    // -1: no preference
    virtual void onOccupied();                                        // empty
    virtual void onEmptied();                                        // empty
    virtual int getBoardingSeat(cOrderUnit* unit);
    virtual void refreshSeats(cSeatBase** seatBases);                    // empty; called with the type data's seats when the burn timer ends
    virtual void updateSeatWeapons();
    virtual bool moveDriverToFreeSeat(cSeatBase** seatBases);
    virtual void onSeatTaken(sSeat*);                                  // empty; called with the seat a unit has taken
    virtual void onSeatVacated(sSeat* seat);                              // empty; called with the seat that was vacated
    virtual int seatPassengers(cUnit** passengers, cSeatBase** seatData);  // seats the passengers
    virtual bool getSeatMatrix(int seat, cMatrix4x4* matrix);      // the seat's matrix, false when it has none
    virtual cSeatBase* getSeatBase(int seat);
    virtual void unloadPassengers(int, int);
    virtual int isCatchingFire();
    virtual void releaseUnseatedPlayer();                                        // empty

  cSeatBase** mpSeatBases;        // the array initSeats stored; getSeatBase indexes it
  sSeat mSeatArray[10];           // flags, attachment, the unit, data
  u32 mSeatCount;                    // counted by initSeats
  u32 mPassengerCount;            // one per seated unit
  int mAutomaticSeatCount;                    // the automatic seats initSeats sets up
  f32 mBurnTimer;
  int mSurfaceVehicleCount;       // seated units that are surface vehicles
  int mVehicleSeatCount;                    // the seats meant for vehicles
  u32 mSeatCheckIndex;
  u8 mbPassengersSeated;
  u8 pad_5A9[3];
  cUnit* mpPlayerPassenger;                // the seated unit controlled by a local player
};

extern "C" {
cUnit* carrierGetSeatUnit(cUnitCarrier* carrier, int index);
int seatIsLocked(sSeat* seat);  // script_calls.h:514 (that header cannot be included here: strlen clash)
bool seatIsAutomatic(sSeat* seat);
bool seatIsActive(sSeat* seat);  // SEATFLAG_ACTIVE
bool seatIsForVehicle(sSeat* seat);  // SEATFLAG_VEHICLE
bool seatIsPhantom(sSeat* seat);
bool carrierRevive(cUnitCarrier* carrier, const sReviveSpot* spot, u32 count, cUnit** passengers);
void carrierPlacePassengers(cUnitCarrier* carrier, int fade, int alpha);
void unitCarrierUpdate(cUnitCarrier* carrier);
}

#endif
