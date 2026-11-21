// The model-node tag table and its lookup.
#include "types.h"
#include "game/net/libc.h"

// MSL's locale as far as toupper reads it
struct sCtypeCompartment {
  u8 pad_00[0xC];
  const u8* upper_map_ptr;
};
struct sLocale {
  u8 pad_00[0x38];
  const sCtypeCompartment* ctype_cmpt_ptr;
};
extern sLocale _current_locale;

extern "C" {
int strnicmp(const char* a, const char* b, int length);
char* strstr(const char* haystack, const char* needle);
int printf(const char* format, ...);
}

// A model-node tag: the names are upper-cased in place at the first lookup.
struct sTagName {
  u8 mFlags;
  u8 pad_01;
  s16 mId;                              // 10000 for the entries not used yet
  char* mName;
};

// The unit's data.
extern char gTagNameStorage[0x7D0];
struct sTagPool {
    char* mNext;                                // where tagFindIdByName puts the next name it adds
    u32 mUsedBytes;
};
sTagPool gTagNamePool = {gTagNameStorage, 0};
char gTagNameStorage[0x7D0] __attribute__((aligned(32)));                       // the names tagFindIdByName adds
u8 sTagTableReady;                                // tagFindIdByName has made the table ready

static inline int toUpper(int c) {
    return (c < 0 || c >= 0x100) ? c : (int)_current_locale.ctype_cmpt_ptr->upper_map_ptr[c];
}

// the known tags: their names are string literals; the
// entries after the end are filled with the BONE_ tags at run time
sTagName gTagNames[0x2BC] = {
    {0, 0, 0, "UNTAGGED"},
    {0, 0, 1, "NODRAW"},
    {0, 0, 2, "NOCOLLISION"},
    {0, 0, 3, "NOEXPLODE"},
    {0, 0, 4, "RADAR"},
    {0, 0, 5, "SCOPE"},
    {0, 0, 10, "SEAT_A"},
    {0, 0, 11, "SEAT_B"},
    {0, 0, 12, "SEAT_C"},
    {0, 0, 13, "SEAT_D"},
    {0, 0, 14, "SEAT_E"},
    {0, 0, 15, "SEAT_F"},
    {0, 0, 16, "SEAT_G"},
    {0, 0, 17, "SEAT_H"},
    {0, 0, 18, "SEAT_I"},
    {0, 0, 19, "SEAT_J"},
    {0, 0, 20, "TURRET"},
    {0, 0, 21, "BARREL"},
    {0, 0, 22, "MUZZLEFLASH"},
    {0, 0, 23, "OCCUPANT"},
    {0, 0, 24, "ATTACHPOINT_L"},
    {0, 0, 25, "ATTACHPOINT_M"},
    {0, 0, 26, "ATTACHPOINT_S"},
    {0, 0, 27, "MAIN_ROTOR_SLOW"},
    {0, 0, 28, "MAIN_ROTOR_FAST"},
    {0, 0, 29, "TAIL_ROTOR_SLOW"},
    {0, 0, 30, "TAIL_ROTOR_FAST"},
    {0, 0, 31, "PHYSICS_COLLIDE"},
    {0, 0, 32, "SHADOWVOLUME"},
    {0, 0, 33, "BONE_HEAD"},
    {0, 0, 34, "BONE_HELMET"},
    {0, 0, 35, "BONE_L_FOOT"},
    {0, 0, 36, "BONE_R_FOOT"},
    {0, 0, 37, "BONE_L_HAND"},
    {0, 0, 38, "BONE_R_HAND"},
    {0, 0, 39, "BONE_1_SPINE"},
    {0, 0, 40, "BONE_2_SPINE"},
    {0, 0, 41, "BONE_BCK_MISC"},
    {0, 0, 42, "BONE_CENTRE"},
    {0, 0, 43, "BONE_CNTR_NODE"},
    {0, 0, 44, "BONE_HIP_TILT"},
    {0, 0, 45, "BONE_L_CLAV"},
    {0, 0, 46, "BONE_L_FINGER"},
    {0, 0, 47, "BONE_L_FORARM"},
    {0, 0, 48, "BONE_L_SHIN"},
    {0, 0, 49, "BONE_L_THIGH"},
    {0, 0, 50, "BONE_L_TOE"},
    {0, 0, 51, "BONE_L_UPARM"},
    {0, 0, 52, "BONE_L_UPARM1"},
    {0, 0, 53, "BONE_NECK"},
    {0, 0, 54, "BONE_R_CLAV"},
    {0, 0, 55, "BONE_R_FINGER"},
    {0, 0, 56, "BONE_R_FORARM"},
    {0, 0, 57, "BONE_R_SHIN"},
    {0, 0, 58, "BONE_R_THIGH"},
    {0, 0, 59, "BONE_R_TOE"},
    {0, 0, 60, "BONE_R_UPARM"},
    {0, 0, 61, "BONE_R_UPARM1"},
    {0, 0, 62, "EFFECT_A"},
    {0, 0, 63, "EFFECT_B"},
    {0, 0, 64, "EFFECT_C"},
    {0, 0, 65, "EFFECT_D"},
    {0, 0, 66, "EFFECT_E"},
    {0, 0, 67, "EFFECT_F"},
    {0, 0, 68, "EFFECT_G"},
    {0, 0, 69, "EFFECT_H"},
    {0, 0, 70, "EFFECT_I"},
    {0, 0, 71, "EFFECT_J"},
    {0, 0, 72, "EFFECT_K"},
    {0, 0, 73, "EFFECT_L"},
    {0, 0, 74, "EFFECT_M"},
    {0, 0, 75, "EFFECT_N"},
    {0, 0, 76, "EFFECT_O"},
    {0, 0, 77, "EFFECT_P"},
    {0, 0, 78, "EFFECT_Q"},
    {0, 0, 79, "EFFECT_R"},
    {0, 0, 80, "EFFECT_S"},
    {0, 0, 81, "EFFECT_T"},
    {0, 0, 82, "UPPERTRACK3_A"},
    {0, 0, 83, "UPPERTRACK8_A"},
    {0, 0, 84, "UPPERTRACK13_A"},
    {0, 0, 85, "LOWERTRACK8_A"},
    {0, 0, 86, "LOWERTRACK11_A"},
    {0, 0, 87, "LOWERTRACK13_A"},
    {0, 0, 88, "LOWERTRACK8_B"},
    {0, 0, 89, "LOWERTRACK11_B"},
    {0, 0, 90, "LOWERTRACK13_B"},
    {0, 0, 91, "LOWERTRACK8_C"},
    {0, 0, 92, "LOWERTRACK11_C"},
    {0, 0, 93, "LOWERTRACK13_C"},
    {0, 0, 94, "LOWERTRACK8_D"},
    {0, 0, 95, "LOWERTRACK11_D"},
    {0, 0, 96, "LOWERTRACK13_D"},
    {0, 0, 97, "L_WHEEL_A"},
    {0, 0, 98, "L_WHEEL_A_S"},
    {0, 0, 99, "L_WHEEL_B"},
    {0, 0, 100, "L_WHEEL_C"},
    {0, 0, 101, "L_WHEEL_D"},
    {0, 0, 102, "L_WHEEL_E"},
    {0, 0, 103, "L_WHEEL_F"},
    {0, 0, 104, "R_WHEEL_A"},
    {0, 0, 105, "R_WHEEL_A_S"},
    {0, 0, 106, "R_WHEEL_B"},
    {0, 0, 107, "R_WHEEL_C"},
    {0, 0, 108, "R_WHEEL_D"},
    {0, 0, 109, "R_WHEEL_E"},
    {0, 0, 110, "R_WHEEL_F"},
    {0, 0, 111, "L_INTERP_AB"},
    {0, 0, 112, "L_INTERP_BC"},
    {0, 0, 113, "L_INTERP_CD"},
    {0, 0, 114, "L_INTERP_DE"},
    {0, 0, 115, "L_INTERP_EF"},
    {0, 0, 116, "R_INTERP_AB"},
    {0, 0, 117, "R_INTERP_BC"},
    {0, 0, 118, "R_INTERP_CD"},
    {0, 0, 119, "R_INTERP_DE"},
    {0, 0, 120, "R_INTERP_EF"},
    {0, 0, 121, "L_IDLER"},
    {0, 0, 122, "R_IDLER"},
    {0, 0, 123, "L_FIXEDWHEEL"},
    {0, 0, 124, "R_FIXEDWHEEL"},
    {0, 0, 125, "COVER_A"},
    {0, 0, 126, "COVER_B"},
    {0, 0, 127, "COVER_C"},
    {0, 0, 128, "COVER_D"},
    {0, 0, 129, "COVER_E"},
    {0, 0, 130, "COVER_F"},
    {0, 0, 131, "COVER_G"},
    {0, 0, 132, "COVER_H"},
    {0, 0, 133, "COVER_CIRCULAR"},
    {0, 0, 134, "AILERON_L"},
    {0, 0, 135, "AILERON_R"},
    {0, 0, 136, "RUDDER_L"},
    {0, 0, 137, "RUDDER_R"},
    {0, 0, 138, "NOZZLE_F"},
    {0, 0, 139, "NOZZLE_R"},
    {0, 0, 140, "ELEVATOR"},
    {0, 0, 141, "UPPERTRACK3_B"},
    {0, 0, 142, "UPPERTRACK8_B"},
    {0, 0, 143, "UPPERTRACK13_B"},
    {0, 0, 144, "UPPERTRACK3_C"},
    {0, 0, 145, "UPPERTRACK8_C"},
    {0, 0, 146, "UPPERTRACK13_C"},
    {0, 0, 147, "UPPERTRACK3_D"},
    {0, 0, 148, "UPPERTRACK8_D"},
    {0, 0, 149, "UPPERTRACK13_D"},
    {0, 0, 150, "COLLISION_SPHERE"},
    {0, 0, 151, "COLLISION_CAPSULE"},
    {0, 0, 152, "WHEELCFG_HINGE"},
    {0, 0, 153, "WHEELCFG_SKI"},
    {0, 0, 154, "BONE_PAD"},
    {0, 0, 155, "BONE_JAW"},
    {0, 0, 156, "BONE_BROW"},
    {0, 0, 157, "CAPTUREFLAGPOLE"},
    {0, 0, 158, "BONE_L_WHEEL_A"},
    {0, 0, 159, "BONE_L_INTERP_AB"},
    {0, 0, 160, "BONE_L_WHEEL_B"},
    {0, 0, 161, "BONE_L_INTERP_BC"},
    {0, 0, 162, "BONE_L_WHEEL_C"},
    {0, 0, 163, "BONE_L_INTERP_CD"},
    {0, 0, 164, "BONE_L_WHEEL_D"},
    {0, 0, 165, "BONE_R_WHEEL_A"},
    {0, 0, 166, "BONE_R_INTERP_AB"},
    {0, 0, 167, "BONE_R_WHEEL_B"},
    {0, 0, 168, "BONE_R_INTERP_BC"},
    {0, 0, 169, "BONE_R_WHEEL_C"},
    {0, 0, 170, "BONE_R_INTERP_CD"},
    {0, 0, 171, "BONE_R_WHEEL_D"},
    {0, 0, 172, "TAILPLANE"},
    {0, 0, 173, "BONE_R_ARMOUR"},
    {0, 0, 174, "BONE_L_ARMOUR"},
    {0, 0, 175, "BONE_R_THUMB"},
    {0, 0, 176, "BONE_L_THUMB"},
    {0, 0, 177, "BONE_R_CLAV1"},
    {0, 0, 178, "BONE_L_CLAV1"},
    {0, 0, 179, "BONE_R_FINGER01"},
    {0, 0, 180, "BONE_L_FINGER01"},
    {0, 0, 181, "BONE_R_FINGER02"},
    {0, 0, 182, "BONE_L_FINGER02"},
    {0, 0, 235, "bone_L_finger03"},
    {0, 0, 236, "bone_L_finger04"},
    {0, 0, 237, "bone_L_finger05"},
    {0, 0, 238, "bone_L_thumb01"},
    {0, 0, 239, "bone_L_thumb02"},
    {0, 0, 240, "bone_R_finger03"},
    {0, 0, 241, "bone_R_finger04"},
    {0, 0, 242, "bone_R_finger05"},
    {0, 0, 243, "bone_R_thumb01"},
    {0, 0, 244, "bone_R_thumb02"},
    {0, 0, 245, "wf_grunt_mesh"},
    {0, 0, 183, "BONE_PLUME01"},
    {0, 0, 186, "BONE_PLUME04"},
    {0, 0, 187, "BONE_PLUME05"},
    {0, 0, 188, "bone_K_1_spine"},
    {0, 0, 189, "bone_K_2_spine"},
    {0, 0, 190, "bone_K_centre"},
    {0, 0, 191, "bone_K_head"},
    {0, 0, 192, "bone_K_L_ARMOUR"},
    {0, 0, 193, "bone_K_L_CLAV"},
    {0, 0, 194, "bone_K_L_foot"},
    {0, 0, 195, "bone_K_L_FORARM"},
    {0, 0, 196, "bone_K_L_HAND"},
    {0, 0, 197, "bone_K_L_shin"},
    {0, 0, 198, "bone_K_L_thigh"},
    {0, 0, 199, "bone_K_L_UPARM"},
    {0, 0, 200, "bone_K_neck"},
    {0, 0, 201, "bone_K_plume01"},
    {0, 0, 202, "bone_K_plume02"},
    {0, 0, 203, "bone_K_plume03"},
    {0, 0, 204, "bone_K_plume04"},
    {0, 0, 205, "bone_K_plume05"},
    {0, 0, 206, "bone_K_R_ARMOUR"},
    {0, 0, 207, "bone_K_R_CLAV"},
    {0, 0, 208, "bone_K_R_foot"},
    {0, 0, 209, "bone_K_R_shin"},
    {0, 0, 210, "bone_K_R_thigh"},
    {0, 0, 211, "bone_K_R_UPARM"},
    {0, 0, 212, "Bone_L_finger1"},
    {0, 0, 213, "Bone_neck1"},
    {0, 0, 214, "Bone_neck2"},
    {0, 0, 215, "Bone_neck3"},
    {0, 0, 216, "Bone_R_finger1"},
    {0, 0, 217, "bone_tail"},
    {0, 0, 218, "bone_tail1"},
    {0, 0, 219, "bone_tail2"},
    {0, 0, 220, "bone_tail3"},
    {0, 0, 221, "bone_tail4"},
    {0, 0, 222, "bone_tail5"},
    {0, 0, 223, "bone_3_spine"},
    {0, 0, 224, "bone_L_forearm"},
    {0, 0, 225, "bone_R_forearm"},
    {0, 0, 226, "BONE_K_R_HAND"},
    {0, 0, 227, "Bone_L_toe1"},
    {0, 0, 228, "Bone_R_toe1"},
    {0, 0, 229, "Bone_L_finger2"},
    {0, 0, 230, "Bone_R_finger2"},
    {0, 0, 231, "bone_k_hip_tilt"},
    {0, 0, 232, "bone_k_L_toe"},
    {0, 0, 233, "bone_k_R_FORARM"},
    {0, 0, 234, "bone_k_R_toe"},
    {0, 0, 246, "HUB"},
    {0, 0, 247, "BONE_R_INTERP_DE"},
    {0, 0, 248, "BONE_R_WHEEL_E"},
    {0, 0, 249, "BONE_R_INTERP_EF"},
    {0, 0, 250, "BONE_R_WHEEL_F"},
    {0, 0, 251, "BONE_L_INTERP_DE"},
    {0, 0, 252, "BONE_L_WHEEL_E"},
    {0, 0, 253, "BONE_L_INTERP_EF"},
    {0, 0, 254, "BONE_L_WHEEL_F"},
    {1, 0, 1, "NODRAW_NOSHOOT"},
    {0, 0, 10000, 0},                     // the end; the rest of the table is filled at run time
};

extern "C" {

// a name that contains a known tag takes the longest; a name starting with BONE_ is added (ids from 10001)
int tagFindIdByName(char* name, int, u8* flags) {
    int i;
    char* tag;
    int bestLength;
    int bestId;
    u8 bestFlags;
    int nameLength;
    if (!sTagTableReady) {
        sTagName* entry = gTagNames;
        int count;
        for (count = 0; count < 0x2BC; entry++, count++) {
            char* tag = entry->mName;
            if (!tag) {
                break;
            }
            while (*tag) {
                *tag = toUpper(*tag);
                tag++;
            }
        }
        entry = &gTagNames[count];
        for (; count < 0x2BC; count++, entry++) {
            entry->mName = 0;
            entry->mId = 10000;
        }
        sTagTableReady = 1;
    }
    bestLength = -1;
    bestId = 10000;
    bestFlags = 0;
    nameLength = strlen(name);
    for (i = 0; i < 0x2BC; i++) {
        if (!gTagNames[i].mName) {
            break;
        }
        if (strcmp(name, gTagNames[i].mName) == 0) {
            bestLength = nameLength;
            bestFlags = gTagNames[i].mFlags;
            bestId = gTagNames[i].mId;
            break;
        }
    }
    if (bestLength < 0) {
        for (i = 0; i < 0x2BC; i++) {
            tag = gTagNames[i].mName;
            if (!tag) {
                break;
            }
            int length = strlen(tag);
            if (length > bestLength && strstr(name, tag)) {
                bestId = gTagNames[i].mId;
                bestFlags = gTagNames[i].mFlags;
                bestLength = length;
                if (length == nameLength) {
                    break;
                }
            }
        }
    }
    if (bestLength > 0) {
        *flags = bestFlags;
        return bestId;
    }
    if (strnicmp(name, "BONE_", strlen("BONE_")) != 0) {
        *flags = 0;
        return 10000;
    }
    if (i >= 0x2BB) {
        printf("Probably need to make TAG_BUFFER_MAX bigger\n");
        *flags = 0;
        return 10000;
    }
    strcpy(gTagNamePool.mNext, name);
    gTagNames[i].mName = gTagNamePool.mNext;
    gTagNamePool.mNext += strlen(name) + 1;
    gTagNames[i].mId = i + 10001;
    *flags = 0;
    return gTagNames[i].mId;
}

}
