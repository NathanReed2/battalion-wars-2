// Reflection support: the enum types (cEnumDescriptor and their values cEnumValue), the enum property definition and
// the enum "eBoolean". The value nodes allocate from a scratch arena and never free.
#include "game/cEnumDescriptor.h"
#include "game/cEnumPropertyDef.h"
#include "game/cReflectionManager.h"
#include "game/cWriter.h"

inline int Abs(int x) {
    return x < 0 ? -x : x;
}

cEnumValue::cEnumValue() {}

cEnumValue::cEnumValue(const cFxString& name, s32 value) : mpNext(0), mName(name), mValue(value) {}

void cEnumValue::operator delete(void*) {}

// as cTypeLink::operator|
cEnumValue& cEnumValue::operator|(const cEnumValue& next) {
    cEnumValue* last = mpNext;
    if (last) {
        while (last->mpNext) {
            last = last->mpNext;
        }
    } else {
        last = this;
    }
    last->mpNext = const_cast<cEnumValue*>(&next);
    return *this;
}

cEnumValue* cEnumValue::clone() const {
    cEnumValue* copy = new cEnumValue;
    copy->mpNext = mpNext;
    copy->mName = mName;
    copy->mValue = mValue;
    return copy;
}

cEnumDescriptor::cEnumDescriptor(const cFxString& name, const cEnumValue& values) : mpNext(0), mName(name) {
    cEnumValue* last[8];
    for (int i = 0; i < 8; i++) {
        mpValue[i] = 0;
        last[i] = 0;
    }
    for (const cEnumValue* value = &values; value; value = value->mpNext) {
        cEnumValue* copy = value->clone();
        copy->mpNext = 0;
        int bucket = Abs(copy->mName.hash());
        if (bucket < 0) {
            bucket = -bucket;
        }
        bucket %= 8;
        if (!last[bucket]) {
            mpValue[bucket] = copy;
        } else {
            last[bucket]->mpNext = copy;
        }
        last[bucket] = copy;
    }
    cReflectionManager::get().addEnum(this);
}

cEnumValue* cEnumDescriptor::find(const cFxString& name) const {
    int bucket = Abs(name.hash());
    bucket %= 8;
    for (cEnumValue* value = mpValue[bucket]; value; value = value->mpNext) {
        if (value->mName.mpRep == name.mpRep) {
            return value;
        }
    }
    return 0;
}

cFxString cEnumDescriptor::getName(int number) const {
    for (int i = 0; i < 8; i++) {
        for (cEnumValue* value = mpValue[i]; value; value = value->mpNext) {
            if (number == value->mValue) {
                return value->mName;
            }
        }
    }
    return asString(gNoValue);
}

int cEnumDescriptor::getValue(const cFxString& name) const {
    cEnumValue* value = find(name);
    if (value) {
        return value->mValue;
    }
    return -12345678;
}

// the enum element at object + offset of an array of elements of the given size in bytes
// The byte case sums the offset and the address as integers, offset first: a pointer + int puts the pointer first
int reflectReadEnum(void* object, int offset, int size, int index) {
    switch (size) {
    case 1:
        return ((s8*)(offset + (u32)object))[index];
    case 2:
        return ((s16*)((char*)object + offset))[index];
    case 4:
        return ((s32*)((char*)object + offset))[index];
    }
    return 0;
}

// The byte case as in reflectReadEnum
int reflectWriteEnum(void* object, int offset, int size, int index, int value) {
    switch (size) {
    case 1:
        ((s8*)(offset + (u32)object))[index] = value;
        break;
    case 2:
        ((s16*)((char*)object + offset))[index] = value;
        break;
    case 4:
        ((s32*)((char*)object + offset))[index] = value;
        break;
    }
    return 0;
}

cEnumPropertyDef::cEnumPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                   int offset, int count, int elemSize)
    : cPropertyDef(typeName, name, offset, count, elemSize) {
    registerFn(this);
}

cEnumPropertyDef::~cEnumPropertyDef() {}

void cEnumPropertyDef::write(cWriter* writer) {
    writeHeader(writer, gXmlTagEnum);
}

// <Enum name type elements> with an <Item> per element
void cEnumPropertyDef::write(cWriter* writer, void* object) {
    writer->beginElement(gXmlTagEnum, cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagName, cFxStringBuf(getName()), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagType, cFxStringBuf(getTypeName()), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagElements, formatNumber((s64)mCount), cFxStringEmpty<cFxString>::sValue);
    for (int i = 0; i < mCount; i++) {
        writer->beginElement(gXmlTagItem, cFxStringEmpty<cFxString>::sValue);
        writer->writeText(getString(object, i));
        writer->endElement(gXmlTagItem, cFxStringEmpty<cFxString>::sValue);
    }
    writer->endElement(gXmlTagAttribute, cFxStringEmpty<cFxString>::sValue);     // closes with "Attribute", not "Enum"
}

cFxStringBuf cEnumPropertyDef::getString(void* object, int index) {
    cEnumDescriptor* type = cReflectionManager::get().findEnum(getTypeName());
    int value = reflectReadEnum(object, getOffset(), getElemSize(), index);
    return cFxStringBuf(type->getName(value));
}

void cEnumPropertyDef::setString(void* object, const cFxString& text, int index) {
    cEnumDescriptor* type = cReflectionManager::get().findEnum(getTypeName());
    int value = type->getValue(cFxString(reinterpret_cast<const cFxStringBuf&>(text)));
    if (value != -12345678) {
        reflectWriteEnum(object, getOffset(), getElemSize(), index, value);
    }
}

int cEnumPropertyDef::getValue(void* object, int index) {
    return reflectReadEnum(object, getOffset(), getElemSize(), index);
}

int cEnumPropertyDef::setValue(void* object, int value, int index) {
    return reflectWriteEnum(object, getOffset(), getElemSize(), index, value);
}

int cEnumPropertyDef::kind() {
    return 4;
}

// (static initialiser)
#pragma inlineforsize on
static cEnumDescriptor sBoolean("eBoolean", cEnumValue("eFalse", 0) | cEnumValue("eTrue", 1));
