// Reflected class (cResourceTypes).
// A resource referred to by name from other classes' members.
#ifndef GAME_SSAMPLERESOURCE_H
#define GAME_SSAMPLERESOURCE_H

#include "game/cResource.h"
#include "game/cFxString8.h"
#include "game/cObjectCreateArgs.h"
#include "game/cClassDescriptor.h"

class sSampleResource : public cResource {
public:
    sSampleResource() {}
    sSampleResource(const char*, const char*, void (*)(cPropertyDef*), int, int, int);
        // (typeName, name, registerFn, offset, count, elemSize): the member definitions of the property tables

    REFLECT_DECLARE(sSampleResource)
    virtual ~sSampleResource();
    virtual int skipsSave(); // 1 (cReflect's is 0): save() skips the resource
    virtual void setHandle(void*, cResource*, int); // (object, resource, index)

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static void** slotAddress(void* object, int offset, int index);

    static cTypeList sBaseTypes;

  cFxString8 mName;      // registered member "mName"
};

#endif
