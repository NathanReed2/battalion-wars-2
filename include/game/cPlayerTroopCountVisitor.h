// CountRemainingPlayerTroops' visitor: counts the player's characters still in play.
#ifndef GAME_CPLAYERTROOPCOUNTVISITOR_H
#define GAME_CPLAYERTROOPCOUNTVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/cReflect.h"

class cPlayerTroopCountVisitor : public cPoolVisitor {
public:
    cPlayerTroopCountVisitor(u32 player) : mCount(0), mPlayer(player) {}
    virtual void visit(void* part);

  s32 mCount;
  u32 mPlayer;
};

#endif
