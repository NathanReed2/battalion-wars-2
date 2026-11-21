// The definition the property tables construct for "cFxString16" members: an inline constructor that stores its
// vtable over the base's, and a destructor.
#ifndef GAME_CFXSTRING16PROPERTYDEF_H
#define GAME_CFXSTRING16PROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cFxString16PropertyDef : public cFloatPropertyDef {
public:
    cFxString16PropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cFxString16PropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
