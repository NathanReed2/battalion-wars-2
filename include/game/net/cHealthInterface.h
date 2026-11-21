// What cOrderUnit::getMaterial gives out: an object with a plain vtable. Callers call its
// fifth virtual with 0 and its seventh for a float.
#ifndef GAME_NET_CHEALTHINTERFACE_H
#define GAME_NET_CHEALTHINTERFACE_H

#include "game/gtypes.h"

class cHealthInterface {
public:
    virtual void getMaterial();
    virtual void getHealthPercent();
    virtual void setHealthPercent(int);
    virtual void getMaxHealth();
    virtual f32 getHealth();                    // tested against 0
};

#endif
