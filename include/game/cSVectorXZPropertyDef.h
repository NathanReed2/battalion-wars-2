// The definition the property tables construct for "sVectorXZ" members.
#ifndef GAME_CSVECTORXZPROPERTYDEF_H
#define GAME_CSVECTORXZPROPERTYDEF_H

#include "game/cFloatPropertyDef.h"

class cSVectorXZPropertyDef : public cFloatPropertyDef {
public:
    cSVectorXZPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                 int offset, int count, int elemSize)
        : cFloatPropertyDef(typeName, name, registerFn, offset, count, elemSize) {}
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void fixupValues();
    virtual int getByteSize(void*);
    virtual void readValues(void*, void*);
    ~cSVectorXZPropertyDef();
};

#endif
