#ifndef GAME_CGUILISTBOXLINE_H
#define GAME_CGUILISTBOXLINE_H

#include "game/sGUIListColumn.h"

// One line of a cGUIListBoxWidget (11 per list box): the texts of its columns, the look
// it is drawn with, and whether the data script has to fill it again.
class cGUIListBoxLine {
public:
    cGUIListBoxLine();
    ~cGUIListBoxLine();

  sGUIListColumn mColumns[4];
  int mLook;                           // 0 normal, 1 passive (starts 1); drawn as 2 active / 3 selected by the item
  u8 mDirty;                           // set: runDataScript asks the data script for the line (starts 1)
};

#endif
