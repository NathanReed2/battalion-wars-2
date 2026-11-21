#ifndef GAME_CEFFECTHANDLE_H
#define GAME_CEFFECTHANDLE_H

#include "game/cHandleBase.h"

class cEffectHandle : public cHandleBase {
public:
    cEffectHandle() {}
#ifndef CDAMAGEABLEBASE_LATE_COPIES
    ~cEffectHandle() {}
#else
    inline ~cEffectHandle();
#endif
};

#endif
