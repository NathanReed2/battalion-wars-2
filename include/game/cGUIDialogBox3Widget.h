// Reflected class. A dialog box like cGUIDialogBox2Widget with a
// third button: its child widgets are its properties; the base's child array points at the first of them. Members
// the property table and the constructor.
#ifndef GAME_CGUIDIALOGBOX3WIDGET_H
#define GAME_CGUIDIALOGBOX3WIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class cGUIButtonWidget;
class cGUITextBoxWidget;

class cGUIDialogBox3Widget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUIDialogBox3Widget)
    REFLECT_DECLARE_SUPER(cGUIDialogBox3Widget)
    cGUIDialogBox3Widget();
    virtual ~cGUIDialogBox3Widget() {}

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);     // same code, not referenced

    static cTypeList sBaseTypes;

  cGUIWidget* mpBackground;   // property mpBackground
  cGUITextBoxWidget* mpTitle;   // property mpTitle
  cGUITextBoxWidget* mpMessage;   // property mpMessage
  cGUIButtonWidget* mpButton1;   // property mpButton1
  cGUIButtonWidget* mpButton2;   // property mpButton2
  cGUIButtonWidget* mpButton3;   // property mpButton3
};

#endif
