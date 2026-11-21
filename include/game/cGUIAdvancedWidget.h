// Reflected class. A widget that owns child widgets and passes its
// state down to them; cGUICustomWidget and cGUIListBoxWidget derive from it.
#ifndef GAME_CGUIADVANCEDWIDGET_H
#define GAME_CGUIADVANCEDWIDGET_H

#include "game/cGUIWidget.h"

class cTypeList;

class cGUIAdvancedWidget : public cGUIWidget {
public:
    REFLECT_DECLARE(cGUIAdvancedWidget)
    REFLECT_DECLARE_SUPER(cGUIAdvancedWidget)
    cGUIAdvancedWidget() : mChildCount(0), mpChildren(0) {}
    virtual void onLevelLoaded();
    virtual void onPropertyChanged(const cFxString&, int);
    virtual void onOpen(void*);
    virtual void onUpdate(void*);
    virtual void onRender(void*);
    virtual void onClose(void*);
    virtual void renderOffscreen(void*);
    virtual int handlePointer(void*);
    virtual void setChildrenParent();                          // the children's parent is this widget

    static cTypeList sBaseTypes;

    // The children are cGUIWidget pointers, a null entry is skipped (every loop tests it).
  u32 mChildCount;                     // cGUICustomWidget sets 8
  cGUIWidget** mpChildren;
};

#endif
