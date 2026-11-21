// The functions of homeButton.cpp that other files call.
#ifndef GAME_HOMEBUTTON_H
#define GAME_HOMEBUTTON_H

#include "game/gtypes.h"

struct sVec2;

extern "C" {
u8 homeButtonCalcIconAlpha();
void homeButtonClearControllers();
void homeButtonCreateIconSprite(const char* name, sVec2* position, sVec2* size);
void homeButtonLoadFiles();
void homeButtonLoadSoundBank();
void homeButtonResumeGame();
void homeButtonSuspendGame();
void* gameFileLoadWhole(const char* directory, const char* name, u32* sizeOut);
void homeButtonOnPress();
void homeButtonSetControllerSample(int index, u32 value);
void homeButtonDrawIcon();
void homeButtonDraw(int fadeIn);
void homeButtonCreate();
void homeButtonLoadIconTexture();
void homeButtonUpdate();
}

#endif
