// Reflected class; abstract (no factory). The vehicles that carry units; five virtuals answer 1.0f.
#ifndef GAME_CVEHICLE_H
#define GAME_CVEHICLE_H

#include "game/cUnitCarrier.h"

class cTypeList;

class cVehicle : public cUnitCarrier {
public:
    REFLECT_DECLARE(cVehicle)
    REFLECT_DECLARE_SUPER(cVehicle)

    cVehicle();
    virtual ~cVehicle()
#ifndef CAIRVEHICLE_COPIES_LATE
    {}
#else
    ;
#endif
    static cTypeList sBaseTypes;

    // Overrides shared by the vehicles: two answer the seat list (null-checked upcast), two are empty.
    virtual cSeatList* getSeats();
    virtual cSeatList* getVehicleSeats();
    virtual void onSeatTaken(sSeat*);
    virtual void onSeatVacated(sSeat* seat);

    virtual f32 getBrakingLevel() { return 1.0f; }
    virtual f32 getHeadlightLevel() { return 1.0f; }
    virtual f32 getThrottleLevel() { return 1.0f; }
    virtual f32 getSpeedLevel() { return 1.0f; }
    virtual f32 getDirtLevel() { return 1.0f; }

    void setLightFlags(u32 flags);                                  // TurnUnitLightsOn passes 7
    void clearLightFlags(u32 flags);

  u32 mLightFlags;                                    // the constructor clears it
};

extern "C" cVehicle* __dt__8cVehicleFv(cVehicle* self, int deleteFlag);    // the destructor with the delete flag

#endif
