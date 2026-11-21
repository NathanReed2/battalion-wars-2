// The definition the property tables construct for "sInt16" members.
#ifndef GAME_CSINT16PROPERTYDEF_H
#define GAME_CSINT16PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSInt16PropertyDef : public cFloatPropertyDef {
public:
    cSInt16PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSInt16PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
