// Reflected class. The tutorial control
// images of the HUD: 17 items, each with a sprite, a solid sprite and a position.
#ifndef GAME_CHUDTUTORIAL_H
#define GAME_CHUDTUTORIAL_H

#include "game/cEntity.h"
#include "game/cObjectId.h"
#include "game/net/cHUDComponent.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"

class cHUD;
class cUnit;
class cHUDVariables;
class cTypeList;
struct cObjectCreateArgs;
class cSprite;

// One control image of the tutorial: the HUD component base, then its
// sprites and colour, "cHUDTutorialItem" in the tutorial's type list.
class cHUDTutorialItem : public cHUDComponent {
public:
    cHUDTutorialItem();
    virtual ~cHUDTutorialItem();
    virtual void render();
    virtual void update();

    // the sprites and an opaque white colour
    void setSprites(cSprite* sprite, cSprite* solid) {
        mpSprite = sprite;
        mpSolidSprite = solid;
        mColour.r = 255;
        mColour.g = 255;
        mColour.b = 255;
        mColour.a = 255;
    }

  cSprite* mpSprite;               // the tutorial copies it from mControlImages
  cSprite* mpSolidSprite;          // ... from mControlSolidImages
  f32 mScale;                      // 1.0 from the constructor; tutorialSetItemState stores its scale, update sizes the sprites by it
  sU8Color mColour;                // 255, 255, 255, 255 from the constructor
  u8 mbSolid;                      // tutorialSetItemSolid stores it; the solid sprite is drawn only then
};

class cHUDTutorial : public cEntity {
public:
    REFLECT_DECLARE(cHUDTutorial)
    static cTypeList sBaseTypes;

    cHUDTutorial();
    virtual ~cHUDTutorial();
    virtual void onLevelLoaded();                      // gives every player's HUD this tutorial and the items their sprites

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    f32 warningAngle();
    void drawWarning();
    void drawBButton();
    void drawPanel();
    void updatePanel();
    void updateTimers();
    void drawPauseStack();

  cHUDTutorialItem mControls[17];                    // the on-screen control images (tutorial items 17-33)
    union {
  cSprite* mControlImages[17];                // hands them to the items
        struct {
  cSprite* mControlImageAll;
  cSprite* mControlImageDPad;
  cSprite* mControlImageA;
  cSprite* mControlTrigger;
  cSprite* mControlReturn;
  cSprite* mControlHome;
  cSprite* mControlPause;
  cSprite* mControl1;
  cSprite* mControl2;
  cSprite* mControlAnalogue;
  cSprite* mControlC;
  cSprite* mControlZ;
  cSprite* mControlTwist;
  cSprite* mControlFlick;
  cSprite* mControlNunchukAbove;
  cSprite* mControlNunchukFlickAbove;
  cSprite* mControlControlStickAbove;
        };
    };
    union {
    cSprite* mControlSolidImages[17];
        struct {
        cSprite* mControlImageAllSolid;
  cSprite* mControlImageDPadSolid;
  cSprite* mControlImageASolid;
  cSprite* mControlTriggerSolid;
  cSprite* mControlReturnSolid;
  cSprite* mControlHomeSolid;
  cSprite* mControlPauseSolid;
  cSprite* mControl1Solid;
  cSprite* mControl2Solid;
  cSprite* mControlAnalogueSolid;
  cSprite* mControlCSolid;
  cSprite* mControlZSolid;
  cSprite* mControlTwistSolid;
  cSprite* mControlFlickSolid;
  cSprite* mControlNunchukAboveSolid;
  cSprite* mControlNunchukFlickAboveSolid;
  cSprite* mControlControlStickAboveSolid;
        };
    };
    union {
  sVec2 mControlPositions[17];               // tutorialUpdate places the items at them
        struct {
  sVec2 mControlImageAllPos;
  sVec2 mControlImageDPadPos;
  sVec2 mControlImageAPos;
  sVec2 mControlTriggerPos;
  sVec2 mControlReturnPos;
  sVec2 mControlHomePos;
  sVec2 mControlPausePos;
  sVec2 mControl1Pos;
  sVec2 mControl2Pos;
  sVec2 mControlAnaloguePos;
  sVec2 mControlCPos;
  sVec2 mControlZPos;
  sVec2 mControlTwistPos;
  sVec2 mControlFlickPos;
  sVec2 mControlNunchukAbovePos;
  sVec2 mControlNunchukFlickAbovePos;
  sVec2 mControlControlStickAbovePos;
        };
    };
  cHUDVariables* mVariables;                         // the HUD's variables, 0 from the constructor; stored by cHUD
  f32 mItemScale;                                    // 1.0 from the constructor; tutorialSetItemState stores its scale
  s32 mActiveControl;                                       // -1 from the constructor; tutorialSetItemState: the item set to state 2, whose alpha blends the text colour codes
  sVec2 mBButtonPos;
  u8 mbBButtonShown;                                        // the tutorial B button
    u8 pad_5BD[3];
  f32 mHintTime;
  f32 mShowTime;                                     // updateTimers: up while shown, down while not, 0 to 0.4
  u8 mbShown;                                        // tutorialUpdate: the HUD menu's mbTutorialPause
  u8 pad_5C9[3];
  sVec2 mPanelPos;                                   // updatePanel slides it from (320, 780) to (320, 270)
  f32 mWarningPulse;                                 // updatePanel: 1 - (0.5 cos + 0.5) of mWarningTime
  f32 mWarningTime;                                  // updateTimers counts it to 2 while mbWarning
  u8 mbWarning;                                      // tutorialActivateWarning sets it; updateTimers clears it after 2 s
  u8 pad_5DD[3];
  f32 mWarningFade;                                  // updatePanel: mWarningRise clamped to 1
  f32 mWarningRise;                                  // updateTimers counts it to 2 while mbWarning
  u8 mbWarningAlt;                                   // tutorialActivateWarning's flag: the other warning sprite and place
  u8 mbPauseStackShown;                                        // the pause stack is drawn
  u8 mbShowUnitName;
    u8 pad_5EB[1];
    cObjectId mStackUnitId;                                 // gNoObject from the constructor;
  s32 mStackMode;                                       // -1 from the constructor;
};

extern "C" {
void hudSetTutorial(cHUD* hud, cHUDTutorial* tutorial);
void hudSetTargetPromptState(cHUD* hud, u32 state);
void hudSetTargetPromptPosition(cHUD* hud, f32 x, f32 y);
void hudDrawUnitHealthBar(void* a, const sVec2* pos, cUnit* unit, f32 scale, cHUD* hud, int mode, int viewScaled);
cSprite* hudGetMarkerSpriteOfHud(cHUD* hud, int index);
void tutorialUpdate(cHUDTutorial* tutorial);                    // cHUD::update
void tutorialRender(cHUDTutorial* tutorial);                    // cHUD::render
void tutorialSetItemState(cHUDTutorial* tutorial, int item, int state, f32 value, f32 x, f32 y, f32 scale);
void tutorialSetItemSolid(cHUDTutorial* tutorial, int item, bool solid);
int tutorialGetItemState(cHUDTutorial* tutorial, int item);
void tutorialActivateWarning(cHUDTutorial* tutorial, bool on);
}

#endif
