// A resource referred to by name from other classes' members.
#ifndef GAME_CNODEHIERARCHYRESOURCE_H
#define GAME_CNODEHIERARCHYRESOURCE_H

#include "game/cResource.h"
#include "game/cFxString8.h"
#include "game/cObjectCreateArgs.h"
#include "game/cClassDescriptor.h"

class cNodeHierarchyResource : public cResource {
public:
    cNodeHierarchyResource() {}
    cNodeHierarchyResource(const char*, const char*, void (*)(cPropertyDef*), int, int, int);
        // (typeName, name, registerFn, offset, count, elemSize): the member definitions of the property tables

    REFLECT_DECLARE(cNodeHierarchyResource)
    virtual ~cNodeHierarchyResource();
    virtual int skipsSave(); // 1: save() skips the resource
    virtual void setHandle(void*, cResource*, int); // (object, resource, index)

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static void** slotAddress(void* object, int offset, int index);

    static cTypeList sBaseTypes;

  cFxString8 mName;
};

extern "C" void __dt__22cNodeHierarchyResourceFv(cNodeHierarchyResource* self, int deleteFlag);    // the destructor with its delete flag

#endif
