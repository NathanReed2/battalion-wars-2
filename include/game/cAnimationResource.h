// Reflected class.
// A resource referred to by name from other classes' members.
#ifndef GAME_CANIMATIONRESOURCE_H
#define GAME_CANIMATIONRESOURCE_H

#include "game/cResource.h"
#include "game/cFxString8.h"
#include "game/cObjectCreateArgs.h"
#include "game/cClassDescriptor.h"

class cAnimationResource : public cResource {
public:
    cAnimationResource() {}
    cAnimationResource(const char*, const char*, void (*)(cPropertyDef*), int, int, int);
        // (typeName, name, registerFn, offset, count, elemSize): the member definitions of the property tables
    REFLECT_DECLARE(cAnimationResource)
    virtual ~cAnimationResource();
    virtual int skipsSave(); // 1 (cReflect's is 0), save() skips the resource
    virtual void setHandle(void*, cResource*, int); // cResource's pure virtual; (object, resource, index)

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static void** slotAddress(void* object, int offset, int index);

    static cTypeList sBaseTypes;

  cFxString8 mName;      // registered member "mName"
};

#endif
