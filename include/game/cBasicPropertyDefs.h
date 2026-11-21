// The functions of cBasicPropertyDefs.cpp that other files call.
#ifndef GAME_CBASICPROPERTYDEFS_H
#define GAME_CBASICPROPERTYDEFS_H

#include "game/gtypes.h"

class cClassDescriptor;
struct cObjectCreateArgs;
class cPropertyGroup;
class cReflect;

class cFxString;

extern "C" {
void fxStringNarrow(const cFxString& string, char* out, u32 capacity);
cReflect* classDescriptorCreateObject(cClassDescriptor* descriptor, cObjectCreateArgs args);  // calls the class's factory; the object goes into its object list
int classDescriptorGetNameHash(const cClassDescriptor* descriptor);  // hash of the class name
void classDescriptorAddGroup(cClassDescriptor* descriptor, cPropertyGroup* group);
void classDescriptorForgetObjects(cClassDescriptor* descriptor);  // empties the class's object list
void classDescriptorOrderAfterBases(cClassDescriptor* descriptor);
void classDescriptorVisitObjects(cClassDescriptor* descriptor, void* visitor);
int singlyLinkedListPush(void* list, void* node, int linkOffset);  // (list, node, link offset); returns 1
}

#endif
