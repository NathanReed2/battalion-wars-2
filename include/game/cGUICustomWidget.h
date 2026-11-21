// Reflected class. A widget that holds up to eight child widgets.
#ifndef GAME_CGUICUSTOMWIDGET_H
#define GAME_CGUICUSTOMWIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;

class cGUICustomWidget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUICustomWidget)
    REFLECT_DECLARE_SUPER(cGUICustomWidget)
    cGUICustomWidget();
    virtual ~cGUICustomWidget() {}

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);      // same code, not referenced

    static cTypeList sBaseTypes;

  cGUIWidget* mWidgetArray[8];         // property mWidgetArray (cGUIWidget, 8 elements)
};

#endif
