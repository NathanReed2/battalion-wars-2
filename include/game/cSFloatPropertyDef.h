#ifndef GAME_CSFLOATPROPERTYDEF_H
#define GAME_CSFLOATPROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

// The definition the property tables construct for "sFloat" members.
class cSFloatPropertyDef : public cFloatPropertyDef {
public:
    cSFloatPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                       int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSFloatPropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
