#ifndef GAME_CFXSTRINGREP_H
#define GAME_CFXSTRINGREP_H

#include "game/gtypes.h"

struct cFxStringRep {
  s16 mRefCount;        // adds a reference (lha / addi / sth); tests it
  s16 mKey;             // names are compared by it
  u16 mFlags;           // bit 0: kept for the whole run
  u16 pad_06;
  u16* mpChars;          // the word before the characters holds (length + 1) * 2
  cFxStringRep* mpNext;  // next rep of the hash bucket; itself when not in the table

    const u16* chars() const { return mpChars; }
};

#endif
