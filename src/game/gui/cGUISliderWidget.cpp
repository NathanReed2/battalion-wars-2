// The slider widget (cGUISliderWidget: reflection, constructor, the held-button repeat, cursor placement, destructor,
// static initialiser with the property table), after the destructors of two members of cGUIPage.
#include "game/cGUISliderWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cGUISpriteWidget.h"
#include "game/cGUIMetaNumber.h"
#include "game/cGUIBase.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"

extern u32 gGameFrame;                            // the frame counter
extern f32 gMeasuredFps;                            // scales the repeat times (seconds) to frame counts
extern u8 gWideScreen;                             // wide screen

// The deleting destructors of two empty classes of cGUIPage's members. Their vtables belong to cGUIPage;
// the declared-only virtual first keeps the compiler from emitting one here.
class cGUIPageCursor : public cGUIBase {
public:
    virtual void pinVtable();
    virtual ~cGUIPageCursor();
};

class cGUIPageFade : public cGUIBase {
public:
    virtual void pinVtable();
    virtual ~cGUIPageFade();
};

cGUIPageCursor::~cGUIPageCursor() {}

cGUIPageFade::~cGUIPageFade() {}

// cGUISliderWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUISliderWidget)
REFLECT_REGISTER_PROPERTY(cGUISliderWidget)
REFLECT_SUPER_PROPERTIES(cGUISliderWidget)
REFLECT_SAVE(cGUISliderWidget)

REFLECT_FACTORY(cGUISliderWidget)

// cGUISliderWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUISliderWidget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUISliderWidget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUISliderWidget)
REFLECT_PROPERTIES(cGUISliderWidget, cGUIAdvancedWidget)

cGUISliderWidget::cGUISliderWidget()
    : mButtonMore(0), mButtonLess(0), mRange(0), mCursor(0), mPosition(0), mMaximum(0), mPage(10), mpDelay(0),
      mpRepeat(0), meOrientation(0) {
    mChildCount = 4;
    mpChildren = (cGUIWidget**)&mButtonMore;
}

void cGUISliderWidget::setMaximum(int maximum) {
    mMaximum = maximum;
    if (mPosition > maximum) {
        mPosition = maximum;
    }
}

void cGUISliderWidget::step(cGUIWidget* sender) {
    if (sender == (cGUIWidget*)mButtonMore) {
        mPosition++;
    } else if (sender == (cGUIWidget*)mButtonLess) {
        mPosition--;
    } else if (sender == (cGUIWidget*)mRange) {
        pageToPointer();
    }
}

// a held button repeats after mpDelay, then every mpRepeat; the position stays in 0..mMaximum
void cGUISliderWidget::onChildEvent(void* context, cGUIWidget* sender, int event) {
    switch (event) {
    case 7: {
        u32 now = gGameFrame;
        mPressTime = (f32)now;
        mHeld = 1;
        mRepeating = 0;
        step(sender);
        break;
    }
    case 8:
        if (mHeld) {
            f32 wait;
            if (mRepeating) {
                wait = 0.1f;
                if (mpRepeat) {
                    wait = mpRepeat->getValue((lua_State*)context);
                }
                wait *= gMeasuredFps;
            } else {
                wait = 0.2f;
                if (mpDelay) {
                    wait = mpDelay->getValue((lua_State*)context);
                }
                wait *= gMeasuredFps;
            }
            u32 now = gGameFrame;
            if ((f32)now > mPressTime + wait) {
                mRepeating = 1;
                mPressTime = (f32)now;
                step(sender);
            }
        }
        break;
    case 9:
        mRepeating = 0;
        mHeld = 0;
        break;
    }
    if (mPosition < 0) {
        mPosition = 0;
    } else if (mPosition > mMaximum) {
        mPosition = mMaximum;
    }
    if (mpParent) {
        mpParent->onChildEvent(context, this, event);
    }
}

void cGUISliderWidget::pageVertical() {
    const sVec2& pointer = gPointerPosition;
    if (pointer.y < mCursor->mBounds.min.y) {
        mPosition -= mPage;
    } else if (pointer.y > mCursor->mBounds.max.y) {
        mPosition += mPage;
    }
}

void cGUISliderWidget::pageHorizontal() {
    const sVec2& pointer = gPointerPosition;
    if (pointer.x < mCursor->mBounds.min.x) {
        mPosition -= mPage;
    } else if (pointer.x > mCursor->mBounds.max.x) {
        mPosition += mPage;
    }
}

// without an orientation, a cursor inside the range's width means a vertical slider
void cGUISliderWidget::pageToPointer() {
    switch (meOrientation) {
    case 1:
    default:
        pageHorizontal();
        break;
    case 2:
        pageVertical();
        break;
    case 0: {
        sGUIBounds& range = mRange->mBounds;
        sGUIBounds& cursor = mCursor->mBounds;
        if (range.min.x <= cursor.min.x && range.max.x >= cursor.max.x) {
            pageVertical();
        } else {
            pageHorizontal();
        }
        break;
    }
    }
}

void cGUISliderWidget::onOpen(void* context) {
    cGUIAdvancedWidget::onOpen(context);
    mHeld = 0;
    mRepeating = 0;
}

// the cursor's x offset is the position's share of the room the range has beside it
void cGUISliderWidget::placeCursorX() {
    cGUISpriteWidget* range = mRange;
    cGUISpriteWidget* cursor = mCursor;
    f32 room = (range->mBounds.max.x - range->mBounds.min.x) - (cursor->mBounds.max.x - cursor->mBounds.min.x);
    f32 offset = (f32)mPosition * room / (f32)mMaximum;
    if (gWideScreen) {
        cursor->mVec68.x = 1.3333333f * offset;
    } else {
        cursor->mVec68.x = offset;
    }
}

void cGUISliderWidget::placeCursorY() {
    cGUISpriteWidget* range = mRange;
    cGUISpriteWidget* cursor = mCursor;
    f32 room = (range->mBounds.max.y - range->mBounds.min.y) - (cursor->mBounds.max.y - cursor->mBounds.min.y);
    cursor->mVec68.y = (f32)mPosition * room / (f32)mMaximum;
}

void cGUISliderWidget::onUpdate(void* context) {
    cGUIAdvancedWidget::onUpdate(context);
    if (mRange && mCursor) {
        if (mMaximum == 0) {
            mCursor->mVec68.x = 0.0f;
            mCursor->mVec68.y = 0.0f;
        } else {
            switch (meOrientation) {
            case 1:
            default:
                placeCursorX();
                break;
            case 2:
                placeCursorY();
                break;
            case 0:
                if (mRange->mBounds.min.x <= mCursor->mBounds.min.x && mRange->mBounds.max.x >= mCursor->mBounds.max.x) {
                    placeCursorY();
                } else {
                    placeCursorX();
                }
                break;
            }
        }
    }
}

cGUISliderWidget::~cGUISliderWidget() {
}

#define ORIENTATION(name, value) cEnumValue(name, value)

// The widget's meOrientation
static cEnumDescriptor sOrientation("eGUIOrientation",
    ORIENTATION("eGUIOrientation_None", 0) | ORIENTATION("eGUIOrientation_Horizontal", 1)
    | ORIENTATION("eGUIOrientation_Vertical", 2));

REFLECT_STATICS(cGUISliderWidget, cGUIAdvancedWidget, cGUISliderWidget::create,
                cTypeLink("cGUISpriteWidget") | cTypeLink("cGUIButtonWidget"))

REFLECT_REGISTRAR(cGUISliderWidgetRegistrar, sGUISliderProperties)

#define DESCRIPTION(text) cFxStringBuf(text)
#define SLIDER_PROPERTY(DefClass, TypeName, Name, Member) \
    static DefClass s_##Name(TypeName, #Name, cGUISliderWidget::registerProperty, \
                             offsetof(cGUISliderWidget, Member), 1, 4)

inline cGUISliderWidgetRegistrar::cGUISliderWidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), DESCRIPTION("GUIWidget properties"),
                                 &cGUISliderWidget::sClass);
    SLIDER_PROPERTY(cObjectPropertyDef, "cGUISpriteWidget", mButtonMore, mButtonMore);
    SLIDER_PROPERTY(cObjectPropertyDef, "cGUISpriteWidget", mButtonLess, mButtonLess);
    SLIDER_PROPERTY(cObjectPropertyDef, "cGUISpriteWidget", mCursor, mCursor);
    SLIDER_PROPERTY(cObjectPropertyDef, "cGUISpriteWidget", mRange, mRange);
    SLIDER_PROPERTY(cSInt32PropertyDef, "sInt32", mValue, mPosition);
    SLIDER_PROPERTY(cSInt32PropertyDef, "sInt32", mMaxValue, mMaximum);
    SLIDER_PROPERTY(cSInt32PropertyDef, "sInt32", mRangeStep, mPage);
    SLIDER_PROPERTY(cObjectPropertyDef, "cGUIMetaNumber", mpDelay, mpDelay);
    SLIDER_PROPERTY(cObjectPropertyDef, "cGUIMetaNumber", mpRepeat, mpRepeat);
    SLIDER_PROPERTY(cEnumPropertyDef, "eGUIOrientation", meOrientation, meOrientation);
    static cPropertyGroupEnd sItemsEnd;
}
