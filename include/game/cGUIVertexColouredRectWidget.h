// Reflected class. A rectangle with a colour at each corner.
#ifndef GAME_CGUIVERTEXCOLOUREDRECTWIDGET_H
#define GAME_CGUIVERTEXCOLOUREDRECTWIDGET_H

#include "game/cGUIRectWidget.h"

class cGUIMetaColour;
class cTypeList;
struct sGUIVertexColourState;

class cGUIVertexColouredRectWidget : public cGUIRectWidget {
public:
    REFLECT_DECLARE(cGUIVertexColouredRectWidget)
    REFLECT_DECLARE_SUPER(cGUIVertexColouredRectWidget)
    // Inlined in both factories: the four stores after the rectangle widget's own, after its vptr.
    cGUIVertexColouredRectWidget() : mpTLColour(0), mpTRColour(0), mpBRColour(0), mpBLColour(0) {}
    virtual ~cGUIVertexColouredRectWidget();
    static cTypeList sBaseTypes;
    virtual void onRender(void*);                     // evaluates the state and draws the rectangle

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);
    void evaluate(lua_State*, sGUIVertexColourState*);     // the rectangle and the four colours
    void draw(sGUIVertexColourState*);              // draws the rectangle in the white texture

  cGUIMetaColour* mpTLColour;          // properties mpTLColour .. mpBLColour
  cGUIMetaColour* mpTRColour;
  cGUIMetaColour* mpBRColour;
  cGUIMetaColour* mpBLColour;
};

#endif
