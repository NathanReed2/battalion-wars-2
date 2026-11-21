#ifndef GAME_STEXTLINE_H
#define GAME_STEXTLINE_H

#include "game/gtypes.h"

// One laid-out line of text (8 of them, ended by an empty line;
// hudDrawTextLinesCentred draws each with textDrawAligned)
struct sTextLine {
  wchar_t mText[0x60];
};

#endif
