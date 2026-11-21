// Head of the singly linked list of class descriptors in base-first order (kept by the reflection manager),
// linked through the descriptors. Built by cReflectionManager::orderClasses.
#ifndef GAME_CCLASSDESCRIPTORLIST_H
#define GAME_CCLASSDESCRIPTORLIST_H

class cClassDescriptor;

class cClassDescriptorList {
public:
    ~cClassDescriptorList();                // unlinks every descriptor

  cClassDescriptor* mpHead;
};

#endif
