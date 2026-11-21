// The definition the property tables construct for "sInt8" members.
#ifndef GAME_CSINT8PROPERTYDEF_H
#define GAME_CSINT8PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSInt8PropertyDef : public cFloatPropertyDef {
public:
    cSInt8PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSInt8PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
