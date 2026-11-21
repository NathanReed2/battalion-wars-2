// The cUnit state helpers; the one place that declares them.
#ifndef GAME_UNIT_STATE_CALLS_H
#define GAME_UNIT_STATE_CALLS_H

class cUnit;

extern "C" {
void onLevelStart__5cUnitFv(cUnit* unit);                                  // cUnit::onLevelStart's body
void unitReleaseShadow(cUnit* unit);
void onKilled__5cUnitFP5cUnitii(cUnit* unit, cUnit* a, int b, int c);
}

#endif
