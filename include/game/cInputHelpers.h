// The functions of cInputHelpers.cpp that other files call.
#ifndef GAME_CINPUTHELPERS_H
#define GAME_CINPUTHELPERS_H

#include "game/gtypes.h"

struct sChecksum;

struct sAngleFollower;
struct sAngleHistory;

extern "C" {
void angleFollowerUpdate(sAngleFollower* self, f32 target, f32 current);
void angleHistoryFill(sAngleHistory* self, f32 value);  // cInputHelpers
void checksumUpdate(sChecksum* self, const char* data, u32 size);
void angleHistoryBlendToNewest(sAngleHistory* self, f32 weight);  // (cInputHelpers)
void angleHistoryPush(sAngleHistory* self, f32 angle);  // (cInputHelpers)
f32 angleHistoryGetOldest(sAngleHistory* self);
void angleHistoryInit(sAngleHistory* self, int count, f32 value);
sChecksum* checksumInitFromData(sChecksum* self, const void* data, u32 size);
}

#endif
