// Reflected class. A dialog box: its child widgets are its properties
// (background, title, message, buttons); the base's child array points at the first of them. Members from the property
// table and the constructor.
#ifndef GAME_CCGUIDIALOGBOX2WIDGET_H
#define GAME_CCGUIDIALOGBOX2WIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class cGUIButtonWidget;
class cGUITextBoxWidget;

class cGUIDialogBox2Widget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUIDialogBox2Widget)
    REFLECT_DECLARE_SUPER(cGUIDialogBox2Widget)
    cGUIDialogBox2Widget();
    virtual ~cGUIDialogBox2Widget() {}

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);     // same code, not referenced

    static cTypeList sBaseTypes;

  cGUIWidget* mpBackground;   // property mpBackground
  cGUITextBoxWidget* mpTitle;   // property mpTitle
  cGUITextBoxWidget* mpMessage;   // property mpMessage
  cGUIButtonWidget* mpButton1;   // property mpButton1
  cGUIButtonWidget* mpButton2;   // property mpButton2
};

#endif
