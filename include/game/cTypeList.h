#ifndef GAME_CTYPELIST_H
#define GAME_CTYPELIST_H

class cTypeLink;

class cTypeList {
public:
    cTypeList();                                                    // empty
    cTypeList(const cTypeLink& first);                              // a copy of the chain

  cTypeLink* mpHead;
};

#endif
