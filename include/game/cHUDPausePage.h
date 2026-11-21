// A HUD component that fades (base cHUDMenuPage) with a two-item list and a group of three lists; it switches between the
// two.
#ifndef GAME_CHUDPAUSEPAGE_H
#define GAME_CHUDPAUSEPAGE_H

#include "game/cHUDMenuPage.h"
#include "game/cHUDYesNoList.h"
#include "game/cHUDPauseMenuGroup.h"

class cHUDPausePage : public cHUDMenuPage {
public:
    cHUDPausePage(int, cHUD*);
    virtual ~cHUDPausePage();
    virtual void render();
    virtual void hide(s8 flag, bool feedback);
#if BUILD_VERSION >= BW2_JP
    virtual int isListInactive();                   // JP: the shown list's mbInactive
#endif
    virtual void updatePage();

    void select(cItemListBase*);                     // makes the list the next one and starts the switch

  cHUDYesNoList mTexts;
  cHUDPauseMenuGroup mGroup;
  cItemListBase* mpCurrent;            // the list that is shown (mTexts / mGroup)
  cItemListBase* mpNext;
  f32 mTimer;
  sVec2 mComponentPos;                      // the component's position
  u8 mSwitching;                      // 1 from select
};

#endif
