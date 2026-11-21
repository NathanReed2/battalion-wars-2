// Included once by eObjtag.cpp, before its statics.
#ifndef GAME_EOBJTAGIMPL_H
#define GAME_EOBJTAGIMPL_H

#include "game/cEnumDescriptor.h"

// Destroys an enum descriptor; nothing calls it.
void objtagDestroyEnumDescriptor(cEnumDescriptor* descriptor) {
    descriptor->~cEnumDescriptor();
}

#endif
