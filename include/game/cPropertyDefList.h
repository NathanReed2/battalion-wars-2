// Head of a singly linked list of property definitions (one bucket of a class descriptor's table), linked through
// cPropertyDef::mpNext. The destructor unlinks every node.
#ifndef GAME_CPROPERTYDEFLIST_H
#define GAME_CPROPERTYDEFLIST_H

class cPropertyDef;

class cPropertyDefList {
public:
    cPropertyDefList();
    ~cPropertyDefList();

  cPropertyDef* mpHead;
};

#endif
