// A HUD component with a list of items.
#ifndef GAME_CHUDMODALLIST_H
#define GAME_CHUDMODALLIST_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cHUDModalListItems.h"

class cHUDTextLine;
class cHUD;

class cHUDModalList : public cHUDComponent {
public:
    cHUDModalList(cHUD*, int);                       // the list gets the int and the HUD
    virtual ~cHUDModalList();
    virtual void render();
    virtual void update();                          // steps the list while mbActive is set

  cHUDTextLine* mpText;                // the text line of an item
  u8 mbActive;
  int mTextId;                          // 0xCE after construction
  cHUDModalListItems mList;
};

#endif
