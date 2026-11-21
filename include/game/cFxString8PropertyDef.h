// Property definition class of the string members ("cFxString8"). Its constructor
// is cFloatPropertyDef's, then it stores its own vtable.
#ifndef GAME_CFXSTRING8PROPERTYDEF_H
#define GAME_CFXSTRING8PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cFxString8PropertyDef : public cFloatPropertyDef {
public:
    cFxString8PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*), int offset, int count,
                 int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
    virtual ~cFxString8PropertyDef();
};

#endif
