// Clears a pool node. The pool lists' rings call it for their
// used and free heads (cStreamLists.h, cMusicPlaylist.h).
#include "game/cPoolNode.h"

extern "C" void poolNodeClear(sPoolNode* node) {
    node->mpNext = 0;
    node->mpPrev = 0;
    node->mpOwner = 0;
    node->mSize = 0;
}
