// Reflected class.
#ifndef GAME_CGUISPRITEWIDGET_H
#define GAME_CGUISPRITEWIDGET_H

#include "game/cGUIWidget.h"
#include "game/cObjectCreateArgs.h"

class cSprite;
class cGUIMetaScale;
class cGUIMetaNumber;
struct sGUISpriteState;

class cGUISpriteWidget : public cGUIWidget {
public:
    REFLECT_DECLARE(cGUISpriteWidget)
    REFLECT_DECLARE_SUPER(cGUISpriteWidget)
    // Inlined in the button's constructor and in create.
    cGUISpriteWidget() : mpSprite(0), mpScale(0), mpAngle(0) {
        mVec68.y = 0.0f;                            // y before x, as sGUIState's position
        mVec68.x = 0.0f;
    }
    virtual ~cGUISpriteWidget() {}
    static cTypeList sBaseTypes;
    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);         // same code, not referenced
    virtual void onOpen(void*);                     // the widget's sprite starts again
    virtual void onRender(void*);                     // evaluates the state and draws the sprite
    virtual void drawSprite(sGUISpriteState*);          // lays the state on the sprite and draws it

  cSprite* mpSprite;                   // property mpSprite: shown now (the button restarts it when it changes)
  cGUIMetaScale* mpScale;              // property mpScale
  cGUIMetaNumber* mpAngle;             // property mpAngle
  sVec2 mVec68;
};

#endif
