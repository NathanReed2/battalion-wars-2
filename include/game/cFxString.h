#ifndef GAME_CFXSTRING_H
#define GAME_CFXSTRING_H

#include "game/cFxStringRep.h"

class cFxStringBuf;
class cFxString;

// What an empty string reads as.
inline u16* fxEmptyString16() { return (u16*)L""; }

extern "C" void fxStringIntern16(cFxString* string, const u16* chars, int length);   // the interned rep of the characters

// Reference-counted UTF-16 string handle (a single pointer to the shared buffer).
class cFxString {
public:
    cFxString();
    cFxString(const cFxString& other);
    cFxString(const char* ascii);
    cFxString(const cFxStringBuf&);         // the interned string with the buffer's characters
    cFxString(const char* chars, int count);   // the interned string of count characters
    cFxString(const u16* chars, int length) { fxStringIntern16(this, chars, length); }   // inline
    ~cFxString();
    cFxString& operator=(const cFxString& other);
    int hash() const;                       // 37 * h + c over the characters, absolute value

    // as cFxStringBuf's; read on the string itself, not through a buffer cast
    const u16* chars() const { return mpRep ? mpRep->chars() : fxEmptyString16(); }
    u32 length() const { return mpRep ? (((u32*)mpRep->mpChars)[-1] >> 1) - 1 : 0; }

  cFxStringRep* mpRep;
};

// The empty string of each string class: a template's static member, which the defining unit's static
// initialiser builds behind a guard byte
template <class T> struct cFxStringEmpty {
    static T sValue;
};

extern cFxString gXmlTagObject;         // "Object": the element tag of a saved object
extern cFxString gXmlTagType;           // "type": attribute holding the class name
extern cFxString gXmlTagId;             // "id": attribute holding the object id
extern cFxString gXmlTagAttribute;      // "Attribute"
extern cFxString gXmlTagName;           // "name"
extern cFxString gXmlTagElements;       // "elements"
extern cFxString gXmlTagItem;           // "Item"
extern cFxString gXmlTagEnum;           // "Enum"
extern cFxString gXmlTagShortdesc;      // "shortdesc"
extern cFxString gXmlTagLongdesc;       // "longdesc"
extern cFxString gXmlTagGroup;          // "Group"
extern cFxString gXmlTagDescription;    // "description"
extern cFxString gXmlTagPointer;        // "Pointer"
extern cFxString gXmlTagResource;       // "Resource"

#endif
