// A HUD component with a list of items.
#ifndef GAME_CHUDPOPUPBOX_H
#define GAME_CHUDPOPUPBOX_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cHUDPopupBoxList.h"

class cHUD;
class cHUDTextLine;

class cHUDPopupBox : public cHUDComponent {
public:
    cHUDPopupBox(cHUD* hud, int value);
    virtual ~cHUDPopupBox();
    virtual void render();
    virtual void update();

  cHUD* mpHud;                         // the constructor's hud
  cHUDTextLine* mpItem;                // the text item of the list (a cHUDFramedText from the HUD pool, text 0x4F)
  u8 mbActive;                           // set while the list is active
  s32 mTextId;                          // 11 after construction
  void (*mpCallback)();                // called and cleared when the list's index is 0
  u32 mPageId;
  cHUDPopupBoxList mList;
};

#endif
