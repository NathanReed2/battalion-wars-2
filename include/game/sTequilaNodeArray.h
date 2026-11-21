// A stack list of the nodes a node refers to (a count and room for 100 pointers; the count is kept
// in memory next to the array).
#ifndef GAME_STEQUILANODEARRAY_H
#define GAME_STEQUILANODEARRAY_H

class cTequilaNode;

struct sTequilaNodeArray {
    sTequilaNodeArray() : mCount(0) {}
    void add(cTequilaNode* node) {
        if (node) {
            mNodes[mCount++] = node;
        }
    }
    cTequilaNode* get(int index) const {
        if (index >= mCount) {
            return 0;
        }
        return mNodes[index];
    }

  int mCount;
  cTequilaNode* mNodes[100];
};

#endif
