// Message class. cCharacter::onUpdate
// builds it on the stack; the troop behaviours and cPlayerRollOrder handle it.
#ifndef GAME_CSTEEPSLOPEMESSAGE_H
#define GAME_CSTEEPSLOPEMESSAGE_H

#include "game/gtypes.h"

class cSteepSlopeMessage {
public:
    virtual void send(void* queue);
};

#endif
