// A text box the frontend scripts draw (RenderTextBox) from the Lua table at the top of the stack.
#ifndef GAME_CFRONTENDTEXTBOX_H
#define GAME_CFRONTENDTEXTBOX_H

#include "game/cFrontendDrawItem.h"

struct lua_State;

class cFrontendTextBox : public cFrontendDrawItem {
public:
    cFrontendTextBox();
    virtual ~cFrontendTextBox();
    virtual void open(lua_State*);                  // empty
    virtual void update();                           // empty
    virtual void render(lua_State*);
    virtual void close(lua_State*);                 // empty
};

#endif
