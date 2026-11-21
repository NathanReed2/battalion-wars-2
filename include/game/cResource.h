// Base of the resource classes. A resource is also a property definition for members that refer to
// a resource by name; the derived class resolves the name (setHandle). The name is the derived class' member.
#ifndef GAME_CRESOURCE_H
#define GAME_CRESOURCE_H

#include "game/cReflect.h"
#include "game/cPropertyDef.h"

class cWriter;

class cResource : public cReflect, public cPropertyDef {
public:
    cResource() {}
    cResource(const char*, const char*, void (*)(cPropertyDef*), int, int, int);
        // (typeName, name, registerFn, offset, count, elemSize): the constructor of a resource member definition
    virtual ~cResource();
    virtual int kind();                                                 // 1
    virtual void setHandle(void*, cResource*, int) = 0;                 // (object, resource, index)
    virtual cFxStringBuf getString(void*, int);                         // the empty string
    virtual void setString(void*, const cFxString&, int);
    virtual void write(cWriter*);
    virtual void write(cWriter*, void*);                                // empty
};

#endif
