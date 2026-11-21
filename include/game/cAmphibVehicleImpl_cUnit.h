// cUnit's inline virtuals. Included by cAmphibVehicle.cpp only.
#ifndef GAME_CAMPHIBVEHICLEIMPL_CUNIT_H
#define GAME_CAMPHIBVEHICLEIMPL_CUNIT_H

inline void cUnit::updateFlightPhysics() {
}

inline bool cUnit::canDodge() {
    return 0;
}

inline cOrder* cUnit::createDodgeOrder(void*) {
    return 0;
}

#endif
