#ifndef GAME_EARMY_H
#define GAME_EARMY_H

// The reflected enum "eArmy" (cUnitBase::mArmy, cLevelSettings' player armies).
// Fields typed s32 hold these values.
enum eArmy {
    eNoArmy = -1,
    eWesternFrontier = 0,
    eXylvanian = 1,
    eTundranTerritories = 2,
    eSolarEmpire = 3,
    eUnderWorld = 4,
    eNeutral = 5,
    eAngloIsles = 6
};

#endif
