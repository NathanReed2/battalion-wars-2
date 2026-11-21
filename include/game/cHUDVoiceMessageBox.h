// A HUD message box: a queue of up to 23
// messages shown one at a time as scrolling text in a box next to an icon sprite. The first message counts its time
// down and scrolls up while the text is taller than the box; when it runs out the others move up.
#ifndef GAME_CHUDVOICEMESSAGEBOX_H
#define GAME_CHUDVOICEMESSAGEBOX_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cSprite.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "game/sTextLayout.h"
#include "game/cGameFile.h"
#include "game/scene_renderer_calls.h"
class cViewer;

class cHUD;

// One queued message; the text comes from the string table (cMissionData::getTextAux)
struct sMessageSlot {
  u16 mTextId;
  s16 mScroll;                  // how far the text has scrolled up, pixels
  f32 mTimeLeft;                // seconds
  u32 mVoiceHandle;
};

class cHUDVoiceMessageBox : public cHUDComponent {
public:
    cHUDVoiceMessageBox(cHUD* hud);
    virtual ~cHUDVoiceMessageBox();
    virtual void render();
    virtual void update();

    sTextRect layoutText(sTextLayout* layout);      // lays the first message out, returns its box
    void startMessage();                            // the first message begins: its time, voice and icon
    void hideIcon();

  sMessageSlot mMessages[23];
  u32 mCount;
  cSprite mIcon;
  u32 mFlags;                         // 2: the icon is shown
  s16 mPadX;                          // between the box and the text
  s16 mPadY;
  s16 mBoxLeft;                       // the text box, pixels
  s16 mBoxTop;
  s16 mBoxRight;
  s16 mBoxBottom;
  s16 mIconLeft;                      // the icon's 48 x 48 pixels
  s16 mIconTop;
  s16 mIconRight;
  s16 mIconBottom;
  sU8Color mBackColour;               // the box's background, from the static colour (255, 255, 255, 128)
  u8 mMaxMessages;                         // 20 from the constructor
};

#endif
