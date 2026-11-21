// The GUI button classes (cGUIButtonSpriteSet, cGUIButtonWidget) and their reflection data.
#include "game/cGUIButtonSpriteSet.h"
#include "game/texture_layer_calls.h"
#include "game/net/cMissionData.h"
#include "game/cGUIButtonWidget.h"
#include "game/cFrontendPageStack.h"
#include "game/ReflectBoilerplate.h"
#include "game/cStreamedAudioPlayer.h"
#include "game/cCheatCodeReader.h"
#include "game/cProbeHit.h"
#include "game/cLevelLoader.h"
#include "game/cLevelDescription.h"
#include "game/cResourceRef.h"
#include "game/cNamedEntry.h"
#include "game/cXmlReader.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cReflectionManager.h"
#include "game/cCameraManager.h"
#include "game/net/cLoadProgressScope.h"
#include "game/cCompoundFileLoader.h"
#include "game/cFxStringBuf.h"
#include "game/fxstring_calls.h"
#include "game/cUnit.h"
#include "game/cObjectId.h"
#include "game/cDamagedMessage.h"
#include "game/cDebugConsole.h"
#include "game/cGUIBase.h"
#include "game/GUIScript.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cTypeList.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/gamefile_calls.h"
#include "game/gcncHardwarePad.h"
#include "game/sHeapArena.h"
#include "game/cFxString8Buf.h"
#include "game/GUIStateOps.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaScale.h"
#include "game/cControllerState.h"
#include "revolution/OS.h"
#include "game/cProfileCounterManager.h"
#include "game/cProfileCounter.h"

extern u8 gWideScreen;                         // wide screen

// --- cGUIButtonSpriteSet ---

// cGUIButtonSpriteSet: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIButtonSpriteSet)
REFLECT_REGISTER_PROPERTY(cGUIButtonSpriteSet)
REFLECT_SUPER_PROPERTIES(cGUIButtonSpriteSet)
REFLECT_SAVE(cGUIButtonSpriteSet)

REFLECT_CREATE(cGUIButtonSpriteSet)

cReflect* cGUIButtonSpriteSet::createCopy(const cObjectCreateArgs* args) {
    cGUIButtonSpriteSet* object = new (gReflectedTag, getPool()) cGUIButtonSpriteSet;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

// cGUIButtonSpriteSet: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIButtonSpriteSet, cEntity)
REFLECT_RESOLVE(cGUIButtonSpriteSet, cEntity)
REFLECT_GET_CLASS(cGUIButtonSpriteSet)
REFLECT_PROPERTIES(cGUIButtonSpriteSet, cEntity)

int cGUIButtonSpriteSet::getPool() {
    return 0;
}

void cGUIButtonSpriteSet::endCreate() {
}

// --- cGUIButtonWidget ---

// cGUIButtonWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIButtonWidget)
REFLECT_REGISTER_PROPERTY(cGUIButtonWidget)
REFLECT_SUPER_PROPERTIES(cGUIButtonWidget)
REFLECT_SAVE(cGUIButtonWidget)

REFLECT_CREATE(cGUIButtonWidget)

cReflect* cGUIButtonWidget::createCopy(const cObjectCreateArgs* args) {
    cGUIButtonWidget* object = new (gReflectedTag, getPool()) cGUIButtonWidget;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

// cGUIButtonWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIButtonWidget, cGUISpriteWidget)
REFLECT_RESOLVE(cGUIButtonWidget, cGUISpriteWidget)
REFLECT_GET_CLASS(cGUIButtonWidget)
REFLECT_PROPERTIES(cGUIButtonWidget, cGUISpriteWidget)

extern "C" int guiUpdateBoundsHit(sGUIBounds* bounds);

cGUIButtonWidget::cGUIButtonWidget() {
    mpLabel = 0;
    mpButtonActive = 0;
    mButtonState = 1;
    mLastButtonState = 1;
    mpActiveTimeout = 0;
    mpSelectionSize = 0;
    mpActiveSet = 0;
    mSpriteSet = 0;
    mLastSpriteSet = 0;
    mActivatedFrames = 0;
    mpSprites[0] = 0;
    mpSprites[1] = 0;
    mpSprites[2] = 0;
    mpSprites[3] = 0;
    mpSpriteSets[0] = 0;
    mpSpriteSets[1] = 0;
    mpSpriteSets[2] = 0;
    mpSpriteSets[3] = 0;
}

// the set indexed from the element before the array (set numbers start at 1)
cSprite* cGUIButtonWidget::selectSprite(void* unused, int state) {
    cSprite* sprite;
    if (mSpriteSet > 0 && (&mpSpriteSets[-1])[mSpriteSet]) {
        cGUIButtonSpriteSet* set = (&mpSpriteSets[-1])[mSpriteSet];
        sprite = set->getSprite(state);
        if (!sprite) {
            sprite = set->mpNormal;
            if (!sprite) {
                sprite = mpSprites[1];
            }
        }
    } else {
        sprite = mpSprites[state];
        if (!sprite) {
            sprite = mpSprites[1];
        }
    }
    if (mpSprite) {
        cGUISpriteState* current = reinterpret_cast<cGUISpriteState*>(mpSprite);
        current->mStarted = 0;
        current->mTime = 0.0f;
    }
    return sprite;
}

void cGUIButtonWidget::onLevelLoaded() {
}

void cGUIButtonWidget::onOpen(void* context) {
    cGUISpriteWidget::onOpen(context);
    mButtonState = 1;
    mLastButtonState = 1;
    mpSprite = selectSprite(context, 1);
    mActivatedFrames = 0;
}

// the button state against the last drawn one
static inline bool buttonStateChanged(const cGUIButtonWidget* button) {
    return button->mButtonState != button->mLastButtonState;
}

int cGUIButtonWidget::handlePointer(void* context) {
    if (!mState.disabled && mBounds.mEnabled) {
        mFlag0 = guiUpdateBoundsHit(&mBounds);
    }
    mButtonState = 1;
    if (mState.disabled || (mpButtonActive && !mpButtonActive->evaluate(context))) {
        mButtonState = 0;
    } else if (!mState.disabled) {
        if (mFlag0) {
            if (gFrontendPageStack.mAction == 1) {
                mButtonState = 3;
            } else {
                mButtonState = 2;
            }
        } else {
            mButtonState = 1;
        }
    }
    if (mButtonState == 3) {
        if (mpActiveTimeout) {
            mActivatedFrames = (int)mpActiveTimeout->evaluate(context);
        } else {
            mActivatedFrames = 0;
        }
    }
    if (mActivatedFrames > 0) {
        --mActivatedFrames;
        mButtonState = 3;
    }
    if (mpActiveSet) {
        mSpriteSet = (int)mpActiveSet->evaluate(context);
        if (mSpriteSet > 4) {
            mSpriteSet = 0;
        }
    }
    if (buttonStateChanged(this) || mSpriteSet != mLastSpriteSet) {
        mpSprite = selectSprite(context, mButtonState);
        mLastButtonState = mButtonState;
        mLastSpriteSet = mSpriteSet;
    }
    if (mpLabel) {
        mpLabel->onUpdate(context);
    }
    if (mButtonState) {
        return cGUIWidget::handlePointer(context);
    }
    return 0;
}

// the x of a 4:3 layout on a wide screen (squeezed to 0.75 and centred)
static inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 scale = 0.75f;
        x = offset + scale * x;
    }
    return x;
}

static inline sVectorXZ operator*(const sVectorXZ& v, f32 k) {
    sVectorXZ product;
    product.x = v.x * k;
    product.z = v.z * k;
    return product;
}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

// the sprite widget's draw, then (with a label, or a selection size once the widget has an area) the button's
// own state: handed to the label, which draws with it; the area becomes the selection size (scaled by mpScale) around the
// state's position, squeezed for the wide screen
void cGUIButtonWidget::onRender(void* context) {
    sGUIState state;
    cGUISpriteWidget::onRender(context);
    if ((mpSelectionSize && mBounds.mEnabled) || mpLabel) {
        evaluateState((lua_State*)context, &state);
        layOwnState(this, state);
    }
    if (mpLabel) {
        mpLabel->mState = state;
        mpLabel->onRender(context);
    }
    if (mpSelectionSize && mBounds.mEnabled) {
        sVec2 centre = state.position;
        sVectorXZ half = reinterpret_cast<cGUIMetaVector*>(mpSelectionSize)->getValue((lua_State*)context) * 0.5f;
        if (mpScale) {
            sVectorXZ scale = mpScale->getValue((lua_State*)context);
            half.x *= scale.x;
            half.z *= scale.z;
        }
        centre.x = squeezeX(centre.x);
        f32 width = half.x;
        if (gWideScreen) {
            width = 0.75f * width;
        }
        half.x = width;
        setBounds(mBounds, centre - reinterpret_cast<const sVec2&>(half), centre + reinterpret_cast<const sVec2&>(half));
    }
}

// --- class descriptors and property tables ---

cFxString cGUIButtonSpriteSet::sClassName("cGUIButtonSpriteSet");
cTypeList cGUIButtonSpriteSet::sBaseTypes(cTypeLink("cSprite") | cTypeLink("cGUIMetaNumber"));
cClassDescriptor cGUIButtonSpriteSet::sClass(cFxString("cGUIButtonSpriteSet"), cFxString("cEntity"),
                                             cGUIButtonSpriteSet::create, &cGUIButtonSpriteSet::sBaseTypes, 0);
static cPropertyGroup sSpriteSetGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cGUIButtonSpriteSet::sClass);

REFLECT_REGISTRAR(cGUIButtonSpriteSetRegistrar, sSpriteSetRegistrar)

inline cGUIButtonSpriteSetRegistrar::cGUIButtonSpriteSetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Button_Sprite_Set"),
                                 cFxStringBuf("cGUIButtonSpriteSet properties"),
                                 &cGUIButtonSpriteSet::sClass);
    static cObjectPropertyDef sDisabled("cSprite", "mpDisabled", cGUIButtonSpriteSet::registerProperty,
                                        offsetof(cGUIButtonSpriteSet, mpDisabled), 1, 4);
    static cObjectPropertyDef sNormal("cSprite", "mpNormal", cGUIButtonSpriteSet::registerProperty,
                                      offsetof(cGUIButtonSpriteSet, mpNormal), 1, 4);
    static cObjectPropertyDef sSelected("cSprite", "mpSelected", cGUIButtonSpriteSet::registerProperty,
                                        offsetof(cGUIButtonSpriteSet, mpSelected), 1, 4);
    static cObjectPropertyDef sActivated("cSprite", "mpActivated", cGUIButtonSpriteSet::registerProperty,
                                         offsetof(cGUIButtonSpriteSet, mpActivated), 1, 4);
    static cPropertyGroupEnd sEnd;
}

cFxString cGUIButtonWidget::sClassName("cGUIButtonWidget");
cTypeList cGUIButtonWidget::sBaseTypes(cTypeLink("cGUIScriptFunction") | cTypeLink("cGUIMetaScale"));
cClassDescriptor cGUIButtonWidget::sClass(cFxString("cGUIButtonWidget"), cFxString("cGUISpriteWidget"),
                                          cGUIButtonWidget::create, &cGUIButtonWidget::sBaseTypes, 0);
static cPropertyGroup sButtonGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cGUIButtonWidget::sClass);

REFLECT_REGISTRAR(cGUIButtonWidgetRegistrar, sButtonRegistrar)

inline cGUIButtonWidgetRegistrar::cGUIButtonWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"),
                                 cFxStringBuf("GUIWidget properties"),
                                 &cGUIButtonWidget::sClass);
    static cObjectPropertyDef sSpriteSets("cGUIButtonSpriteSet", "mpSpriteSets", cGUIButtonWidget::registerProperty,
                                          offsetof(cGUIButtonWidget, mpSpriteSets), 4, 4);
    static cObjectPropertyDef sDisabled("cSprite", "mpDisabled", cGUIButtonWidget::registerProperty,
                                        offsetof(cGUIButtonWidget, mpSprites[0]), 1, 4);
    static cObjectPropertyDef sNormal("cSprite", "mpNormal", cGUIButtonWidget::registerProperty,
                                      offsetof(cGUIButtonWidget, mpSprites[1]), 1, 4);
    static cObjectPropertyDef sSelected("cSprite", "mpSelected", cGUIButtonWidget::registerProperty,
                                        offsetof(cGUIButtonWidget, mpSprites[2]), 1, 4);
    static cObjectPropertyDef sActivated("cSprite", "mpActivated", cGUIButtonWidget::registerProperty,
                                         offsetof(cGUIButtonWidget, mpSprites[3]), 1, 4);
    static cObjectPropertyDef sLabel("cGUITextBoxWidget", "mpLabel", cGUIButtonWidget::registerProperty,
                                     offsetof(cGUIButtonWidget, mpLabel), 1, 4);
    static cObjectPropertyDef sButtonActive("cGUIMetaBool", "mpButtonActive", cGUIButtonWidget::registerProperty,
                                            offsetof(cGUIButtonWidget, mpButtonActive), 1, 4);
    static cObjectPropertyDef sActiveTimeout("cGUIMetaNumber", "mpActiveTimeout", cGUIButtonWidget::registerProperty,
                                             offsetof(cGUIButtonWidget, mpActiveTimeout), 1, 4);
    static cObjectPropertyDef sSelectionSize("cGUIMetaVector", "mpSelectionSize", cGUIButtonWidget::registerProperty,
                                             offsetof(cGUIButtonWidget, mpSelectionSize), 1, 4);
    static cObjectPropertyDef sActiveSet("cGUIMetaNumber", "mpActiveSet", cGUIButtonWidget::registerProperty,
                                         offsetof(cGUIButtonWidget, mpActiveSet), 1, 4);
    static cPropertyGroupEnd sEnd;
}

