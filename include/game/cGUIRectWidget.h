// Reflected class.
#ifndef GAME_CGUIRECTWIDGET_H
#define GAME_CGUIRECTWIDGET_H

#include "game/cGUIWidget.h"
#include "game/cObjectCreateArgs.h"

class cGUIMetaVector;
class cTypeList;
struct sGUIShapeState;

class cGUIRectWidget : public cGUIWidget {
public:
    REFLECT_DECLARE(cGUIRectWidget)
    REFLECT_DECLARE_SUPER(cGUIRectWidget)
    // Inlined in the texture widget's factories: the two stores after the widget's own, before its vptr.
    cGUIRectWidget() : mpSize(0), mpShear(0) {}
    virtual ~cGUIRectWidget() {}                    // inlined in the texture widget's destructor

    static cTypeList sBaseTypes;
    virtual void onRender(void*);                     // evaluates the state and draws the rectangle

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);
    void evaluate(lua_State*, sGUIShapeState*);     // the size and the shear of the rectangle
    void draw(sGUIShapeState*);                     // draws the rectangle in the white texture

  cGUIMetaVector* mpSize;              // property mpSize
  cGUIMetaVector* mpShear;             // property mpShear
};

#endif
