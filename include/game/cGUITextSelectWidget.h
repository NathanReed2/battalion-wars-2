// Reflected class. A text with a previous and a next button: the
// text list (mpTextList) is one string of items, each started by the string's first character; the buttons move to the
// neighbouring item and show it in mpText. Members from the property table, the
// constructor and the button handler.
#ifndef GAME_CGUITEXTSELECTWIDGET_H
#define GAME_CGUITEXTSELECTWIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cFxStringBuf;

class cTypeList;
class cGUIButtonWidget;
class cGUITextBoxWidget;
class cGUIMetaString;

class cGUITextSelectWidget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUITextSelectWidget)
    REFLECT_DECLARE_SUPER(cGUITextSelectWidget)
    cGUITextSelectWidget();
    virtual ~cGUITextSelectWidget() {}
    virtual void onChildEvent(void*, cGUIWidget*, int);   // event 7 of a button (context, child, event kind)

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);     // same code, not referenced

    static cTypeList sBaseTypes;

  cGUITextBoxWidget* mpText;          // property mpText
  cGUIButtonWidget* mpButtonPrevious; // property mpButtonPrevious
  cGUIButtonWidget* mpButtonNext;     // property mpButtonNext
  cGUIMetaString* mpTextList;         // property mpTextList
  int mItemStart;                      // position of the shown item's first character in the list (the item marker)
  u32 mSelectedIndex;                 // property mSelectedIndex (sUInt32): the number of the shown item
};

extern "C" {
void textSelectWidgetShowNextItem(cGUITextSelectWidget* self, const cFxStringBuf* list);
void textSelectWidgetShowPreviousItem(cGUITextSelectWidget* self, const cFxStringBuf* list);
}

#endif
