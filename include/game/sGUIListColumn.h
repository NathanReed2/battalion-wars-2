#ifndef GAME_SGUILISTCOLUMN_H
#define GAME_SGUILISTCOLUMN_H

#include "game/cFxStringBuf.h"

// The text of one column of a cGUIListBoxLine.
struct sGUIListColumn {
    sGUIListColumn();
    ~sGUIListColumn();

  cFxStringBuf mText;
};

#endif
