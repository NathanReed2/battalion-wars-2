// The GUI script helpers.
#include "game/cGUIButtonSpriteSet.h"
#include "game/texture_layer_calls.h"
#include "game/net/cMissionData.h"
#include "game/cGUIButtonWidget.h"
#include "game/cFrontendPageStack.h"
#include "game/ReflectBoilerplate.h"
#include "game/cStreamedAudioPlayer.h"
#include "game/cCheatCodeReader.h"
#include "game/cProbeHit.h"
#include "game/cLevelLoader.h"
#include "game/cLevelDescription.h"
#include "game/cResourceRef.h"
#include "game/cNamedEntry.h"
#include "game/cXmlReader.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cReflectionManager.h"
#include "game/cCameraManager.h"
#include "game/net/cLoadProgressScope.h"
#include "game/cCompoundFileLoader.h"
#include <stdio.h>
#include <string.h>
#include "game/cFxStringBuf.h"
#include "game/fxstring_calls.h"
#include "game/cUnit.h"
#include "game/cObjectId.h"
#include "game/cDamagedMessage.h"
#include "game/cDebugConsole.h"
#include "game/cGUIBase.h"
#include "game/GUIScript.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cTypeList.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/gamefile_calls.h"
#include "game/gcncHardwarePad.h"
#include "game/sHeapArena.h"
#include "game/cFxString8Buf.h"
#include "game/GUIStateOps.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaScale.h"
#include "game/cStreamPlayer.h"

extern "C" char* strcat(char* dst, const char* src);
extern u8 gWideScreen;                         // wide screen

// The global stream object the audio player forwards to; null before the audio system is set up.
struct cStreamPlayer;
extern cStreamPlayer* gStreamPlayer;

extern float gMasterVolume;
extern float gSfxVolume;
extern float gStreamDuckLevel;

static inline void assign(cFxStringBuf& dst, const cFxStringBuf& src) {
    dst = src;
}

static inline void assign(cFxStringBuf& dst, const u16* chars) {
    dst = chars;
}

static inline int operator==(const cFxStringBuf& a, const cFxStringBuf& b) {
    return string16CompareThreeWay(a.chars(), b.chars(), 0, 0, 1, a.length(), b.length());
}

// Copies at most capacity characters, up to and including the terminator, truncated to bytes.
static inline void copyTo(const cFxString& string, char* out, u32 capacity) {
    u32 i;
    bool done;
    done = false;
    i = 0;
    while (i <= string.length() && i < capacity && !done) {
        u16 c = string.chars()[i];
        char b = (u8)c;
        *out = c;
        if (b == 0) {
            done = true;
        }
        ++out;
        ++i;
    }
}

cGUIBase::cGUIBase() {}

cGUIBase::~cGUIBase() {}

// --- GUI script readers ---

// the 16-bit string handle fxString16BufConcat returns (fxString's cFxString16Buf: one rep pointer, as cFxString)
class cFxString16Buf;
extern "C" void fxString16BufDelete(cFxString16Buf*, int);      // its destructor
class cFxString16Buf {
public:
    ~cFxString16Buf() { fxString16BufDelete(this, -1); }
  cFxStringRep* mpRep;
};
extern "C" cFxString16Buf fxString16BufConcat(const cFxStringBuf& a, const cFxStringBuf& b);

void guiReadString(lua_State* L, char* out, int size) {
    const char* text = lua_tostring(L, -1);
    if (text) {
        strncpy(out, text, size);
    } else {
        out[0] = 0;
    }
}

void guiReadTextList(lua_State* L, cFxStringBuf* out, int table) {
    cFxStringBuf item;
    bool done = false;
    int index = 1;
    while (!done) {
        assign(item, cFxStringEmpty<cFxStringBuf>::sValue);
        lua_rawgeti(L, table, index);
        switch (lua_type(L, -1)) {
        case LUA_TNIL:
            done = true;
            break;
        case LUA_TSTRING: {
            // the script string widened in place
            u16 text[0x400];
            const char* chars = lua_tostring(L, -1);
            int length = 0;
            while (*chars && length < 0x3FF) {
#if BUILD_VERSION >= BW2_JP
                text[length] = *chars;     // JP: each byte sign-extended
#else
                text[length] = (u8)*chars;
#endif
                ++length;
                ++chars;
            }
            text[length] = 0;
            assign(item, text);
            break;
        }
        case LUA_TNUMBER:
            if ((int)lua_tonumber(L, -1) == -1) {
                done = true;
            } else {
                assign(item, guiGetText((u32)lua_tonumber(L, -1)));
            }
            break;
        case LUA_TFUNCTION:
            lua_pushnumber(L, 0.0);
            guiCallText(L, &item);
            break;
        }
        lua_pop(L, 1);
        assign(*out, guiJoinText(*out, item));
        ++index;
    }
}

// the joined string is a cFxString16Buf (its destructor fxString16BufDelete, the same as cFxString's), read as the
// cFxString it lays out like
cFxStringBuf guiJoinText(const cFxStringBuf& a, const cFxStringBuf& b) {
    cFxString16Buf joined = fxString16BufConcat(a, b);
    return cFxStringBuf(reinterpret_cast<const cFxString&>(joined));
}

void guiReadColourTable(lua_State* L, u8* rgba, int table) {
    for (int i = 1; i < 5; ++i) {
        lua_rawgeti(L, table, i);
        switch (lua_type(L, -1)) {
        case LUA_TTABLE:
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 1: rgba[0] = (u8)lua_tonumber(L, -1); break;
            case 2: rgba[1] = (u8)lua_tonumber(L, -1); break;
            case 3: rgba[2] = (u8)lua_tonumber(L, -1); break;
            case 4: rgba[3] = (u8)lua_tonumber(L, -1); break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 1: rgba[0] = (u8)guiReadNamedNumber(L); break;
            case 2: rgba[1] = (u8)guiReadNamedNumber(L); break;
            case 3: rgba[2] = (u8)guiReadNamedNumber(L); break;
            case 4: rgba[3] = (u8)guiReadNamedNumber(L); break;
            }
            break;
        case LUA_TFUNCTION:
            switch (i) {
            case 1: lua_pushnumber(L, 0.0); rgba[0] = (u8)guiCallNumber(L); break;
            case 2: lua_pushnumber(L, 0.0); rgba[1] = (u8)guiCallNumber(L); break;
            case 3: lua_pushnumber(L, 0.0); rgba[2] = (u8)guiCallNumber(L); break;
            case 4: lua_pushnumber(L, 0.0); rgba[3] = (u8)guiCallNumber(L); break;
            }
            break;
        }
        lua_pop(L, 1);
    }
}

void guiReadVector2Table(lua_State* L, float* out, int table) {
    for (int i = 1; i < 3; ++i) {
        lua_rawgeti(L, table, i);
        switch (lua_type(L, -1)) {
        case LUA_TTABLE:
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 1: out[0] = lua_tonumber(L, -1); break;
            case 2: out[1] = lua_tonumber(L, -1); break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 1: out[0] = guiReadNamedNumber(L); break;
            case 2: out[1] = guiReadNamedNumber(L); break;
            }
            break;
        case LUA_TFUNCTION:
            switch (i) {
            case 1: lua_pushnumber(L, 0.0); out[0] = guiCallNumber(L); break;
            case 2: lua_pushnumber(L, 0.0); out[1] = guiCallNumber(L); break;
            }
            break;
        }
        lua_pop(L, 1);
    }
}

void guiReadVector4Table(lua_State* L, float* out, int table) {
    for (int i = 1; i < 5; ++i) {
        lua_rawgeti(L, table, i);
        switch (lua_type(L, -1)) {
        case LUA_TTABLE:
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 1: out[0] = lua_tonumber(L, -1); break;
            case 2: out[1] = lua_tonumber(L, -1); break;
            case 3: out[2] = lua_tonumber(L, -1); break;
            case 4: out[3] = lua_tonumber(L, -1); break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 1: out[0] = guiReadNamedNumber(L); break;
            case 2: out[1] = guiReadNamedNumber(L); break;
            case 3: out[2] = guiReadNamedNumber(L); break;
            case 4: out[3] = guiReadNamedNumber(L); break;
            }
            break;
        case LUA_TFUNCTION:
            switch (i) {
            case 1: lua_pushnumber(L, 0.0); out[0] = guiCallNumber(L); break;
            case 2: lua_pushnumber(L, 0.0); out[1] = guiCallNumber(L); break;
            case 3: lua_pushnumber(L, 0.0); out[2] = guiCallNumber(L); break;
            case 4: lua_pushnumber(L, 0.0); out[3] = guiCallNumber(L); break;
            }
            break;
        }
        lua_pop(L, 1);
    }
}

const char* sGUIStateFields[7] = {"fadeColour", "objectPtr", "clearColour", "isActive", "revConCursor", "cursorSelect", "cursorHeld"};

void guiReadMatrixTable(lua_State* L, float* out, int table) {
    for (int i = 1; i < 0x11; ++i) {
        lua_rawgeti(L, table, i);
        switch (lua_type(L, -1)) {
        case LUA_TSTRING:
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 1: out[0] = lua_tonumber(L, -1); break;
            case 2: out[1] = lua_tonumber(L, -1); break;
            case 3: out[2] = lua_tonumber(L, -1); break;
            case 4: out[3] = lua_tonumber(L, -1); break;
            case 5: out[4] = lua_tonumber(L, -1); break;
            case 6: out[5] = lua_tonumber(L, -1); break;
            case 7: out[6] = lua_tonumber(L, -1); break;
            case 8: out[7] = lua_tonumber(L, -1); break;
            case 9: out[8] = lua_tonumber(L, -1); break;
            case 10: out[9] = lua_tonumber(L, -1); break;
            case 11: out[10] = lua_tonumber(L, -1); break;
            case 12: out[11] = lua_tonumber(L, -1); break;
            case 13: out[12] = lua_tonumber(L, -1); break;
            case 14: out[13] = lua_tonumber(L, -1); break;
            case 15: out[14] = lua_tonumber(L, -1); break;
            case 16: out[15] = lua_tonumber(L, -1); break;
            }
            break;
        case LUA_TTABLE:
            switch (i) {
            case 1: guiReadVector4Table(L, out, -1); break;
            case 2: guiReadVector4Table(L, out + 4, -1); break;
            case 3: guiReadVector4Table(L, out + 8, -1); break;
            case 4:
                guiReadVector4Table(L, out + 12, -1);
                i = 0x11;
                break;
            }
            break;
        }
        lua_pop(L, 1);
    }
}

double guiCallNumber(lua_State* L) {
    double value = 0.0;
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 1);
    if (lua_type(L, -1) == LUA_TNUMBER) {
        value = lua_tonumber(L, -1);
    }
    return value;
}

int guiCallBool(lua_State* L) {
    int value = 1;
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 1);
    if (lua_type(L, -1) == LUA_TBOOLEAN) {
        value = lua_toboolean(L, -1) != 0;
    }
    return value;
}

// the widening loop written in place as guiReadTextList's
void guiCallText(lua_State* L, cFxStringBuf* out) {
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 1);
    switch (lua_type(L, -1)) {
    case LUA_TSTRING: {
        u16 text[0x400];
        const char* chars = lua_tostring(L, -1);
        int length = 0;
        while (*chars && length < 0x3FF) {
#if BUILD_VERSION >= BW2_JP
            text[length] = *chars;     // JP: each byte sign-extended
#else
            text[length] = (u8)*chars;
#endif
            ++length;
            ++chars;
        }
        text[length] = 0;
        assign(*out, text);
        break;
    }
    case LUA_TNUMBER:
        assign(*out, guiGetText((u32)lua_tonumber(L, -1)));
        break;
    case LUA_TTABLE:
        guiReadTextList(L, out, -1);
        break;
    }
}

void guiCallVector2(lua_State* L, float* out) {
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 2);
    if (lua_type(L, -2) == LUA_TTABLE) {
        guiReadVector2Table(L, out, -2);
    } else if (lua_type(L, -1) == LUA_TNUMBER && lua_type(L, -2) == LUA_TNUMBER) {
        out[1] = lua_tonumber(L, -1);
        out[0] = lua_tonumber(L, -2);
    } else if (lua_type(L, -2) == LUA_TNUMBER) {
        float value = lua_tonumber(L, -2);
        out[1] = value;
        out[0] = value;
    }
    lua_pop(L, 1);
}

void guiCallVector2Strict(lua_State* L, float* out) {
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 2);
    if (lua_type(L, -2) == LUA_TTABLE) {
        guiReadVector2Table(L, out, -2);
    } else if (lua_type(L, -1) == LUA_TNUMBER && lua_type(L, -2) == LUA_TNUMBER) {
        out[1] = lua_tonumber(L, -1);
        out[0] = lua_tonumber(L, -2);
    }
    lua_pop(L, 1);
}

void guiCallColour(lua_State* L, u8* rgba) {
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 4);
    if (lua_type(L, -4) == LUA_TTABLE) {
        guiReadColourTable(L, rgba, -4);
    } else if (lua_type(L, -1) == LUA_TNUMBER && lua_type(L, -2) == LUA_TNUMBER && lua_type(L, -3) == LUA_TNUMBER &&
               lua_type(L, -4) == LUA_TNUMBER) {
        rgba[3] = (u8)lua_tonumber(L, -1);
        rgba[2] = (u8)lua_tonumber(L, -2);
        rgba[1] = (u8)lua_tonumber(L, -3);
        rgba[0] = (u8)lua_tonumber(L, -4);
    } else if (lua_type(L, -4) == LUA_TNUMBER) {
        rgba[3] = (u8)lua_tonumber(L, -4);
    }
    lua_pop(L, 3);
}

void guiCallMatrix(lua_State* L, float* out) {
    int nargs = (int)lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_call(L, nargs, 0x10);
    if (lua_type(L, -13) == LUA_TTABLE && lua_type(L, -14) == LUA_TTABLE && lua_type(L, -15) == LUA_TTABLE &&
        lua_type(L, -16) == LUA_TTABLE) {
        guiReadVector4Table(L, out + 12, -13);
        guiReadVector4Table(L, out + 8, -14);
        guiReadVector4Table(L, out + 4, -15);
        guiReadVector4Table(L, out, -16);
    } else if (lua_type(L, -16) == LUA_TTABLE) {
        guiReadMatrixTable(L, out, -16);
    } else if (lua_type(L, -1) == LUA_TNUMBER && lua_type(L, -2) == LUA_TNUMBER && lua_type(L, -3) == LUA_TNUMBER &&
               lua_type(L, -4) == LUA_TNUMBER && lua_type(L, -5) == LUA_TNUMBER && lua_type(L, -6) == LUA_TNUMBER &&
               lua_type(L, -7) == LUA_TNUMBER && lua_type(L, -8) == LUA_TNUMBER && lua_type(L, -9) == LUA_TNUMBER &&
               lua_type(L, -10) == LUA_TNUMBER && lua_type(L, -11) == LUA_TNUMBER && lua_type(L, -12) == LUA_TNUMBER &&
               lua_type(L, -13) == LUA_TNUMBER && lua_type(L, -14) == LUA_TNUMBER && lua_type(L, -15) == LUA_TNUMBER &&
               lua_type(L, -16) == LUA_TNUMBER) {
        out[15] = lua_tonumber(L, -1);
        out[14] = lua_tonumber(L, -2);
        out[13] = lua_tonumber(L, -3);
        out[12] = lua_tonumber(L, -4);
        out[11] = lua_tonumber(L, -5);
        out[10] = lua_tonumber(L, -6);
        out[9] = lua_tonumber(L, -7);
        out[8] = lua_tonumber(L, -8);
        out[7] = lua_tonumber(L, -9);
        out[6] = lua_tonumber(L, -10);
        out[5] = lua_tonumber(L, -11);
        out[4] = lua_tonumber(L, -12);
        out[3] = lua_tonumber(L, -13);
        out[2] = lua_tonumber(L, -14);
        out[1] = lua_tonumber(L, -15);
        out[0] = lua_tonumber(L, -16);
    }
    lua_pop(L, 15);
}

double guiReadNamedNumber(lua_State* L) {
    double value = 0.0;
    lua_pushstring(L, lua_tostring(L, -1));
    lua_gettable(L, LUA_GLOBALSINDEX);
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        value = lua_tonumber(L, -1);
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        value = guiCallNumber(L);
        break;
    }
    lua_pop(L, 1);
    return value;
}

int guiReadNamedBool(lua_State* L) {
    int value = 0;
    lua_pushstring(L, lua_tostring(L, -1));
    lua_gettable(L, LUA_GLOBALSINDEX);
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        value = lua_toboolean(L, -1) != 0;
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        value = guiCallBool(L);
        break;
    }
    lua_pop(L, 1);
    return value;
}

void guiReadNamedColour(lua_State* L, u8* rgba) {
    lua_pushstring(L, lua_tostring(L, -1));
    lua_gettable(L, LUA_GLOBALSINDEX);
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        rgba[3] = (u8)lua_tonumber(L, -1);
        break;
    case LUA_TTABLE:
        guiReadColourTable(L, rgba, -1);
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        guiCallColour(L, rgba);
        break;
    }
    lua_pop(L, 1);
}

void guiReadNamedVector2(lua_State* L, float* out) {
    lua_pushstring(L, lua_tostring(L, -1));
    lua_gettable(L, LUA_GLOBALSINDEX);
    switch (lua_type(L, -1)) {
    case LUA_TTABLE:
        guiReadVector2Table(L, out, -1);
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        guiCallVector2Strict(L, out);
        break;
    }
    lua_pop(L, 1);
}

int guiHasStateField(lua_State* L, int field) {
    int present = 0;
    lua_pushstring(L, sGUIStateFields[field]);
    lua_gettable(L, -2);
    switch (lua_type(L, -1)) {
    case LUA_TBOOLEAN:
    case LUA_TLIGHTUSERDATA:
    case LUA_TNUMBER:
    case LUA_TSTRING:
    case LUA_TTABLE:
    case LUA_TFUNCTION:
    case LUA_TUSERDATA:
    case LUA_TTHREAD:
        present = 1;
        break;
    }
    lua_pop(L, 1);
    return present;
}

void* guiGetStateObject(lua_State* L, int field) {
    lua_pushstring(L, sGUIStateFields[field]);
    lua_gettable(L, -2);
    void* object = lua_touserdata(L, -1);
    lua_pop(L, 1);
    return object;
}

void guiSetStateObject(lua_State* L, int field, void* object) {
    lua_pushstring(L, sGUIStateFields[field]);
    lua_pushlightuserdata(L, object);
    lua_settable(L, -3);
}

int guiGetStateBool(lua_State* L, int field) {
    int value = 0;
    lua_pushstring(L, sGUIStateFields[field]);
    lua_gettable(L, -2);
    switch (lua_type(L, -1)) {
    case LUA_TBOOLEAN:
        value = lua_toboolean(L, -1) != 0;
        break;
    case LUA_TSTRING:
        value = guiReadNamedBool(L);
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        value = guiCallBool(L);
        break;
    }
    lua_pop(L, 1);
    return value;
}

void guiGetStateColour(lua_State* L, int field, u8* rgba) {
    lua_pushstring(L, sGUIStateFields[field]);
    lua_gettable(L, -2);
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        rgba[3] = (u8)lua_tonumber(L, -1);
        break;
    case LUA_TSTRING:
        guiReadNamedColour(L, rgba);
        break;
    case LUA_TTABLE:
        guiReadColourTable(L, rgba, -1);
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        guiCallColour(L, rgba);
        break;
    }
    lua_pop(L, 1);
}

const u16* guiGetText(u32 id) {
    return (const u16*)gMissionData->getText(id);
}
