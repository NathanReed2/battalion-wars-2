// Reflected class. A sprite widget that shows one of four
// sprites (hidden / normal / selected / activated) and follows data sources for its state.
#ifndef GAME_CGUIBUTTONWIDGET_H
#define GAME_CGUIBUTTONWIDGET_H

#include "game/cGUISpriteWidget.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cGUIValueSource.h"
#include "game/cGUIButtonSpriteSet.h"

class cSprite;

// The animation state the button restarts when it changes sprite.
struct cGUISpriteState {
  u8 pad_00[0x5C];
  float mTime;
  u8 pad_60[0x10];
  u8 mStarted;
};

class cGUIButtonWidget : public cGUISpriteWidget {
public:
    REFLECT_DECLARE(cGUIButtonWidget)
    REFLECT_DECLARE_SUPER(cGUIButtonWidget)
    static cTypeList sBaseTypes;

    cGUIButtonWidget();
    virtual void onLevelLoaded();                   // the other widgets keep cEntity's
    virtual void onOpen(void* context);
    virtual void onRender(void* context);             // the sprite's draw, then the label's and the selection area
    virtual int handlePointer(void* context);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* createCopy(const cObjectCreateArgs* args); // same code, not referenced

    cSprite* selectSprite(void* unused, int state);

    // cGUIWidget's members are in cGUIWidget.h, the sprite widget's in cGUISpriteWidget.h;
    // the button's own follow.
  cGUIButtonSpriteSet* mpSpriteSets[4];
  cSprite* mpSprites[4];               // by state: disabled, normal (the default), selected, activated
  cGUIWidget* mpLabel;                 // registered as cGUITextBoxWidget
  cGUIBoolSource* mpButtonActive;      // cGUIMetaBool
  int mButtonState;                    // 0 hidden, 1 normal, 2 selected, 3 activated
  int mLastButtonState;
  cGUIValueSource* mpActiveTimeout;    // cGUIMetaNumber
  cGUIValueSource* mpSelectionSize;    // cGUIMetaVector
  cGUIValueSource* mpActiveSet;        // cGUIMetaNumber
  int mSpriteSet;                      // 0: none, else 1..4 selects mpSpriteSets (from mpActiveSet)
  int mLastSpriteSet;
  int mActivatedFrames;
};

#endif
