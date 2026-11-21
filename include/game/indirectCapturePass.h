// The functions of indirectCapturePass.cpp that other files call.
#ifndef GAME_INDIRECTCAPTUREPASS_H
#define GAME_INDIRECTCAPTUREPASS_H

#include "game/gtypes.h"

extern "C" {
void renderBeginIndirectCapturePass();
void renderEndIndirectCapturePass();
}

#endif
