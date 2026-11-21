// cGUITextSelectWidget: reflection, factory, constructor, the previous / next buttons and the static initialiser with
// the property table.
#include "game/cGUITextSelectWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cGUIButtonWidget.h"
#include "game/cGUITextBoxWidget.h"
#include "game/cGUIMetaString.h"
#include "game/fxString.h"

// cGUITextSelectWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUITextSelectWidget)
REFLECT_REGISTER_PROPERTY(cGUITextSelectWidget)
REFLECT_SUPER_PROPERTIES(cGUITextSelectWidget)
REFLECT_SAVE(cGUITextSelectWidget)

REFLECT_FACTORY(cGUITextSelectWidget)

// cGUITextSelectWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUITextSelectWidget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUITextSelectWidget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUITextSelectWidget)
REFLECT_PROPERTIES(cGUITextSelectWidget, cGUIAdvancedWidget)

cGUITextSelectWidget::cGUITextSelectWidget()
    : mpText(0), mpButtonPrevious(0), mpButtonNext(0), mpTextList(0), mItemStart(0), mSelectedIndex(0) {
    mChildCount = 3;
    mpChildren = (cGUIWidget**)&mpText;
}

// The empty cases 8 and 9 are handled with the others.
// a button's event 7 moves to the previous or the next item of the list
void cGUITextSelectWidget::onChildEvent(void* context, cGUIWidget* child, int event) {
    cFxStringBuf list = mpTextList->getValue((lua_State*)context);
    switch (event) {
    case 7:
        if (child == mpButtonPrevious) {
            textSelectWidgetShowPreviousItem(this, &list);
        } else if (child == mpButtonNext) {
            textSelectWidgetShowNextItem(this, &list);
        }
        break;
    case 8:
    case 9:
        break;
    }
}

// the shown item's start
static inline int itemStartOf(const cGUITextSelectWidget* widget) {
    return widget->mItemStart;
}

void textSelectWidgetShowPreviousItem(cGUITextSelectWidget* self, const cFxStringBuf* list) {
    int i = self->mItemStart;
    int end = itemStartOf(self);
    u16 marker = list->chars()[0];
    while (--i >= 0) {
        if (marker == list->chars()[i]) {
            {
                cFxStringBuf item = fxStringBufSubstring(*list, i + 1, end);
                self->mpText->setText(&item);
            }
            self->mItemStart = i;
            self->mSelectedIndex--;
            break;
        }
    }
}

void textSelectWidgetShowNextItem(cGUITextSelectWidget* self, const cFxStringBuf* list) {
    int length = list->length();
    int i = self->mItemStart;
    u16 marker = list->chars()[0];
    while (++i < length) {
        if (marker == list->chars()[i]) {
            int end = i;
            while (++end < length) {
                if (marker == list->chars()[end]) {
                    break;
                }
            }
            {
                cFxStringBuf item = fxStringBufSubstring(*list, i + 1, end);
                self->mpText->setText(&item);
            }
            self->mItemStart = i;
            self->mSelectedIndex++;
            break;
        }
    }
}

// ---- reflection statics and the property table ----
REFLECT_STATICS(cGUITextSelectWidget, cGUIAdvancedWidget, cGUITextSelectWidget::create, cTypeLink("cGUITextBoxWidget") | cTypeLink("cGUIButtonWidget") | cTypeLink("cGUIMetaString"))

REFLECT_REGISTRAR(cGUITextSelectWidgetRegistrar, sTextSelectProperties)

inline cGUITextSelectWidgetRegistrar::cGUITextSelectWidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), cFxStringBuf("GUIWidget properties"), &cGUITextSelectWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextSelectWidget, "cGUITextBoxWidget", mpText, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextSelectWidget, "cGUIButtonWidget", mpButtonPrevious, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextSelectWidget, "cGUIButtonWidget", mpButtonNext, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextSelectWidget, "cGUIMetaString", mpTextList, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cGUITextSelectWidget, "sUInt32", mSelectedIndex, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
