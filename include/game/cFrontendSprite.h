// A sprite the frontend scripts open, draw and close (OpenSprite, RenderSprite, CloseSprite) from a Lua table.
#ifndef GAME_CFRONTENDSPRITE_H
#define GAME_CFRONTENDSPRITE_H

#include "game/cFrontendDrawItem.h"

struct lua_State;
struct sGUISpriteState;

class cFrontendSprite : public cFrontendDrawItem {
public:
    cFrontendSprite();
    virtual ~cFrontendSprite();
    virtual void open(lua_State*);                  // the sprite an object id names starts again
    virtual void update();                           // empty
    virtual void render(lua_State*);
    virtual void close(lua_State*);
    virtual void draw(sGUISpriteState*);            // the class's own

  f32 mAngle;                          // degrees, added to the script's angle
};

#endif
