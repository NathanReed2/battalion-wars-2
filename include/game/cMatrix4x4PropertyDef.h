// The definition the property tables construct for "cMatrix4x4" members.
#ifndef GAME_CMATRIX4X4PROPERTYDEF_H
#define GAME_CMATRIX4X4PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cMatrix4x4PropertyDef : public cFloatPropertyDef {
public:
    cMatrix4x4PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cMatrix4x4PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
