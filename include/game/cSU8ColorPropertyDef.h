// The definition the property tables construct for "cU8Color" members.
#ifndef GAME_CSU8COLORPROPERTYDEF_H
#define GAME_CSU8COLORPROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSU8ColorPropertyDef : public cFloatPropertyDef {
public:
    cSU8ColorPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    ~cSU8ColorPropertyDef() {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
};

#endif
