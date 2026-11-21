// ~cClassDescriptor and the destructors of its members. Included by cDamageableBase.cpp.
#ifndef GAME_CDAMAGEABLEBASEIMPL_CCLASSDESCRIPTOR_H
#define GAME_CDAMAGEABLEBASEIMPL_CCLASSDESCRIPTOR_H

void damageableDescriptorSectionStart() {
}

// the members go in reverse order (the two name strings, the object chain, the group list, the property tables)
inline cObjectChain::~cObjectChain() {
    slistUnlinkAll(this, 8);
}

inline cPropertyGroupList::~cPropertyGroupList() {
    slistUnlinkAll(this, 0);
}

inline cClassDescriptor::~cClassDescriptor() {
}

#endif
