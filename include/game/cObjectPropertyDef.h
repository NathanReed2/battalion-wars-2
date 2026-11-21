#ifndef GAME_COBJECTPROPERTYDEF_H
#define GAME_COBJECTPROPERTYDEF_H

#include "game/cPropertyDef.h"

// Definition constructed by the class' property table for an object member.
class cObjectPropertyDef : public cPropertyDef {
public:
    cObjectPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                       int offset, int count, int elemSize);
    ~cObjectPropertyDef();

    virtual int kind();
    virtual cFxStringBuf getString(void*, int);
    virtual void setString(void*, const cFxString&, int);
    virtual void write(cWriter*);
    virtual void write(cWriter*, void*);
    virtual u32 getObject(void*, int);                                   // the word at offset + index * 4
    virtual u32* getAddress(void*, int);
};

#endif
