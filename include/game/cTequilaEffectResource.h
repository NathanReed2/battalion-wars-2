// A resource referred to by name from other classes' members.
#ifndef GAME_CTEQUILAEFFECTRESOURCE_H
#define GAME_CTEQUILAEFFECTRESOURCE_H

#include "game/cResource.h"
#include "game/cFxString8.h"
#include "game/cObjectCreateArgs.h"
#include "game/cClassDescriptor.h"

class cTequilaEffectResource : public cResource {
public:
    cTequilaEffectResource() {}
    cTequilaEffectResource(const char*, const char*, void (*)(cPropertyDef*), int, int, int);
        // the member definitions of the property tables

    REFLECT_DECLARE(cTequilaEffectResource)
    virtual ~cTequilaEffectResource();
    virtual int skipsSave(); // 1: save() skips the resource
    virtual void setHandle(void*, cResource*, int); // (object, resource, index)

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static void** slotAddress(void* object, int offset, int index);

    static cTypeList sBaseTypes;

  cFxString8 mName;
};

extern "C" void __dt__22cTequilaEffectResourceFv(cTequilaEffectResource* self, int deleteFlag);    // the destructor with its delete flag

#endif
