// A filled rectangle the frontend scripts draw (RenderRect): the Lua table at the top of the stack gives its fields.
// Derives from cFrontendDrawItem; the texture command cFrontendTexture derives from this.
#ifndef GAME_CFRONTENDRECT_H
#define GAME_CFRONTENDRECT_H

#include "game/gtypes.h"
#include "game/cFrontendDrawItem.h"

struct lua_State;
struct sGUIShapeState;

class cFrontendRect : public cFrontendDrawItem {
public:
    cFrontendRect();
    virtual ~cFrontendRect();
    virtual void open(lua_State*);      // nothing here, the sprite and texture commands open their object
    virtual void update();               // nothing
    virtual void render(lua_State*);    // reads the script's table into a state and draws it
    virtual void close(lua_State*);     // nothing here
    void readState(lua_State*, sGUIShapeState*);   // the Lua table fields
    void draw(sGUIShapeState*);         // fills the rectangle (this is not read)
};

#endif
