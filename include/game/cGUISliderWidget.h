// Reflected class.
#ifndef GAME_CGUISLIDERWIDGET_H
#define GAME_CGUISLIDERWIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cObjectCreateArgs.h"

class cSprite;
class cGUISpriteWidget;
class cGUIMetaNumber;
class cTypeList;

class cGUISliderWidget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUISliderWidget)
    REFLECT_DECLARE_SUPER(cGUISliderWidget)
    cGUISliderWidget();
    virtual ~cGUISliderWidget();
    virtual void onOpen(void*);                                 // the button is released
    virtual void onUpdate(void*);                                 // puts the cursor where the position is
    virtual void onChildEvent(void*, cGUIWidget*, int);               // a child's event (the buttons and the range)

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);         // same code, not referenced
    static cTypeList sBaseTypes;

    void setMaximum(int);                                       // mMaximum, mPosition held at it
    void step(cGUIWidget*);                                     // the button or the range that was pressed
    void pageVertical();                                        // the pointer is above / below the cursor
    void pageHorizontal();                                      // the pointer is left / right of the cursor
    void pageToPointer();                                       // by orientation, else by where the cursor lies in the range
    void placeCursorX();
    void placeCursorY();

    // mPosition is read as the list's top item by, mPage is set by to the list's line count - 1.
  cGUISpriteWidget* mButtonMore;                   // property mButtonMore: step +1
  cGUISpriteWidget* mButtonLess;                   // property mButtonLess: step -1
  cGUISpriteWidget* mRange;                        // property mRange: the track the cursor moves
  cGUISpriteWidget* mCursor;                       // property mCursor
  int mPosition;                                   // property mValue
  int mMaximum;                                    // property mMaxValue
  int mPage;                                       // property mRangeStep: the change of a click in the range
  cGUIMetaNumber* mpDelay;                         // property mpDelay: seconds before a held button repeats (0.2 without one)
  cGUIMetaNumber* mpRepeat;                        // property mpRepeat: seconds between repeats (0.1 without one)
  int meOrientation;                               // property meOrientation (eGUIOrientation: 0 none, 1 horizontal, 2 vertical)
  f32 mPressTime;                                  // gGameFrame (the frame counter) at the last press or repeat
  u8 mHeld;                                        // a button is held
  u8 mRepeating;                                   // the first repeat has passed
};

#endif
