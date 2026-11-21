// Reflected class. A widget that draws a text; the list box
// uses four rows of them as its columns. The members are its registered properties.
#ifndef GAME_CGUITEXTBOXWIDGET_H
#define GAME_CGUITEXTBOXWIDGET_H

#include "game/cGUIWidget.h"
#include "game/cObjectCreateArgs.h"
#include "game/cFxStringBuf.h"

class cGUIMetaString;
class cGUIMetaVector;
class cGUIMetaNumber;

class cGUITextBoxWidget : public cGUIWidget {
public:
    REFLECT_DECLARE(cGUITextBoxWidget)
    REFLECT_DECLARE_SUPER(cGUITextBoxWidget)
    static cTypeList sBaseTypes;
    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);         // same code, not referenced

    cGUITextBoxWidget();
    virtual ~cGUITextBoxWidget();
    virtual void onRender(void*);                     // evaluates the state and draws the text
    virtual void setText(const cFxStringBuf*);       // the text the widget shows instead of mpText's

  cGUIMetaString* mpText;              // properties
  cGUIMetaVector* mpSize;
  cGUIMetaNumber* mpFont;
  cGUIMetaNumber* mpKerning;
  cGUIMetaNumber* mpLeading;
  cFxStringBuf mText;                  // set by setText; drawn when it is not empty
  int meStyle;                         // property meStyle (eGUIJustification)
};

#endif
