// A list of two text items.
#ifndef GAME_CHUDYESNOLIST_H
#define GAME_CHUDYESNOLIST_H

#include "game/cItemList.h"

class cHUDTextLine;

class cHUDYesNoList : public cItemList {
public:
    cHUDYesNoList(cHUD*);
    virtual void render();
    virtual bool activateSelection();                            // the first item is selected
    virtual void setAlpha(f32);                         // the alpha of both items
    virtual void resetSelection();                            // the selected item stops hovering, the second one is selected

  cHUDTextLine* mpTexts[2];            // two items, the list's items
  int mTitleId;                        // the string drawn 155 above the list
};

#endif
