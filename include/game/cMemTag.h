#ifndef GAME_CMEMTAG_H
#define GAME_CMEMTAG_H

#include "game/gtypes.h"

// Memory tag handed to operator new.
struct cMemTag {
    cMemTag() {}
    cMemTag(u32 value) : mValue(value) {}

  u32 mValue;
};
void* operator new(unsigned long size, const cMemTag& tag, int pool);
void* operator new[](unsigned long, const cMemTag&, int);

extern cMemTag gReflectedTag;

extern cMemTag gLevelTag;  // memory tag of the sprite basetypes

#endif
