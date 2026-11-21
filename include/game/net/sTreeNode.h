// A node of the object tree: next sibling, first child and an owner whose id
// names the player or side.
#ifndef GAME_NET_STREENODE_H
#define GAME_NET_STREENODE_H

#include "game/gtypes.h"

struct sNodeOwner {
  u8 pad_000[0x150];
  u16 mId;
};

struct sTreeNode {
  sTreeNode* mpNext;
  sTreeNode* mpChild;
  u8 pad_08[8];
  sNodeOwner* mpOwner;
};

// Output of collectNodes: two write cursors (nodes, their parents) and a limited count of nodes with a given owner id.
struct sNodeCollect {
  sTreeNode** mpNodes;
  sTreeNode** mpParents;
  u8 mOwnerId;
  u8 mCount;
  u8 mMax;
};

// the node predicate of the draw (cAnimatedModel filter): is the owner a player's
bool isPlayerOwned(sTreeNode*, void* data);    // (node, data): a joint filter of modelDrawJoints, the data unread

// collects nodes of one owner id below `node`; subtrees under an owner listed in skipIds are not entered.
void collectNodes(sTreeNode* node, sTreeNode* parent, sNodeCollect* out, const u8* skipIds, u32 skipCount);

#endif
