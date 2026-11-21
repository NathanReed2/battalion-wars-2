// A texture the frontend scripts open, draw and close (OpenTexture, RenderTexture, CloseTexture) from a Lua table.
#ifndef GAME_CFRONTENDTEXTURE_H
#define GAME_CFRONTENDTEXTURE_H

#include "game/cFrontendRect.h"

struct lua_State;
struct sGUIRectState;

class cFrontendTexture : public cFrontendRect {
public:
    cFrontendTexture();
    virtual ~cFrontendTexture();
    virtual void open(lua_State* L);                // makes the sprite object of the named texture
    virtual void render(lua_State* L);
    virtual void close(lua_State* L);               // frees it

    void readState(lua_State* L, sGUIRectState* state);     // the Lua table's fields
    void draw(sGUIRectState* state);                // draws the rectangle (the widget's draw without a shear)
    void setSprite(lua_State*, const char*);        // makes the object of the texture called that, unless the state has one
};

#endif
