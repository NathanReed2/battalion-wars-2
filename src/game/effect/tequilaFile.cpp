// The unit names the parameters of a particle definition ("Radius", "Gravity", ...), reads them from and writes them as the lines
// of a text file ("name value\r\n").
#include "game/tequila.h"
#include "game/tequilaFile.h"
#include "game/sTequilaReader.h"
#include "game/cTequilaTextFile.h"
#include "game/sTequilaParam.h"
#include "game/sVector4.h"
#include "game/cParticleInterface.h"
#include "game/tequilaCalls.h"
#include "game/net/libc.h"

extern "C" {
int stricmp(const char* a, const char* b);
int sprintf(char* dst, const char* format, ...);
int sscanf(const char*, const char*, ...);
// bsearch(key, base, count, size, compare) with null checks
void* bsearch(const char*, cTequilaNode**, int, int, int (*)(const char*, cTequilaNode**));
}

// The stream the writer writes lines to; the reader's file has an empty slot there
class cTequilaStream {
public:
    virtual ~cTequilaStream();
    virtual void readLine(char*, int);
    virtual void writeLine(const char*);
};

struct sTequilaWriter {
  cTequilaStream* mpStream;
};

extern "C" {

const char* tequilaGetParameterName(int index) {
    switch (index) {
    case 0: return "ParticleSystemEd_File_(C)2000_Lost_Toys_Ltd";
    case 1: return "ParticleSystemEd_File_(C)2004_Kuju_Ltd";
    case 2: return "File_Version";
    case 3: return "Num_Particle_Descriptors";
    case 4: return "Particle_Descriptor_Type";
    case 5: return "Particle_Descriptor_Name";
    case 6: return "*****************************************************************";
    case 7: return "Radius";
    case 169: return "TexUGenMin";
    case 170: return "TexVGenMin";
    case 171: return "TexUGenMax";
    case 172: return "TexVGenMax";
    case 8: return "Final_Radius";
    case 9: return "Gravity";
    case 10: return "GravityScalar";
    case 11: return "Bounce";
    case 12: return "Fade_Col";
    case 13: return "Texture";
    case 14: return "Modifier";
    case 15: return "Blend_Mode";
    case 16: return "Texture_Number";
    case 22: return "Texture_Size";
    case 17: return "Axis_Aligned";
    case 18: return "Colour_Range";
    case 19: return "Anim_Type";
    case 20: return "End_Frame";
    case 21: return "Anim_Speed";
    case 23: return "Velocity_Damp";
    case 24: return "Life_Pct";
    case 25: return "Random_Start_Frame";
    case 26: return "Length";
    case 27: return "2D";
    case 29: return "Position_From_Bottom";
    case 30: return "Fade_Large_Particles";
    case 31: return "Wrapping_Box";
    case 32: return "Wrapping_Box_Alpha_Band";
    case 33: return "X_Impulse";
    case 34: return "Y_Impulse";
    case 28: return "Rotation";
    case 35: return "Emit_Per_Turn";
    case 36: return "Life";
    case 37: return "Particle_Descriptor";
    case 38: return "Initial_Velocity_X";
    case 39: return "Initial_Velocity_Y";
    case 40: return "Initial_Velocity_Z";
    case 41: return "Velocity_Randomness";
    case 42: return "Transmit_Life";
    case 43: return "Transmit_FoR";
    case 44: return "Transmit_Velocity";
    case 45: return "Interpolated_Emission";
    case 46: return "Transmit_FoR_Velocity";
    case 47: return "Shape";
    case 48: return "Pass_Num_Particles";
    case 49: return "Outward_Velocity";
    case 50: return "Mover";
    case 51: return "Emit_Per_Metre";
    case 52: return "Snap_To_Water";
    case 53: return "Particle_Descriptor_0";
    case 54: return "Particle_Descriptor_1";
    case 55: return "Particle_Descriptor_2";
    case 56: return "Particle_Descriptor_3";
    case 57: return "Probability_0";
    case 58: return "Probability_1";
    case 59: return "Probability_2";
    case 60: return "Probability_3";
    case 61: return "Start_Red";
    case 62: return "Start_Green";
    case 63: return "Start_Blue";
    case 64: return "Start_Alpha";
    case 65: return "End_Red";
    case 66: return "End_Green";
    case 67: return "End_Blue";
    case 68: return "End_Alpha";
    case 69: return "Transition_Red";
    case 70: return "Transition_Green";
    case 71: return "Transition_Blue";
    case 72: return "Transition_Alpha";
    case 73: return "Use_End";
    case 74: return "Use_Transition";
    case 75: return "Transition_Point";
    case 76: return "Num_Entries";
    case 77: return "Time";
    case 78: return "Sorted";
    case 79: return "Render_Order";
    case 80: return "Type";
    case 81: return "Ring_Axis";
    case 82: return "Hemisphere";
    case 83: return "Num_Particles";
    case 84: return "Hollow";
    case 85: return "RandomSX";
    case 86: return "RandomSY";
    case 87: return "RandomSZ";
    case 88: return "Width";
    case 90: return "Start_Width";
    case 89: return "Num_Points";
    case 91: return "Wiggle_Factor";
    case 92: return "Disperse_Rate";
    case 93: return "Taper_Start";
    case 94: return "Width_With_Life";
    case 95: return "Fade_Point";
    case 96: return "Use_Segment_Length";
    case 97: return "SegmentLength";
    case 98: return "Manual_Wiggle_Enabled";
    case 99: return "Wiggle_Length";
    case 100: return "Yaw_Length";
    case 101: return "Flat";
    case 102: return "Fade_Tail";
    case 103: return "Trail_Tile";
    case 104: return "X_Frame_Num";
    case 105: return "X_Frame_Start";
    case 106: return "X_Frame_Count";
    case 107: return "Y_Frame_Num";
    case 108: return "Y_Frame_Start";
    case 109: return "Y_Frame_Count";
    case 110: return "GravityPC";
    case 111: return "MoverVelocityDamp";
    case 112: return "Yaw";
    case 113: return "Pitch";
    case 114: return "Roll";
    case 115: return "Yaw_Function";
    case 116: return "Pitch_Function";
    case 117: return "Roll_Function";
    case 121: return "Orientation_Active";
    case 122: return "Orientation_Add";
    case 118: return "Yaw_Num";
    case 119: return "Pitch_Num";
    case 120: return "Roll_Num";
    case 126: return "Pos_Active";
    case 123: return "Pos_X";
    case 124: return "Pos_Y";
    case 125: return "Pos_Z";
    case 127: return "Param_A";
    case 128: return "Param_B";
    case 129: return "Param_C";
    case 130: return "Param_D";
    case 131: return "Param_Function";
    case 132: return "Clip";
    case 133: return "Value_Type";
    case 134: return "Gameturn_Scale";
    case 135: return "Offset_Gameturn";
    case 136: return "Mesh";
    case 137: return "Angular_Momentum";
    case 138: return "Impact_Spawnee";
    case 139: return "Auto_Centre";
    case 140: return "Initial";
    case 141: return "Death";
    case 142: return "Tile_U";
    case 143: return "Tile_V";
    case 144: return "Scroll_U";
    case 145: return "Scroll_V";
    case 146: return "Cylinder_NumPtsAxial";
    case 147: return "Cylinder_NumPtsRadial";
    case 148: return "Cylinder_Radius";
    case 149: return "Cylinder_Radius2";
    case 150: return "Cylinder_Length";
    case 151: return "Cylinder_Centre";
    case 152: return "Colour_Range2";
    case 153: return "Sphere_NumPtsAx";
    case 154: return "Sphere_NumPtsRad";
    case 155: return "Sphere_RadiusTime";
    case 156: return "Sphere_Latitude_Start";
    case 157: return "Sphere_Latitude_End";
    case 158: return "Sphere_Longitude_Start";
    case 159: return "Sphere_Longitude_End";
    case 160: return "Command";
    case 161: return "pom_pom_len";
    case 162: return "pom_pom_num_particles";
    case 163: return "pom_pom_radius";
    case 164: return "pom_pom_axis";
    case 165: return "pom_pom_life";
    case 166: return "pom_pom_colour_range";
    case 167: return "pom_pom_spawn_pd";
    case 168: return "LOD_Bias";
    case 173: return "RenderInReflection";
    default: return "***Unknown_Token***";
    }
}

void tequilaReaderClearSlots(sTequilaReader* table) {
    for (int i = 0; i < 10000; i++) {
        table->mSlots[i] = 0;
    }
}

int tequilaFindParameterIndex(void*, const char* name) {
    for (int index = 0; index < 0xAE; index++) {
        if (strcmp(name, tequilaGetParameterName(index)) == 0) {
            return index;
        }
    }
    return -1;
}

// the value goes to the output the parameter's kind needs; 0 when the name is unknown or a needed output or word is missing
int tequilaReadParameterLine(sTequilaReader* reader, int* tag, int* value, f32* aux, char* text, sTequilaParam* param) {
    static char line[1000];         // the line being read and its two words
    static char token[1000];
    static char word[1000];
    reader->mpFile->readLine(line, 999);
    int words = sscanf(line, "%s %s", token, word);
    int index = tequilaFindParameterIndex(reader, token);
    *tag = index;
    switch (index) {
    case 0: case 1: case 6:
        return 1;
    case 3: case 4: case 9: case 11: case 12: case 15: case 16: case 17: case 19: case 20: case 22: case 25:
    case 27: case 29: case 30: case 36: case 42: case 43: case 45: case 48: case 52: case 57: case 58:
    case 59: case 60: case 73: case 74: case 76: case 77: case 78: case 79: case 80: case 81: case 82: case 83:
    case 84: case 89: case 93: case 94: case 95: case 96: case 98: case 101: case 102: case 103: case 104:
    case 105: case 106: case 107: case 108: case 109: case 121: case 122: case 126: case 131: case 132:
    case 133: case 135: case 139: case 146: case 147: case 151: case 153: case 154: case 162: case 164: case 165:
    case 173:
        if (value == 0 || words < 2) {
            return 0;
        }
        sscanf(word, "%i", value);
        return 1;
    case 2: case 8: case 10: case 21: case 23: case 24: case 31: case 32: case 51: case 75: case 85: case 86:
    case 87: case 88: case 90: case 91: case 92: case 97: case 112: case 113: case 114: case 137: case 168:
        if (aux == 0 || words < 2) {
            return 0;
        }
        sscanf(word, "%f", aux);
        return 1;
    case 5: case 13: case 136: case 160:
        if (text == 0 || words < 2) {
            return 0;
        }
        strcpy(text, line + strlen(token) + 1);
        return 1;
    case 14: case 18: case 37: case 47: case 50: case 53: case 54: case 55: case 56: case 115: case 116:
    case 117: case 138: case 140: case 141: case 152: case 166: case 167:
        if (text == 0 || words < 2) {
            return 0;
        }
        *value = reader->mCount;
        reader->mNames[reader->mCount] = (char*)gParticleInterface->allocDynamic(strlen(line + strlen(token) + 1) + 2);
        strcpy(reader->mNames[reader->mCount], line + strlen(token) + 1);
        reader->mCount++;
        return 1;
    case 7: case 26: case 28: case 33: case 34: case 35: case 38: case 39: case 40: case 41: case 44: case 46:
    case 49: case 61: case 62: case 63: case 64: case 65: case 66: case 67: case 68: case 69: case 70:
    case 71: case 72: case 99: case 100: case 110: case 111: case 118: case 119: case 120: case 123: case 124:
    case 125: case 127: case 128: case 129: case 130: case 134: case 142: case 143: case 144: case 145: case 148:
    case 149: case 150: case 155: case 156: case 157: case 158: case 159: case 161: case 163: case 169:
    case 170: case 171: case 172:
        if (strcmp(word, "NUMBER_VERSION_2") == 0) {
            reader->mpFile->readLine(line, 999);
            sscanf(line, "%s %s", token, word);
            sscanf(word, "%f", param);
            *value = reader->mCount;
            reader->mNames[reader->mCount] = (char*)gParticleInterface->allocDynamic(strlen(line + strlen(token) + strlen(word) + 2) + 2);
            strcpy(reader->mNames[reader->mCount], line + strlen(token) + strlen(word) + 2);
            reader->mCount++;
            reader->mpFile->readLine(line, 999);
            sscanf(line, "%s", token);
            sscanf(line + strlen(token) + 1, "%i %f %i %f %i %f", &param->mMode, &param->mfPeriod, &param->mRandomPhase, &param->mfTimeScale, &param->mChannel, &param->mPhaseOffset);
        } else {
            sscanf(word, "%f", param);
            *value = reader->mCount;
            reader->mNames[reader->mCount] = (char*)gParticleInterface->allocDynamic(strlen(line + strlen(token) + strlen(word) + 2) + 2);
            strcpy(reader->mNames[reader->mCount], line + strlen(token) + strlen(word) + 2);
            reader->mCount++;
        }
        return 1;
    case -1:
        return 0;
    default:
        return 0;
    }
}

void tequilaReaderSetNodeSlot(sTequilaReader* table, int index, cTequilaNode** value) {
    table->mSlots[index] = value;
}

void tequilaReaderCopyParam(sTequilaReader* table, int index, const sTequilaParam* source, sTequilaParam* destination) {
    *destination = *source;
    tequilaReaderSetNodeSlot(table, index, &destination->mpNode);
}

int tequilaCompareNameWithNode(const char* name, cTequilaNode** node) {
    return stricmp(name, (*node)->mName);
}

void tequilaReaderResolveNodeRefs(sTequilaReader* reader, sTequilaNodeChain* chain) {
    int count;
    int i;
    int total = 0;
    for (cTequilaNode* node = chain->mpHead; node; node = node->mpNext) {
        total++;
    }
    cTequilaNode** sorted = (cTequilaNode**)gParticleInterface->allocDynamic(total * 4);
    cTequilaNode** out = sorted;
    count = 0;
    for (cTequilaNode* node = chain->mpHead; node; node = node->mpNext) {
        *out++ = node;
        count++;
    }
    for (i = 0; i < reader->mCount; i++) {
        cTequilaNode** found = (cTequilaNode**)bsearch(reader->mNames[i], sorted, count, 4, tequilaCompareNameWithNode);
        if (found) {
            cTequilaNode** destination = reader->mSlots[i];
            if (destination) {
                *destination = *found;
            }
        } else {
            cTequilaNode** destination = reader->mSlots[i];
            if (destination) {
                *destination = 0;
            }
        }
        gParticleInterface->freeDynamic(reader->mNames[i]);
    }
    gParticleInterface->freeDynamic(sorted);
    reader->mCount = 0;
}

void tequilaWriteInt(sTequilaWriter* writer, int index, int value) {
    char line[0x190];
    sprintf(line, "%s %d\r\n", tequilaGetParameterName(index), value);
    writer->mpStream->writeLine(line);
}

void tequilaWriteFloat(sTequilaWriter* writer, int index, f32 value) {
    char line[0x190];
    sprintf(line, "%s %f\r\n", tequilaGetParameterName(index), (double)value);
    writer->mpStream->writeLine(line);
}

void tequilaWriteText(sTequilaWriter* writer, int index, const char* text) {
    char line[0x190];
    sprintf(line, "%s %s\r\n", tequilaGetParameterName(index), text);
    writer->mpStream->writeLine(line);
}

void tequilaWriteNodeName(sTequilaWriter* writer, int index, cTequilaNode* node) {
    char line[0x190];
    if (node) {
        sprintf(line, "%s %s\r\n", tequilaGetParameterName(index), node->mName);
    } else {
        sprintf(line, "%s NONE\r\n", tequilaGetParameterName(index));
    }
    writer->mpStream->writeLine(line);
}

void tequilaWriteParam(sTequilaWriter* writer, int index, const sTequilaParam* param) {
    char line[0x190];
    sprintf(line, "%s %s\r\n", tequilaGetParameterName(index), "NUMBER_VERSION_2");
    writer->mpStream->writeLine(line);
    if (param->mpNode) {
        sprintf(line, "%s %f %s\r\n", "****1:", (double)param->mfValue, param->mpNode->mName);
    } else {
        sprintf(line, "%s %f NONE\r\n", "****1:", (double)param->mfValue);
    }
    writer->mpStream->writeLine(line);
    sprintf(line, "%s %i %f %i %f %i %f\n", "****2:", param->mMode, (double)param->mfPeriod, param->mRandomPhase, (double)param->mfTimeScale,
            param->mChannel, param->mPhaseOffset);
    writer->mpStream->writeLine(line);
}

}

sVector4 gTequilaFileZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
