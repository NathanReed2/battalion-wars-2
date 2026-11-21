// The Wii friend record (cWiiFriend) and the front end's cursor and fade helpers (cGUIPage's members), then
// cGUISoundWidget: reflection, the sound the widget plays and its static initialiser.
#include "game/cGUISoundWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/GUIScript.h"
#include "game/cFrontendSprite.h"
#include "game/cGUIMetaNumber.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/net/cWiiProfile.h"
#include "game/sVector4.h"
#include "game/sU8Color.h"
#include "game/engine_core_calls.h"
#include "revolution/GX.h"
#include "game/net/net_calls.h"
#include "game/cPlayerAim.h"
#include "game/cSoundBase.h"
#include "game/cLog.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/soundEngine.h"

extern "C" u32 soundPlay(cSoundBase* sound, u32 tag, void* owner, const sVector4* position,
                           void (*callback)(void*, cGUISoundWidget*), int userData, int unscaled, int forceTv);
extern s32 gDrawLayerCount;                // number of draw layers
extern u8 gWideScreen;                 // widescreen

extern "C" void wiiFriendClear(cWiiFriend* record) {
    wiiFriendSetIdAndName(record, 0, L"");
}

extern "C" void wiiFriendSetIdAndName(cWiiFriend* record, u64 id, const wchar_t* name) {
    record->mId = id;
    wiiFriendSetName(record, name);
    record->mStats.reset();
    record->mFlag = 0;
}

extern "C" void wiiFriendAdjustStat(cWiiFriend* record, int level, int category, int increment) {
    record->mStats.adjust(level, category, increment);
}

extern "C" void wiiFriendSetName(cWiiFriend* record, const wchar_t* name) {
    wideStrncpy(record->mName, name, 9);
    record->mName[8] = 0;
}

extern "C" u16 wiiFriendGetStat(cWiiFriend* record, int level, int category) {
    return record->mStats.get(level, category);
}

// SetCursorState's value (0 none, 1 and 4 or more the pointer sprite, 2 the select sprite, 3 the held sprite; each falls back to the next)
static u32 sCursorState = 1;

extern "C" void guiSetCursorState(u32 state) {
    sCursorState = state;
}

extern "C" void guiOpenStateSprite(void*, lua_State* L, int field) {
    if (guiHasStateField(L, field)) {
        cFrontendSprite sprite;
        lua_pushstring(L, sGUIStateFields[field]);
        lua_gettable(L, -2);
        if (lua_type(L, -1) == LUA_TTABLE) {
            sprite.open(L);
        }
        lua_pop(L, 1);
    }
}

extern "C" void guiOpenCursorSprites(cGUIPageCursor* self, lua_State* L) {
    guiOpenStateSprite(self, L, GUISTATE_REV_CON_CURSOR);
    guiOpenStateSprite(self, L, GUISTATE_CURSOR_SELECT);
    guiOpenStateSprite(self, L, GUISTATE_CURSOR_HELD);
    guiSetCursorState(1);
}

extern "C" void guiUpdateCursorPointer(cGUIPageCursor*, lua_State*) {
    if (canUseCursor()) {
        guiUpdatePointer();
    }
}

extern const sVec2 gWideCursorOffset;   // defined below

extern "C" void guiDrawStateSpriteAtCursor(void*, lua_State* L, int field) {
    if (guiHasStateField(L, field) && canUseCursor()) {
        cFrontendSprite sprite;
        lua_pushstring(L, sGUIStateFields[field]);
        lua_gettable(L, -2);
        if (lua_type(L, -1) == LUA_TTABLE) {
            sVec2 cursor = gPointerPosition;
            if (gWideScreen) {
                cursor.x = 1.3333333f * cursor.x - gWideCursorOffset.x;
            }
            sprite.mAngle = 57.295776f * (3.1415927f + padGetCursorRoll()) - 180.0f;
            sVec2 pos = cursor;
            sprite.mPos.x = pos.x;
            sprite.mPos.y = pos.y;
            sprite.render(L);
        }
        lua_pop(L, 1);
    }
}

// the pointer sprite's offset on a wide screen
const sVec2 gWideCursorOffset = {106.66666f, 0.0f};

extern "C" void guiDrawCursorSprite(cGUIPageCursor* self, lua_State* L) {
    if (canUseCursor()) {
        guiUpdatePointer();
        switch (sCursorState) {
        case 0:
            break;
        case 3:
            if (guiHasStateField(L, GUISTATE_CURSOR_HELD)) {
                guiDrawStateSpriteAtCursor(self, L, GUISTATE_CURSOR_HELD);
                break;
            }
        case 2:
            if (guiHasStateField(L, GUISTATE_CURSOR_SELECT)) {
                guiDrawStateSpriteAtCursor(self, L, GUISTATE_CURSOR_SELECT);
                break;
            }
        default:
            if (guiHasStateField(L, GUISTATE_REV_CON_CURSOR)) {
                guiDrawStateSpriteAtCursor(self, L, GUISTATE_REV_CON_CURSOR);
            }
        }
    }
}

extern "C" void guiCloseStateSprite(void*, lua_State* L, int field) {
    if (guiHasStateField(L, field)) {
        cFrontendSprite sprite;
        lua_pushstring(L, sGUIStateFields[field]);
        lua_gettable(L, -2);
        if (lua_type(L, -1) == LUA_TTABLE) {
            sprite.close(L);
        }
        lua_pop(L, 1);
    }
}

extern "C" void guiCloseCursorSprites(cGUIPageCursor* self, lua_State* L) {
    guiSetCursorState(0);
    guiCloseStateSprite(self, L, GUISTATE_REV_CON_CURSOR);
    guiCloseStateSprite(self, L, GUISTATE_CURSOR_SELECT);
    guiCloseStateSprite(self, L, GUISTATE_CURSOR_HELD);
}

static inline void setBlendMode(u16 type, u16 source, u16 destination, u16 logicOp) {
    u16 packed = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != packed) {
        gGraphicsState.mBlendMode = packed;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

extern "C" void guiDrawFadeColour(cGUIPageFade*, lua_State* L) {
    if (guiHasStateField(L, GUISTATE_FADE_COLOUR)) {
        sU8Color colour;
        colour.r = 0;
        colour.g = 0;
        colour.b = 0;
        colour.a = 0;
        guiGetStateColour(L, GUISTATE_FADE_COLOUR, &colour.r);
        s16 topLeft[2];
        s16 bottomRight[2];
        screenGetCorners(topLeft, bottomRight);
        u16 layer = gDrawLayerCount;
        if (colour.a) {
            u16 saved = gGraphicsState.mBlendMode;
            u16 type = saved & 3;
            u16 source = (saved >> 2) & 7;
            u16 destination = (saved >> 5) & 7;
            u16 logicOp = (saved >> 8) & 0xF;
            setBlendMode(1, 4, 5, 0);
            draw2dFillRect(topLeft, bottomRight, layer, &colour.r);
            setBlendMode(type, source, destination, logicOp);
        }
    }
}

// ---- cGUISoundWidget ----

REFLECT_REGISTER_PROPERTY(cGUISoundWidget)

REFLECT_SAVE(cGUISoundWidget)

REFLECT_CREATE(cGUISoundWidget)

REFLECT_ISKINDOF(cGUISoundWidget, cGUIWidget)

REFLECT_RESOLVE(cGUISoundWidget, cGUIWidget)

REFLECT_GET_CLASS(cGUISoundWidget)

REFLECT_PROPERTIES(cGUISoundWidget, cGUIWidget)

extern "C" void guiSoundWidgetClearHandle(void*, cGUISoundWidget* widget) {
    if (widget) {
        widget->mHandle = 0;
    }
}

void cGUISoundWidget::onOpen(void* context) {
    lua_State* L = (lua_State*)context;
    if (mpSoundBase) {
        f32 pitch = 1.0f;
        sVector4 position(0.0f, 0.0f, 0.0f, 0.0f);
        mHandle = soundPlay(mpSoundBase, 'GUI0', 0, &position, guiSoundWidgetClearHandle, (int)this, 0, 0);
        if (mpPitch) {
            pitch = mpPitch->getValue(L);
        }
        soundVoiceSetPitch(mHandle, pitch);
    }
}

void cGUISoundWidget::onClose(void*) {
    if (mbStopOnPageClose && mpSoundBase && mHandle) {
        soundHandleReleaseMutingUnlooped(&mHandle);
        mHandle = 0;
    }
}

cGUISoundWidget::~cGUISoundWidget() {}

REFLECT_STATICS(cGUISoundWidget, cGUIWidget, cGUISoundWidget::create, cTypeLink("cGUIWidget"))

REFLECT_REGISTRAR(cGUISoundWidgetRegistrar, sGUISoundWidgetRegistrar)

inline cGUISoundWidgetRegistrar::cGUISoundWidgetRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUISoundWidget, "cSoundBase", mpSoundBase, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGUISoundWidget, "eBoolean", mbStopOnPageClose, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUISoundWidget, "cGUIMetaNumber", mpPitch, 1, 4);
}
