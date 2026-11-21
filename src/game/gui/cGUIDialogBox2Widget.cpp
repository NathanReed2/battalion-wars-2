// cGUIDialogBox2Widget: reflection, factory, constructor and the static initialiser with the property table.
#include "game/cGUIDialogBox2Widget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cGUIButtonWidget.h"
#include "game/cGUITextBoxWidget.h"

// cGUIDialogBox2Widget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIDialogBox2Widget)
REFLECT_REGISTER_PROPERTY(cGUIDialogBox2Widget)
REFLECT_SUPER_PROPERTIES(cGUIDialogBox2Widget)
REFLECT_SAVE(cGUIDialogBox2Widget)

REFLECT_FACTORY(cGUIDialogBox2Widget)

// cGUIDialogBox2Widget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIDialogBox2Widget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUIDialogBox2Widget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUIDialogBox2Widget)
REFLECT_PROPERTIES(cGUIDialogBox2Widget, cGUIAdvancedWidget)

cGUIDialogBox2Widget::cGUIDialogBox2Widget()
    : mpBackground(0), mpTitle(0), mpMessage(0), mpButton1(0), mpButton2(0) {
    mChildCount = 5;
    mpChildren = (cGUIWidget**)&mpBackground;
}

// ---- reflection statics and the property table ----
REFLECT_STATICS(cGUIDialogBox2Widget, cGUIAdvancedWidget, cGUIDialogBox2Widget::create, cTypeLink("cGUITextureWidget") | cTypeLink("cGUITextBoxWidget") | cTypeLink("cGUIButtonWidget"))

REFLECT_REGISTRAR(cGUIDialogBox2WidgetRegistrar, sDialogBox2Properties)

inline cGUIDialogBox2WidgetRegistrar::cGUIDialogBox2WidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), cFxStringBuf("GUIWidget properties"), &cGUIDialogBox2Widget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox2Widget, "cGUIWidget", mpBackground, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox2Widget, "cGUITextBoxWidget", mpTitle, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox2Widget, "cGUITextBoxWidget", mpMessage, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox2Widget, "cGUIButtonWidget", mpButton1, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox2Widget, "cGUIButtonWidget", mpButton2, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
