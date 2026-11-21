// The messages of the disc-error screen for one language.
#ifndef GAME_SLANGUAGETEXT_H
#define GAME_SLANGUAGETEXT_H

#include "game/gtypes.h"

// Six messages per language (OK, error, insert disc, cover open, insert disc, unreadable); the Japanese ones are Shift-JIS.
struct sLanguageText {
  s32 mFontEncoding;                         // 0 ANSI, 1 Shift-JIS
  const char** mMessages;
};

#endif
