// The definition the property tables construct for "sUInt16" members.
#ifndef GAME_CSUINT16PROPERTYDEF_H
#define GAME_CSUINT16PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSUInt16PropertyDef : public cFloatPropertyDef {
public:
    cSUInt16PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSUInt16PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
