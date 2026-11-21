// Reflected class. A GUI widget that plays a sound
// when its page opens (onOpen) and stops it when the page closes (onClose).
#ifndef GAME_CGUISOUNDWIDGET_H
#define GAME_CGUISOUNDWIDGET_H

#include "game/cGUIWidget.h"

class cGUIPageCursor;
class cGUIPageFade;
struct lua_State;

struct cWiiFriend;

class cTypeList;
class cSoundBase;
class cGUIMetaNumber;
struct cObjectCreateArgs;

class cGUISoundWidget : public cGUIWidget {
public:
    REFLECT_DECLARE(cGUISoundWidget)
    // Inlined in create.
    cGUISoundWidget() : mpSoundBase(0), mbStopOnPageClose(1), mpPitch(0), mHandle(0) {}
    virtual ~cGUISoundWidget();
    static cTypeList sBaseTypes;
    static cReflect* create(const cObjectCreateArgs*);
    virtual void onOpen(void*);                     // starts the sound
    virtual void onClose(void*);                     // stops it

  cSoundBase* mpSoundBase;             // property mpSoundBase
  int mbStopOnPageClose;               // property mbStopOnPageClose (eBoolean)
  cGUIMetaNumber* mpPitch;             // property mpPitch
  u32 mHandle;                         // the voice; the sound's callback clears it
};

extern "C" {
void guiSetCursorState(u32 state);  // (script_calls.h)
u16 wiiFriendGetStat(cWiiFriend* record, int level, int category);
void wiiFriendAdjustStat(cWiiFriend* record, int level, int category, int increment);
void wiiFriendClear(cWiiFriend* record);
void wiiFriendSetIdAndName(cWiiFriend* record, u64 id, const wchar_t* name);
void wiiFriendSetName(cWiiFriend* record, const wchar_t* name);  // 8 characters
void guiCloseCursorSprites(cGUIPageCursor* self, lua_State* L);
void guiDrawCursorSprite(cGUIPageCursor* self, lua_State* L);
void guiDrawFadeColour(cGUIPageFade*, lua_State* L);
void guiOpenCursorSprites(cGUIPageCursor* self, lua_State* L);
void guiUpdateCursorPointer(cGUIPageCursor*, lua_State*);
}

#endif
