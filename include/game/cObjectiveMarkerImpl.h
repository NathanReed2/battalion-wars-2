// Functions included by cObjectiveMarker.cpp: cUnitCarrier's isManned, getCount and getPassengerCount
// and cWorldObject's getDrawKey.
#ifndef GAME_COBJECTIVEMARKERIMPL_H
#define GAME_COBJECTIVEMARKERIMPL_H

bool cUnitCarrier::isManned() {
    bool result = false;
    if (getCount()) {
        if (getPassengerCount() || mAutomaticSeatCount) {
            result = true;
        }
    }
    return result;
}

u32 cUnitCarrier::getCount() {
    return mSeatCount;
}

u32 cUnitCarrier::getPassengerCount() {
    return mPassengerCount;
}

int cWorldObject::getDrawKey() {
    return 0x10000000;
}

#endif
