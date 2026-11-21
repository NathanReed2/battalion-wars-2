// The definition the property tables construct for "sVector4" members.
#ifndef GAME_CSVECTOR4PROPERTYDEF_H
#define GAME_CSVECTOR4PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSVector4PropertyDef : public cFloatPropertyDef {
public:
    cSVector4PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSVector4PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
