// cGUIDialogBox0Widget: reflection, factory, constructor and the static initialiser with the property table.
#include "game/cGUIDialogBox0Widget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cGUITextBoxWidget.h"

// cGUIDialogBox0Widget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIDialogBox0Widget)
REFLECT_REGISTER_PROPERTY(cGUIDialogBox0Widget)
REFLECT_SUPER_PROPERTIES(cGUIDialogBox0Widget)
REFLECT_SAVE(cGUIDialogBox0Widget)

REFLECT_FACTORY(cGUIDialogBox0Widget)

// cGUIDialogBox0Widget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIDialogBox0Widget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUIDialogBox0Widget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUIDialogBox0Widget)
REFLECT_PROPERTIES(cGUIDialogBox0Widget, cGUIAdvancedWidget)

cGUIDialogBox0Widget::cGUIDialogBox0Widget()
    : mpBackground(0), mpTitle(0), mpMessage(0) {
    mChildCount = 3;
    mpChildren = (cGUIWidget**)&mpBackground;
}

// ---- reflection statics and the property table ----
REFLECT_STATICS(cGUIDialogBox0Widget, cGUIAdvancedWidget, cGUIDialogBox0Widget::create, cTypeLink("cGUITextureWidget") | cTypeLink("cGUITextBoxWidget"))

REFLECT_REGISTRAR(cGUIDialogBox0WidgetRegistrar, sDialogBox0Properties)

inline cGUIDialogBox0WidgetRegistrar::cGUIDialogBox0WidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), cFxStringBuf("GUIWidget properties"), &cGUIDialogBox0Widget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox0Widget, "cGUIWidget", mpBackground, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox0Widget, "cGUITextBoxWidget", mpTitle, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox0Widget, "cGUITextBoxWidget", mpMessage, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
