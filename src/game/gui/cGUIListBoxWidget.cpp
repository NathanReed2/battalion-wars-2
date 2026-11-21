// The list box widget: reflection, constructor, the slots that draw it and forward the page's events, the line
// bookkeeping the Lua call SetListBoxData uses, the cursor pick and line drawing, the destructor, and the static
// initialiser with the property table.
#include "game/cGUIListBoxWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/ReflectBoilerplate.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUITextBoxWidget.h"
#include "game/cGUISliderWidget.h"
#include "game/cGUIScriptFunction.h"
#include "game/cSoundBase.h"
#include "game/cFrontendPageStack.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/sVector4.h"
#include "game/lua_api.h"
#include "game/kuju_ps.h"
#include "game/GUIStateOps.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cPlayerAim.h"

extern sVector4 gZeroVector4;                       // the position of a GUI sound

// The line's constructor
inline cGUIListBoxLine::cGUIListBoxLine() : mLook(1), mDirty(1) {}

REFLECT_REGISTER_PROPERTY(cGUIListBoxWidget)

REFLECT_SAVE(cGUIListBoxWidget)

cReflect* cGUIListBoxWidget::create(const cObjectCreateArgs* args) {
    cGUIListBoxWidget* object = new (gReflectedTag, getPool()) cGUIListBoxWidget;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

REFLECT_ISKINDOF(cGUIListBoxWidget, cGUIAdvancedWidget)

REFLECT_RESOLVE(cGUIListBoxWidget, cGUIAdvancedWidget)

REFLECT_GET_CLASS(cGUIListBoxWidget)

REFLECT_PROPERTIES(cGUIListBoxWidget, cGUIAdvancedWidget)

// ---- reflection statics and the property table ----

REFLECT_STATICS(cGUIListBoxWidget, cGUIAdvancedWidget, cGUIListBoxWidget::create, cTypeLink("cGUIListBoxLine"))

// The registrar: global, so the linker keeps it
REFLECT_REGISTRAR(cGUIListBoxWidgetRegistrar, sGUIListBoxProperties)

// The property group, the definitions and the end marker are the constructor's guarded statics
inline cGUIListBoxWidgetRegistrar::cGUIListBoxWidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget_Items"), cFxStringBuf("GUIWidget properties"),
        &cGUIListBoxWidget::sClass);
    static cObjectPropertyDef s_mSlider("cGUISliderWidget", "mSlider", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mSlider), 1, 4);
    static cObjectPropertyDef s_mDataScript("cGUIScriptFunction", "mDataScript", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mDataScript), 1, 4);
    static cObjectPropertyDef s_mNormalColumns("cGUITextBoxWidget", "mNormalColumns", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mColumns[0]), 4, 4);
    static cObjectPropertyDef s_mPassiveColumns("cGUITextBoxWidget", "mPassiveColumns", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mColumns[1]), 4, 4);
    static cObjectPropertyDef s_mActiveColumns("cGUITextBoxWidget", "mActiveColumns", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mColumns[2]), 4, 4);
    static cObjectPropertyDef s_mSelectedColumns("cGUITextBoxWidget", "mSelectedColumns", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mColumns[3]), 4, 4);
    static cObjectPropertyDef s_mNormalMarker("cGUIWidget", "mNormalMarker", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mNormalMarker), 1, 4);
    static cObjectPropertyDef s_mPassiveMarker("cGUIWidget", "mPassiveMarker", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mPassiveMarker), 1, 4);
    static cObjectPropertyDef s_mActiveMarker("cGUIWidget", "mActiveMarker", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mActiveMarker), 1, 4);
    static cObjectPropertyDef s_mSelectedMarker("cGUIWidget", "mSelectedMarker", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mSelectedMarker), 1, 4);
    static cObjectPropertyDef s_mOffset("cGUIMetaVector", "mOffset", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mOffset), 1, 4);
    static cObjectPropertyDef s_mLineSize("cGUIMetaVector", "mLineSize", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mLineSize), 1, 4);
    static cSInt32PropertyDef s_mLineCount("sInt32", "mLineCount", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mLineCount), 1, 4);
    static cSInt32PropertyDef s_mItemCount("sInt32", "mItemCount", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mItemCount), 1, 4);
    static cSInt32PropertyDef s_mTopItem("sInt32", "mTopItem", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mTopItem), 1, 4);
    static cSInt32PropertyDef s_mActivatedItem("sInt32", "mActivatedItem", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mActivatedItem), 1, 4);
    static cSInt32PropertyDef s_mSelectedItem("sInt32", "mSelectedItem", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mSelectedItem), 1, 4);
    static cObjectPropertyDef s_mpSelectedSound("cSoundBase", "mpSelectedSound", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mpSelectedSound), 1, 4);
    static cObjectPropertyDef s_mpActivatedSound("cSoundBase", "mpActivatedSound", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mpActivatedSound), 1, 4);
    static cObjectPropertyDef s_mpDeactivatedSound("cSoundBase", "mpDeactivatedSound", cGUIListBoxWidget::registerProperty,
        offsetof(cGUIListBoxWidget, mpDeactivatedSound), 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}

cGUIListBoxWidget::cGUIListBoxWidget()
    : mSlider(0), mNormalMarker(0), mPassiveMarker(0), mActiveMarker(0), mSelectedMarker(0), mDataScript(0),
      mOffset(0), mLineSize(0), mLineCount(5), mItemCount(0), mTopItem(0), mActivatedItem(-1), mSelectedItem(-1),
      mpSelectedSound(0), mpActivatedSound(0), mpDeactivatedSound(0) {
    int look = 4;
    while (--look >= 0) {
        int column = 4;
        while (--column >= 0) {
            mColumns[look][column] = 0;
        }
    }
    mChildCount = 1;
    mpChildren = (cGUIWidget**)&mSlider;
}

// SetListBoxData(id, item, column, text)
void cGUIListBoxWidget::setItemText(int item, int column, const cFxStringBuf* text) {
    mLines[item - mTopItem].mColumns[column].mText = *text;
}

// SetListBoxData(id, item, flag)
void cGUIListBoxWidget::setItemPassive(int item, int passive) {
    item -= mTopItem;
    mLines[item].mLook = passive != 0;
}

void cGUIListBoxWidget::onPropertyChanged(const cFxString& name, int index) {
    static cFxString sItemCount("mItemCount");
    static cFxString sLineCount("mLineCount");
    if (name.mpRep->mKey == sItemCount.mpRep->mKey) {
        refreshItems();
    } else if (name.mpRep->mKey == sLineCount.mpRep->mKey) {
        bool valid = mLineCount >= 0 && mLineCount <= 10;
        if (!valid) {
            mLineCount = 11;
        }
        setSliderPage();
    }
}

// the data script is asked for the dirty lines every frame
void cGUIListBoxWidget::onUpdate(void* context) {
    cGUIAdvancedWidget::onUpdate(context);
    runDataScript((lua_State*)context);
}

int cGUIListBoxWidget::handlePointer(void* context) {
    cGUIAdvancedWidget::handlePointer(context);
    if (mState.disabled) {
        return 0;
    }
    return pickLine((lua_State*)context);
}

static inline sVectorXZ scaled(const sVectorXZ& vector, f32 factor) {
    sVectorXZ product;
    product.x = vector.x * factor;
    product.z = vector.z * factor;
    return product;
}

// the lines are laid out from the last to the first, each one a step mOffset back from the one after
// the widget's own state laid over the sources' (GUIStateOps.h)
void cGUIListBoxWidget::onRender(void* context) {
    cGUIAdvancedWidget::onRender(context);
    sGUIState state;
    evaluateState((lua_State*)context, &state);
    layOwnState(this, state);
    if (state.visible) {
        sVectorXZ lineOffset = mOffset ? mOffset->getValue((lua_State*)context) : *(sVectorXZ*)&kVec2Zero;   // else (0, 0)
        sVectorXZ total = scaled(lineOffset, mLineCount);
        state.position.x += total.x;
        state.position.y += total.z;
        int i = mLineCount;
        while (--i >= 0) {
            drawLine((lua_State*)context, &state, &lineOffset, i);
        }
    }
}

// the slider moved; an activated line that scrolled out of view is deactivated
void cGUIListBoxWidget::onChildEvent(void* context, cGUIWidget* sender, int event) {
    switch (event) {
    case 9:                                         // ignored
        break;
    case 7:
    case 8:
        if (sender == mSlider) {
            int top = mSlider->mPosition;
            if (mTopItem != top) {
                int activated = mActivatedItem;
                mTopItem = top;
                if (activated > -1 && (activated < top || activated >= top + mLineCount)) {
                    if (mpDeactivatedSound) {
                        soundPlay(mpDeactivatedSound, 'GUI0', 0, &gZeroVector4, 0, 0, 0, 0);
                    }
                    mActivatedItem = -1;
                }
                markAllDirty();
            }
        }
        break;
    }
}

void cGUIListBoxWidget::markAllDirty() {
    int i = mLineCount;
    while (--i >= 0) {
        mLines[i].mDirty = 1;
    }
}

// the number of items changed
void cGUIListBoxWidget::refreshItems() {
    markAllDirty();
    if (mActivatedItem >= mItemCount) {
        mActivatedItem = -1;
    }
    if (mItemCount == 0) {
        mTopItem = 0;
        if (mSlider) {
            mSlider->setMaximum(0);
        }
    } else {
        int last = mItemCount - 1;
        if (mTopItem > last) {
            mTopItem = last;
        }
        if (mSlider) {
            mSlider->setMaximum(last);
        }
    }
}

void cGUIListBoxWidget::setSliderPage() {
    if (mSlider) {
        mSlider->mPage = mLineCount - 1;
    }
}

// the data script is called as script(id, item) for every dirty line that shows an item
void cGUIListBoxWidget::runDataScript(lua_State* L) {
    if (mDataScript->findFunction(L)) {
        f64 id = mId;
        int i = mLineCount;
        while (--i >= 0) {
            int item = mTopItem + i;
            if (mLines[i].mDirty && item >= 0) {
                lua_pushvalue(L, -1);
                lua_pushnumber(L, id);
                lua_pushnumber(L, item);
                lua_call(L, 2, 0);
                mLines[i].mDirty = 0;
            }
        }
        lua_pop(L, 1);
    }
}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

// A line step or size comes back from the script as sVectorXZ (x, z); the screen vectors are (x, y).
static inline const sVec2& onScreen(const sVectorXZ& v) {
    return *(const sVec2*)&v;
}

// The mixed operators forward to the plain ones.
static inline sVec2 operator-(const sVec2& a, const sVectorXZ& b) {
    return a - onScreen(b);
}

static inline sVec2 operator+(const sVec2& a, const sVectorXZ& b) {
    return a + onScreen(b);
}

static inline sVectorXZ operator*(const sVectorXZ& v, f32 scale) {
    return scaled(v, scale);
}

// lays the area of all the lines over the widget's bounds, then finds the line the cursor is
int cGUIListBoxWidget::pickLine(lua_State* L) {
    sGUIState state;
    evaluateState(L, &state);
    layOwnState(this, state);
    sVectorXZ step = mOffset->getValue(L);
    sVectorXZ size = mLineSize->getValue(L);
    s32 previous = mSelectedItem;
    mSelectedItem = -1;
    sVec2 lineMax = (state.position + step * (f32)(mLineCount - 1)) + size;
    mBounds.min = state.position;
    mBounds.mEnabled = 1;
    mBounds.max.x = lineMax.x;
    mBounds.max.y = lineMax.y;
    if (guiIsPointInsideEnabledBounds(&mBounds)) {
        sVec2 lineMin = lineMax - size;
        for (int line = mLineCount; --line >= 0;) {
            mBounds.min = lineMin;
            mBounds.max = lineMax;
            mBounds.mEnabled = 1;
            if (guiIsPointInsideEnabledBounds(&mBounds)) {
                s32 item = mTopItem + line;
                if (item < mItemCount) {
                    mSelectedItem = item;
                    if (gFrontendPageStack.mAction == 1) {
                        if (mpActivatedSound) {
                            soundPlay(mpActivatedSound, 'GUI0', 0, &gZeroVector4, 0, 0, 0, 0);
                        }
                        mActivatedItem = item;
                    } else if (item != previous && item != -1 && mpSelectedSound) {
                        soundPlay(mpSelectedSound, 'GUI0', 0, &gZeroVector4, 0, 0, 0, 0);
                    }
                    return 1;
                }
            }
            lineMin.x -= step.x;
            lineMin.y -= step.z;
            lineMax.x -= step.x;
            lineMax.y -= step.z;
        }
    }
    return 0;
}

// hands the state to the marker and the four text boxes of the line, and runs their slot 19
void cGUIListBoxWidget::drawLine(lua_State* L, sGUIState* state, const sVectorXZ* step, int line) {
    int look = mLines[line].mLook;
    state->position.x = state->position.x - step->x;
    state->position.y = state->position.y - step->z;
    int item = mTopItem + line;
    if (mSelectedItem == item) {
        look = 3;
    } else if (mActivatedItem == item) {
        look = 2;
    }
    if (marker(look)) {
        marker(look)->mState = *state;
        marker(look)->onRender(L);
    }
    for (int column = 4; --column >= 0;) {
        int use = 0;
        if (mColumns[look][column]) {
            use = look;
        }
        if (mColumns[use][column]) {
            mColumns[use][column]->setText(&mLines[line].mColumns[column].mText);
            mColumns[use][column]->mState = *state;
            mColumns[use][column]->onRender(L);
        }
    }
}

cGUIListBoxWidget::~cGUIListBoxWidget() {
}
