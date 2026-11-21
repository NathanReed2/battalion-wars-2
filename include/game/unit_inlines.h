// Accessors expanded in every caller.
#ifndef GAME_UNIT_INLINES_H
#define GAME_UNIT_INLINES_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cPlayerController.h"

// the input of the controller at index (the float of the axis, 0 while its flag byte is set)
static inline f32 inputOf(const cPlayerController* controller, int index) {
    return controller->mAxisDisabled[index] ? 0.0f : controller->mAxes[index].mValue;
}

// the unit message queue
static inline cMsgQueue* queueOf(cOrderUnit* unit) {
    return reinterpret_cast<cMsgQueue*>(unit->mMessages);
}

#endif
