#ifndef GAME_SU8COLORALIGNED_H
#define GAME_SU8COLORALIGNED_H

#include "game/sU8Color.h"

// An sU8Color that is copied as one word (sU8Color itself is copied byte by byte).
struct sU8ColorAligned : public sU8Color {
    sU8ColorAligned() {}
    sU8ColorAligned(u8 red, u8 green, u8 blue, u8 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
    }
    sU8ColorAligned& operator=(const sU8Color& colour) {
        sU8Color::operator=(colour);
        return *this;
    }
} __attribute__((aligned(4)));

#endif
