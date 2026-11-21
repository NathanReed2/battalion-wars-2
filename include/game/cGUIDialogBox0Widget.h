// Reflected class. A dialog box: its child widgets are its properties
// (background, title, message); the base's child array points at the first of them. Members from the property
// table and the constructor.
#ifndef GAME_CCGUIDIALOGBOX0WIDGET_H
#define GAME_CCGUIDIALOGBOX0WIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class cGUITextBoxWidget;

class cGUIDialogBox0Widget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUIDialogBox0Widget)
    REFLECT_DECLARE_SUPER(cGUIDialogBox0Widget)
    cGUIDialogBox0Widget();
    virtual ~cGUIDialogBox0Widget() {}

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);     // same code, not referenced

    static cTypeList sBaseTypes;

  cGUIWidget* mpBackground;   // property mpBackground
  cGUITextBoxWidget* mpTitle;   // property mpTitle
  cGUITextBoxWidget* mpMessage;   // property mpMessage
};

#endif
