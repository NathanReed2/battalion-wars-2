// The definition the property tables construct for "sUInt8" members.
#ifndef GAME_CSUINT8PROPERTYDEF_H
#define GAME_CSUINT8PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSUInt8PropertyDef : public cFloatPropertyDef {
public:
    cSUInt8PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSUInt8PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
