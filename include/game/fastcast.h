// The SDK's OSInitFastCast (include/revolution/OS/OSFastCast.h) as the game's build expands it: inline at the call.
// GQR2..GQR5 are set to the u8, u16, s8 and s16 conversions.
// OSSetGQR6 / OSSetGQR7 are the same header's inlines (type 4 = u8,
// scales 8 and -8).
#ifndef GAME_FASTCAST_H
#define GAME_FASTCAST_H

#include "game/gtypes.h"

// The SDK's revolution/OS/OSFastCast.h has these as static functions; the game's build has them inline (game/gtypes.h
// defines the SDK header's include guard, so the SDK copy is never seen).

inline void OSInitFastCast() {
    asm {
        li r3, 4
        oris r3, r3, 4
        mtspr 0x392, r3

        li r3, 5
        oris r3, r3, 5
        mtspr 0x393, r3

        li r3, 6
        oris r3, r3, 6
        mtspr 0x394, r3

        li r3, 7
        oris r3, r3, 7
        mtspr 0x395, r3
    }
}

#define OS_GQR_TYPE_U8 4
#define OS_GQR_TYPE_U16 5
#define OS_GQR_TYPE_S8 6
#define OS_GQR_TYPE_S16 7

// OSSetGQR6's form for GQR5 (no SDK function)
inline void OSSetGQR5(register u32 type, register u32 scale) {
    register u32 val = ((scale << 8 | type) << 16) | ((scale << 8) | type);

    asm {
        mtspr 0x395, val
    }
}

inline void OSSetGQR6(register u32 type, register u32 scale) {
    register u32 val = ((scale << 8 | type) << 16) | ((scale << 8) | type);

    asm {
        mtspr 0x396, val
    }
}

inline void OSSetGQR7(register u32 type, register u32 scale) {
    register u32 val = ((scale << 8 | type) << 16) | ((scale << 8) | type);

    asm {
        mtspr 0x397, val
    }
}

#endif
