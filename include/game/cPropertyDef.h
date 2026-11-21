#ifndef GAME_CPROPERTYDEF_H
#define GAME_CPROPERTYDEF_H

#include "game/cFxString.h"
#include "game/cFxStringBuf.h"

class cWriter;

// Property definition: one registered member of a class.
// Each subclass adds its own virtuals; cResource has it as its second base.
class cPropertyDef {
public:
    cPropertyDef();                                                  // no name, not filed in a group
    cPropertyDef(const char*, const char*, int, int, int);   // type name, name, offset, count, element size
    virtual ~cPropertyDef();
    virtual int kind();                                               // 0; float 1, object 2, enum 4
    virtual cFxStringBuf getString(void*, int) = 0;                   // (object, index)
    virtual void setString(void*, const cFxString&, int) = 0;         // (object, value, index)
    virtual void write(cWriter*) = 0;                                 // writes the definition's header
    virtual void write(cWriter*, void*) = 0;                          // (writer, object) writes the values

    const cFxString& getName() const;
    const cFxString& getTypeName() const;
    int getOffset() const;
    int getCount() const;
    int getElemSize() const;
    int hash() const;           // as cFxString::hash of the name; the class descriptor files the definition by it
    void writeHeader(cWriter*, const cFxString&);   // (writer, element tag)

  cPropertyDef* mpNext;
  cPropertyDef* mpNextInGroup;     // cPropertyGroup::addProperty links through it
  cFxString mName;
  cFxString mTypeName;
  int mOffset;
  int mCount;
  int mElemSize;
};

#endif
