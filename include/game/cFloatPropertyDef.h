#ifndef GAME_CFLOATPROPERTYDEF_H
#define GAME_CFLOATPROPERTYDEF_H

#include "game/cPropertyDef.h"

// Typed definitions. Each constructor stores its vtable and then calls registerFn(this), which files the definition in its class.
// fixupValues and readValues are pure, getByteSize gives the byte size.
class cFloatPropertyDef : public cPropertyDef {
public:
    cFloatPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                      int offset, int count, int elemSize);
    ~cFloatPropertyDef();

    virtual int kind();
    virtual void write(cWriter*);
    virtual void write(cWriter*, void*);
    virtual void fixupValues() = 0;
    virtual int getByteSize(void*);                                  // mCount * mElemSize; the string classes read the object
    virtual void readValues(void*, void*) = 0;
};

// Each typed definition overrides getString, setString, fixupValues,
// getByteSize and readValues, declared in its own header and kept out of line.

#endif
