#ifndef GAME_CENUMPROPERTYDEF_H
#define GAME_CENUMPROPERTYDEF_H

#include "game/cPropertyDef.h"

class cEnumPropertyDef : public cPropertyDef {
public:
    cEnumPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                     int offset, int count, int elemSize);
    ~cEnumPropertyDef();

    virtual int kind();
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);            // the value is a cFxStringBuf (cReflect.h types it cFxString)
    virtual void write(cWriter*);
    virtual void write(cWriter*, void*);                              // <Enum name type elements> with an <Item> per element
    virtual int getValue(void*, int);                                   // (object, index) the element's number
    virtual int setValue(void*, int, int);                              // (object, number, index) stores the number; returns 0
};

#endif
