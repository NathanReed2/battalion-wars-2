// The seats of a unit carrier: the secondary base of cUnitCarrier.
// Every virtual is overridden by the carrier.
#ifndef GAME_CSEATLIST_H
#define GAME_CSEATLIST_H

#include "game/cMatrix4x4.h"
#include "game/cObjectIdRef.h"

class cUnit;
class cOrderUnit;
class cSeatBase;
struct sSeat;

class cSeatList {
public:
    virtual void initSeats(cSeatBase** seatBases);              // stores the array and sets up the seats from it
    virtual u32 getCount();
    virtual u32 getSeatCount();                                 // the seats that are neither flag 26 nor flag 25 (GetNumSeatsFree)
    virtual int getVehicleSeatCount();
    virtual u32 getPassengerCount();
    virtual bool isManned();                                       // getCount() and (getPassengerCount() or mAutomaticSeatCount)
    virtual bool hasPassengers();                                       // getCount() and getPassengerCount()
    virtual bool isEmpty();                                       // getCount(), no passengers, mAutomaticSeatCount clear
    virtual bool hasNoPassengers();                                       // getCount() and no passengers
    virtual bool isFull();                                       // getPassengerCount() >= getSeatCount() (unsigned)
    virtual bool isDriverSeatOccupied();                                      // getSeat(0) holds a unit or is flag 26 / 25
    virtual bool hasOccupiedGunSeat();                                      // a seat from 1 on has data and is held
    virtual bool hasDriver();                                      // as isDriverSeatOccupied
    virtual bool isTransferable();                                     // isManned
    virtual sSeat* getSeat(u32 index);                          // null from index 10
    virtual sSeat* getRandomExitSeat();                                    // a random seat among the valid ones without flag 23
    virtual bool putInSeat(u8 seat, cUnit* unit, void* seatData);   // 1 when the seat was valid and empty
    virtual cUnit* removeUnitFromSeat(u8 index);                            // takes the unit out of the seat (mpUnit = 0, passengers - 1) and returns it
    virtual int findFreeSeat();                                       // the first seat that is free, -1 for none (only while the passengers are fewer than getCount)
    virtual int findFreeSeatForVehicle();                                       // findFreeSeat while the vehicles aboard are fewer than getVehicleSeatCount, else -1
    virtual int findOccupiedSeat(int first);                              // the first seat from `first` that holds a unit, -1 for none
    virtual int getBoardingSeat(cOrderUnit* unit);                        // gives the unit's seat index
    virtual void refreshSeats(cSeatBase** seatBases);                 // empty
    virtual void updateSeatWeapons();                                      // seats 1-9 that have data
    virtual bool moveDriverToFreeSeat(cSeatBase** seatBases);                 // moves the unit of seat 0 into the first free seat
    virtual int takeAboard(cUnit* unit);
    virtual int seatPassengers(cUnit** passengers, cSeatBase** seatData);    // the passenger array and the type data's seats
    virtual cObjectIdRef getSeatUnitId(int seat);                      // the id of the unit in the seat, gNoObject for none
    virtual cUnit* getSeatUnit(int seat);                            // the unit in the seat, 0 for none
    virtual cSeatBase* getSeatBase(int seat);                   // the entry of the array
    virtual int findVehicleSeat();                                       // the first seat for a vehicle (seatIsForVehicle), -1 for none
    virtual bool getSeatMatrix(int seat, cMatrix4x4* matrix);   // the seat's matrix, false when it has none
    virtual void unloadPassengers(int, int);                              // two flags; sends the unit's net event
    virtual bool isSeatFree(int seat);                          // the seat exists, holds no unit and is neither flag 26 nor 25
};

#endif
