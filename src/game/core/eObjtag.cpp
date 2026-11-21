// Object tags: three per-tag flag tables, a table of 166 colours copied from the
// game's colour globals and the "eObjtag" enum type (TAG_UNTAGGED, the bone tags) built by the static initialiser.
#include "game/cEnumDescriptor.h"
#include "game/sU8Color.h"

extern u8 kColourByteBlack[4];
extern u8 kColourByteTranslucentGrey[4];
extern u8 kColourByteGreen[4];
extern u8 kColourByteBlue[4];
extern u8 kColourByteYellow[4];
extern u8 kColourByteMagenta[4];
extern u8 kColourByteCyan[4];

// three flags per tag value (0 .. 167)
u8 gObjtagCoverFlags[0xA8] = {
    1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0,
    0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

u8 gObjtagCollideFlags[0xA8] = {
    0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0,
    0, 0, 0, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};

u8 gObjtagExplodeFlags[0xA8] = {
    1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0,
    0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};

extern "C" {

// the first table's flag of a tag; 1 out of range (the check lets 168 through, one past the table)
u8 objtagCoverFlag(int tag) {
    if (tag < 0 || (u32)tag > 0xA8) {
        return 1;
    }
    return gObjtagCoverFlags[tag];
}

u8 objtagCollideFlag(int tag) {
    if (tag < 0 || (u32)tag > 0xA8) {
        return 1;
    }
    return gObjtagCollideFlags[tag];
}

u8 objtagExplodeFlag(int tag) {
    if (tag < 0 || (u32)tag > 0xA8) {
        return 1;
    }
    return gObjtagExplodeFlags[tag];
}

}

// --- static initialiser ---
#define COLOUR(c) {c[0], c[1], c[2], c[3]}

sU8Color gObjtagColours[166] = {
    COLOUR(kColourByteBlack), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta),
    COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta),
    COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteMagenta), COLOUR(kColourByteMagenta), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow),
    COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow),
    COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow),
    COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow),
    COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlue),
    COLOUR(kColourByteBlue), COLOUR(kColourByteBlue), COLOUR(kColourByteBlue), COLOUR(kColourByteBlue),
    COLOUR(kColourByteBlue), COLOUR(kColourByteBlue), COLOUR(kColourByteBlue), COLOUR(kColourByteTranslucentGrey),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack),
    COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteBlack), COLOUR(kColourByteCyan),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan),
    COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteTranslucentGrey), COLOUR(kColourByteYellow), COLOUR(kColourByteYellow),
    COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(kColourByteCyan), COLOUR(gProbeColour),
    COLOUR(kColourByteGreen), COLOUR(kColourByteGreen), COLOUR(kColourByteGreen), COLOUR(kColourByteGreen),
    COLOUR(kColourByteGreen), COLOUR(kColourByteGreen), COLOUR(kColourByteGreen), COLOUR(kColourByteGreen),
    COLOUR(kColourByteGreen), COLOUR(kColourByteGreen),
};

#include "game/eObjtagImpl.h"

static cEnumDescriptor sObjtag("eObjtag",
    cEnumValue("TAG_UNTAGGED", 0) | cEnumValue("TAG_BONE_L_FOOT", 0x23) | cEnumValue("TAG_BONE_R_FOOT", 0x24)
    | cEnumValue("TAG_BONE_HEAD", 0x21) | cEnumValue("TAG_BONE_HELMET", 0x22) | cEnumValue("TAG_BONE_L_HAND", 0x25)
    | cEnumValue("TAG_BONE_R_HAND", 0x26) | cEnumValue("TAG_BONE_JAW", 0x9B));
