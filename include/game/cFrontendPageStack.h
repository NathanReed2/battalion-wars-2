// The front end's page stack: the GUI pages by name, the script's current page
// ("FrontendCurrentPage" in the Lua registry, "NextPage" in the globals) and the menu input. A page is a table of Lua
// functions behind a cGUIPage; the stack forwards the frame's events to the current page's widget.
#ifndef GAME_CFRONTENDPAGESTACK_H
#define GAME_CFRONTENDPAGESTACK_H

#include "game/gtypes.h"
#include "game/cObjectId.h"
#include "game/cFxString8.h"

struct lua_State;
class cGUIControllerBlip;
class cGUIPage;

// A registered page: its name and the page widget (200 of them).
struct sFrontendPageEntry {
  cFxString8* mpName;
  cGUIPage* mpPage;
};

// One button of a player view (indexed by the button code): the analog value and the pressed flag.
struct sViewButton {
  f32 mValue;
  u8 mDown;
  u8 pad_5[7];
};

class cFrontendPageStack {
public:
    enum { kMaxPages = 200, kActions = 12 };

    cFrontendPageStack();
    void open(lua_State* L);                                    // opens the page the table at 1 describes
    void startWidget(lua_State* L, cObjectId id, bool exclusive);
    void stopWidget(lua_State* L, cObjectId id);
    void update(bool paused, f32 time);
    void renderScene();
    void draw();
    void close(lua_State* L);
    void setCurrentTable(lua_State* L);
    void addPage(cGUIPage* page);
    void selectPage(lua_State* L);
    void init();
    void shutdown();
    void bindButtons();
    bool pollChord();
    bool pollButton(int action);
    void pollInput();

  cGUIControllerBlip* mpBlip;                      // a short rumble the page can ask for; stopped when a page opens or closes
  lua_State* mpL;                                  // the script state that holds FrontendCurrentPage
  sFrontendPageEntry* mpPages;
  sFrontendPageEntry* mpCurrent;                   // the entry named by NextPage
  int mPageCount;
  s32 mAction;                                     // this frame's menu input: the action, | 0x10000000 held, | 0x20000000 released
  sViewButton* mpButtons[kActions];                // by action: the player view's button state (0 is unused)
};

extern cFrontendPageStack gFrontendPageStack;

#endif
