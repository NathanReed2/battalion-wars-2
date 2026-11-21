// The recursive walks of the node trees (cBlockAllocator): contact nodes, model nodes. Each calls the callback with a node, the
// node above it (0 at the top) and the caller's query, then walks the children and the siblings. modelNodeTreeWalk, the
// walk of the model tree, is declared in sNodeTagQuery.h with its typed arguments.
#ifndef GAME_TREE_WALKS_H
#define GAME_TREE_WALKS_H

#include "game/net/sTreeNode.h"

extern "C" {
void treeWalk(sTreeNode*, void (*)(sTreeNode*, sTreeNode*, void*), sTreeNode*, void*);   // (node, callback, parent, query)
int treeWalkUntilNonZero(sTreeNode*, int (*)(sTreeNode*, sTreeNode*, void*), sTreeNode*, void*);
}

#endif
