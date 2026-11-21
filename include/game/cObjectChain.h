// Head of the singly linked list of a class' objects.
#ifndef GAME_COBJECTCHAIN_H
#define GAME_COBJECTCHAIN_H

class cObjectHeader;

class cObjectChain {
public:
    cObjectChain();
    ~cObjectChain();                // unlinks every object

  cObjectHeader* mpHead;
};

#endif
