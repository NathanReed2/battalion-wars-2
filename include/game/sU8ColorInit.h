#ifndef GAME_SU8COLORINIT_H
#define GAME_SU8COLORINIT_H

#include "game/sU8Color.h"

// An sU8Color built from four bytes: the colour statics are set by a constructor in their static initialiser,
// not data. sU8Color itself has no constructor.
struct sU8ColorInit : public sU8Color {
    sU8ColorInit(u8 red, u8 green, u8 blue, u8 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
    }
};

// An sU8Color that starts as gProbeColour, copied byte by byte.
struct sU8ColorDefault : public sU8Color {
    sU8ColorDefault() {
        r = gProbeColour[0];
        g = gProbeColour[1];
        b = gProbeColour[2];
        a = gProbeColour[3];
    }
};

#endif
