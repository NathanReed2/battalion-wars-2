#ifndef GAME_CPROPERTYGROUP_H
#define GAME_CPROPERTYGROUP_H

#include "game/cFxString.h"
#include "game/cFxStringBuf.h"

class cClassDescriptor;
class cPropertyDef;
class cWriter;

// A named set of property definitions: the definitions constructed while it is the current group are filed under it.
// The class descriptor keeps the groups in a list.
class cPropertyGroup {
public:
    cPropertyGroup(const cFxString& name, const cFxStringBuf& description, cClassDescriptor* descriptor);
    ~cPropertyGroup();
    int addProperty(cPropertyDef*);                                  // appends to the group's definitions
    void write(cWriter*, void*);                                     // <Group name> with the values of the object's members

  cPropertyGroup* mpNext;                  // the descriptor's list (cClassDescriptor::writeProperties walks it)
  cFxString mName;
  cFxStringBuf mDescription;
  cPropertyDef* mpFirst;                   // the group's definitions, linked through cPropertyDef::mpNextInGroup
};

// Head of the descriptor's list of groups, linked through cPropertyGroup::mpNext.
class cPropertyGroupList {
public:
    cPropertyGroupList();
    ~cPropertyGroupList();

  cPropertyGroup* mpHead;
};

#endif
