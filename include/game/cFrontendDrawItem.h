// Abstract base of the objects the frontend scripts open, draw and close. Derived:
// cFrontendSprite (sprite, cGUISpriteWidget), cFrontendTextBox (text, cGUITextBoxWidget),
// cFrontendRect (rectangle, cFrontendDrawItem). The constructor and destructor belong to cFrontendDrawItem.
#ifndef GAME_CFRONTENDDRAWITEM_H
#define GAME_CFRONTENDDRAWITEM_H

#include "game/cGUIBase.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"

struct lua_State;

class cFrontendDrawItem : public cGUIBase {
public:
    cFrontendDrawItem();
    virtual ~cFrontendDrawItem();
    virtual void open(lua_State*) = 0;              // OpenSprite / OpenText
    virtual void update() = 0;                       // empty in both derived classes
    virtual void render(lua_State*) = 0;            // RenderSprite / RenderText
    virtual void close(lua_State*) = 0;             // CloseSprite

  sVec2 mPos;                          // added to the position the script gives
  sU8Color mColour;                    // multiplied into the script's colour
  u16 mFlags;
};

#endif
