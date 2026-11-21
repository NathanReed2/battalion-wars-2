// A HUD message list: 80
// entries, each with the string id of a message it shows; three rows of them are drawn at a time,
// with an arrow above and below to scroll.
#ifndef GAME_CHUDMESSAGESPAGE_H
#define GAME_CHUDMESSAGESPAGE_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/cHUDMenuPage.h"
#include "game/cHUDPageTitle.h"
#include "game/cHUDClickableText.h"
#include "game/sGUIState.h"
#include "game/sHUDTextBar.h"
#include "game/sTextLine.h"

class cHUDTimer;

struct sHUDMessage {
  u8 mActive;
  u8 pad_1;
  u16 mTextId;
  int mArmy;                       // army of the message
  void* mpIcon;
};

class cHUDMessagesPage : public cHUDMenuPage {
public:
    cHUDMessagesPage(int, cHUD*);
    virtual ~cHUDMessagesPage();
    virtual void render();
    virtual void updatePage();

  sHUDMessage mMessages[80];
  int mFirstRow;                  // index of the first of the three rows shown
  wchar_t mText[0x100];           // the text being laid out
  void* mpFont;                   // gFontTable.mpFonts[3]
  f32 mTimer;                     // seconds in the scroll state
  f32 mRowSpacing;                    // 95.0 from the constructor; multiplies the slide by it
  s8 mHovered;                    // -1 none, 0 the arrow above, 1 the arrow below
  u8 pad_611;
#if BUILD_VERSION < BW2_JP
  sTextLine mLines[8];            // JP: none (the text is drawn as it is)
  u8 pad_C12[2];
#endif
  int mState;                     // 0 idle, 1 / 2 / 3 scrolling up, 4 / 5 / 6 scrolling down
  sGUIBounds mBoundsAbove;        // the arrow above the rows
  sGUIBounds mBoundsBelow;        // the arrow below them
  cHUDClickableText mItemA;
  cHUDPageTitle mItemB;
  sHUDTextBar mSlotA;
  sHUDTextBar mSlotB;
};

class cHUDMessageBox;

extern "C" {
void hudMessageListDrawRows(cHUDMessagesPage* list, int index, u8 alpha, const sVec2* pos, cHUDMessageBox* panel, f32 slide);
void hudMessageListDrawArrows(cHUDMessagesPage* list);
void hudMessageListPush(cHUDMessagesPage* list, u32 textId, int a, void* b, int suppress);
void hudMessageListShiftDown(cHUDMessagesPage* list);
int hudMessageListHasText(cHUDMessagesPage* list, u32 textId);
void hudTimerHide(cHUDTimer* widget);
}

#endif
