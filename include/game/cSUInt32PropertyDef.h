// The definition the property tables construct for "sUInt32" members.
#ifndef GAME_CSUINT32PROPERTYDEF_H
#define GAME_CSUINT32PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSUInt32PropertyDef : public cFloatPropertyDef {
public:
    cSUInt32PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
    ~cSUInt32PropertyDef();
};

#endif
