// cGUIDialogBox1Widget: reflection, factory, constructor and the static initialiser with the property table.
#include "game/cGUIDialogBox1Widget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cGUIButtonWidget.h"
#include "game/cGUITextBoxWidget.h"

// cGUIDialogBox1Widget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIDialogBox1Widget)
REFLECT_REGISTER_PROPERTY(cGUIDialogBox1Widget)
REFLECT_SUPER_PROPERTIES(cGUIDialogBox1Widget)
REFLECT_SAVE(cGUIDialogBox1Widget)

REFLECT_FACTORY(cGUIDialogBox1Widget)

// cGUIDialogBox1Widget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIDialogBox1Widget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUIDialogBox1Widget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUIDialogBox1Widget)
REFLECT_PROPERTIES(cGUIDialogBox1Widget, cGUIAdvancedWidget)

cGUIDialogBox1Widget::cGUIDialogBox1Widget()
    : mpBackground(0), mpTitle(0), mpMessage(0), mpButton(0) {
    mChildCount = 4;
    mpChildren = (cGUIWidget**)&mpBackground;
}

// ---- reflection statics and the property table ----
REFLECT_STATICS(cGUIDialogBox1Widget, cGUIAdvancedWidget, cGUIDialogBox1Widget::create, cTypeLink("cGUITextureWidget") | cTypeLink("cGUITextBoxWidget") | cTypeLink("cGUIButtonWidget"))

REFLECT_REGISTRAR(cGUIDialogBox1WidgetRegistrar, sDialogBox1Properties)

inline cGUIDialogBox1WidgetRegistrar::cGUIDialogBox1WidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), cFxStringBuf("GUIWidget properties"), &cGUIDialogBox1Widget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox1Widget, "cGUIWidget", mpBackground, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox1Widget, "cGUITextBoxWidget", mpTitle, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox1Widget, "cGUITextBoxWidget", mpMessage, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIDialogBox1Widget, "cGUIButtonWidget", mpButton, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
