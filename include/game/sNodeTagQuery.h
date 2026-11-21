// Collects the nodes of a model tree whose tag is `mType`, up to `mMaximum` (the callback modelNodeCollectByType fills the arrays).
#ifndef GAME_SNODETAGQUERY_H
#define GAME_SNODETAGQUERY_H

#include "game/gtypes.h"

struct cModelNode;

struct sNodeTagQuery {
  cModelNode** mpNodes;            // where the matches go
  cModelNode** mpParents;          // and their parents (0: not wanted)
  u8 mType;
  u8 mCount;
  u8 mMaximum;
};

extern "C" {
// Walks the node tree (next sibling at +0, first child at +4), calling the callback with each node, its parent and the query.
void modelNodeTreeWalk(cModelNode* node, void (*callback)(cModelNode*, cModelNode*, sNodeTagQuery*), cModelNode* parent, sNodeTagQuery* query);
void modelNodeCollectByType(cModelNode* node, cModelNode* parent, sNodeTagQuery* query);
}

#endif
