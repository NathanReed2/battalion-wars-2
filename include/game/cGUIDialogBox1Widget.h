// Reflected class. A dialog box: its child widgets are its properties
// (background, title, message, buttons); the base's child array points at the first of them. Members from the property
// table and the constructor.
#ifndef GAME_CCGUIDIALOGBOX1WIDGET_H
#define GAME_CCGUIDIALOGBOX1WIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class cGUIButtonWidget;
class cGUITextBoxWidget;

class cGUIDialogBox1Widget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUIDialogBox1Widget)
    REFLECT_DECLARE_SUPER(cGUIDialogBox1Widget)
    cGUIDialogBox1Widget();
    virtual ~cGUIDialogBox1Widget() {}

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);     // same code, not referenced

    static cTypeList sBaseTypes;

  cGUIWidget* mpBackground;   // property mpBackground
  cGUITextBoxWidget* mpTitle;   // property mpTitle
  cGUITextBoxWidget* mpMessage;   // property mpMessage
  cGUIButtonWidget* mpButton;   // property mpButton
};

#endif
