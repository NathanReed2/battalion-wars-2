// The page source of a player's army; built on the
// stack from the controller's army and passed on.
#ifndef GAME_CARMYPAGESOURCE_H
#define GAME_CARMYPAGESOURCE_H

#include "game/cPageSource.h"

class cArmyPageSource : public cPageSource {
public:
    cArmyPageSource(int army) : mArmy(army) {}
    virtual ~cArmyPageSource() {}
    virtual void prepare();
    virtual int accepts(cPageItem* item);
    virtual int isInOrder(cPageItem*, cPageItem*);  // (returns 1)

  int mArmy;
};

#endif
