// cGUIDialogBox3Widget: reflection, factory, constructor and the static initialiser with the property table.
#include "game/cGUIDialogBox3Widget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cGUIButtonWidget.h"
#include "game/cGUITextBoxWidget.h"

// cGUIDialogBox3Widget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIDialogBox3Widget)
REFLECT_REGISTER_PROPERTY(cGUIDialogBox3Widget)
REFLECT_SUPER_PROPERTIES(cGUIDialogBox3Widget)
REFLECT_SAVE(cGUIDialogBox3Widget)

REFLECT_FACTORY(cGUIDialogBox3Widget)

// cGUIDialogBox3Widget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIDialogBox3Widget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUIDialogBox3Widget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUIDialogBox3Widget)
REFLECT_PROPERTIES(cGUIDialogBox3Widget, cGUIAdvancedWidget)

cGUIDialogBox3Widget::cGUIDialogBox3Widget()
    : mpBackground(0), mpTitle(0), mpMessage(0), mpButton1(0), mpButton2(0), mpButton3(0) {
    mChildCount = 6;
    mpChildren = (cGUIWidget**)&mpBackground;
}

// ---- reflection statics and the property table ----
REFLECT_STATICS(cGUIDialogBox3Widget, cGUIAdvancedWidget, cGUIDialogBox3Widget::create, cTypeLink("cGUITextureWidget") | cTypeLink("cGUITextBoxWidget") | cTypeLink("cGUIButtonWidget") | cTypeLink("cGUICustomWidget"))

REFLECT_REGISTRAR(cGUIDialogBox3WidgetRegistrar, sDialogBox3Properties)

inline cGUIDialogBox3WidgetRegistrar::cGUIDialogBox3WidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), cFxStringBuf("GUIWidget properties"), &cGUIDialogBox3Widget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox3Widget, "cGUIWidget", mpBackground, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox3Widget, "cGUITextBoxWidget", mpTitle, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox3Widget, "cGUITextBoxWidget", mpMessage, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox3Widget, "cGUIButtonWidget", mpButton1, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox3Widget, "cGUIButtonWidget", mpButton2, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox3Widget, "cGUIButtonWidget", mpButton3, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
