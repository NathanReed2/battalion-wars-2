// Property definitions of the basic member types (cFloatPropertyDef and the classes the property tables construct for
// sInt8 .. sFloat, the strings, the vectors and the colour) and the reflection class descriptor.
#include "game/gtypes.h"
#include "game/cFlagValue.h"
#include "game/cReflectVisitor.h"
#include "game/cFloatPropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cSInt16PropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSUInt16PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cFxString8PropertyDef.h"
#include "game/cFxString16PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSVectorXZPropertyDef.h"
#include "game/cMatrix4x4PropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cFxString8.h"
#include "game/cFxStringBuf.h"
#include "game/cWriter.h"
#include "game/fxstring_calls.h"
#include "game/GUIScript.h"
#include "game/net/placement_new.h"
#include "game/cClassDescriptor.h"
#include "game/cReflectionManager.h"
#include "game/cFlagsDescriptor.h"
#include "game/cReflect.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cResource.h"
#include "game/cObjectPropertyDef.h"
#include "game/cBasicPropertyDefs.h"
#include "game/fxString.h"

extern "C" int sscanf(const char*, const char*, ...);
extern "C" void* memcpy(void*, const void*, unsigned long);

// A value read from the level file's bytes (big-endian). The 32-bit forms take bytes 0 and 1 and then the words at +8
// and +12 (not bytes 2 and 3).
extern "C" {
u16 readBigEndianU16(const void* p) {
    const u8* b = (const u8*)p;
    return (b[0] << 8) | b[1];
}

s16 readBigEndianS16(const void* p) {
    const u8* b = (const u8*)p;
    return (b[0] << 8) | b[1];
}

u32 readBigEndianU32(const void* p) {
    const u8* b = (const u8*)p;
    const u32* w = (const u32*)p;
    return (b[0] << 24) | (b[1] << 16) | (w[2] << 8) | w[3];
}

s32 readBigEndianS32(const void* p) {
    const u8* b = (const u8*)p;
    const u32* w = (const u32*)p;
    return (b[0] << 24) | (b[1] << 16) | (w[2] << 8) | w[3];
}

f32 readBigEndianF32(void* p) {
    u8* b = (u8*)p;
    u32* w = (u32*)p;
    union {
        u32 i;
        f32 f;
    } v;
    v.i = (b[0] << 24) | (b[1] << 16) | (w[2] << 8) | w[3];
    return v.f;
}
}

cFloatPropertyDef::cFloatPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                     int offset, int count, int elemSize)
    : cPropertyDef(typeName, name, offset, count, elemSize) {
    registerFn(this);
}

cFloatPropertyDef::~cFloatPropertyDef() {}

void cFloatPropertyDef::write(cWriter* writer) {
    writeHeader(writer, gXmlTagAttribute);
}

// <Attribute name type elements> with an <Item> per element
void cFloatPropertyDef::write(cWriter* writer, void* object) {
    writer->beginElement(gXmlTagAttribute, cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagName, cFxStringBuf(getName()), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagType, cFxStringBuf(getTypeName()), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagElements, formatNumber((s64)mCount), cFxStringEmpty<cFxString>::sValue);
    for (int i = 0; i < mCount; i++) {
        writer->beginElement(gXmlTagItem, cFxStringEmpty<cFxString>::sValue);
        writer->writeText(getString(object, i));
        writer->endElement(gXmlTagItem, cFxStringEmpty<cFxString>::sValue);
    }
    writer->endElement(gXmlTagAttribute, cFxStringEmpty<cFxString>::sValue);
}

// sInt8
cFxStringBuf cSInt8PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatNumber(((s8*)object + offset)[index]);
}

void cSInt8PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((s8*)object + offset)[index] = fxString16ParseSigned(asBuffer(value), 0, -1);
    }
}

void cSInt8PropertyDef::readValues(void* object, void* data) {
    int offset = getOffset();
    memcpy((u8*)object + offset, data, getCount() * getElemSize());
}

void cSInt8PropertyDef::fixupValues() {}

int cSInt8PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

int cFloatPropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cSInt16PropertyDef
cFxStringBuf cSInt16PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatNumber(((s16*)((u8*)object + offset))[index]);
}

void cSInt16PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((s16*)((u8*)object + offset))[index] = fxString16ParseSigned(asBuffer(value), 0, -1);
    }
}

void cSInt16PropertyDef::readValues(void* object, void* data) {
    int count;
    s16* src = (s16*)((u8*)object + getOffset());
    count = getCount();
    while (count > 0) {
        *(s16*)data = readBigEndianS16(src);
        count--;
        data = (s16*)data + 1;
        src++;
    }
}

void cSInt16PropertyDef::fixupValues() {}

int cSInt16PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cSInt32PropertyDef
cFxStringBuf cSInt32PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatNumber(((s32*)((u8*)object + offset))[index]);
}

void cSInt32PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((s32*)((u8*)object + offset))[index] = fxString16ParseSigned(asBuffer(value), 0, -1);
    }
}

void cSInt32PropertyDef::readValues(void* object, void* data) {
    int count;
    s32* src = (s32*)((u8*)object + getOffset());
    count = getCount();
    while (count > 0) {
        *(s32*)data = readBigEndianS32(src);
        count--;
        data = (s32*)data + 1;
        src++;
    }
}

void cSInt32PropertyDef::fixupValues() {}

int cSInt32PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// sUInt8
cFxStringBuf cSUInt8PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatNumber((s64)((u8*)object + offset)[index]);
}

void cSUInt8PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((u8*)object + offset)[index] = fxString16ParseSigned(asBuffer(value), 0, -1);
    }
}

void cSUInt8PropertyDef::readValues(void* object, void* data) {
    int offset = getOffset();
    memcpy((u8*)object + offset, data, getCount() * getElemSize());
}

void cSUInt8PropertyDef::fixupValues() {}

int cSUInt8PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cSUInt16PropertyDef
cFxStringBuf cSUInt16PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatNumber((s64)(u16)((u16*)((u8*)object + offset))[index]);
}

void cSUInt16PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((u16*)((u8*)object + offset))[index] = fxString16ParseSigned(asBuffer(value), 0, -1);
    }
}

void cSUInt16PropertyDef::readValues(void* object, void* data) {
    int count;
    u16* src = (u16*)((u8*)object + getOffset());
    count = getCount();
    while (count > 0) {
        *(u16*)data = readBigEndianU16(src);
        count--;
        data = (u16*)data + 1;
        src++;
    }
}

void cSUInt16PropertyDef::fixupValues() {}

int cSUInt16PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cSUInt32PropertyDef
cFxStringBuf cSUInt32PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatNumber((s64)(u32)((u32*)((u8*)object + offset))[index]);
}

void cSUInt32PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((u32*)((u8*)object + offset))[index] = fxString16ParseSigned(asBuffer(value), 0, -1);
    }
}

void cSUInt32PropertyDef::readValues(void* object, void* data) {
    int count;
    u32* src = (u32*)((u8*)object + getOffset());
    count = getCount();
    while (count > 0) {
        *(u32*)data = readBigEndianU32(src);
        count--;
        data = (u32*)data + 1;
        src++;
    }
}

void cSUInt32PropertyDef::fixupValues() {}

int cSUInt32PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cSFloatPropertyDef
cFxStringBuf cSFloatPropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return formatFloat(((f32*)((u8*)object + offset))[index]);
}

void cSFloatPropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((f32*)((u8*)object + offset))[index] = fxString16ParseDouble(asBuffer(value), 0);
    }
}

void cSFloatPropertyDef::readValues(void* object, void* data) {
    int count;
    f32* src = (f32*)((u8*)object + getOffset());
    count = getCount();
    while (count > 0) {
        *(f32*)data = readBigEndianF32(src);
        count--;
        data = (f32*)data + 1;
        src++;
    }
}

void cSFloatPropertyDef::fixupValues() {}

int cSFloatPropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cFxString8 members
cFxStringBuf cFxString8PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return cFxStringBuf(((cFxString8*)((u8*)object + offset))[index]);
}

void cFxString8PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        cFxString8 text(asBuffer(value));
        int offset = getOffset();
        ((cFxString8*)((u8*)object + offset))[index].assign(text);
    }
}

// the strings are stored as a length word and the characters, padded to 4 bytes
void cFxString8PropertyDef::readValues(void* object, void* data) {
    cFxString8* dst = (cFxString8*)((u8*)object + getOffset());
    u32* src = (u32*)data;
    for (int count = getCount(); count != 0; count--) {
        u32 length = *src;
        const char* chars = (const char*)(src + 1);
        src = (u32*)(chars + ((length + 3) & ~3));
        dst->assign(chars);
        dst++;
    }
}

void cFxString8PropertyDef::fixupValues() {}

int cFxString8PropertyDef::getByteSize(void* object) {
    int i;
    int size = 0;
    for (i = getCount() - 1; i >= 0; i--) {
        size += 4;
        cFxStringRep* rep = ((cFxString8*)((u8*)object + getOffset()))[i].mpRep;
        int length = rep ? fxStringRepGetSize(rep) - 1 : 0;
        size += (length + 3) & ~3;
    }
    return size;
}

// cFxStringBuf (16-bit) members
cFxStringBuf cFxString16PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    return cFxStringBuf(((cFxStringBuf*)((u8*)object + offset))[index]);
}

void cFxString16PropertyDef::setString(void* object, const cFxString& value, int index) {
    if (index < getCount()) {
        int offset = getOffset();
        ((cFxStringBuf*)((u8*)object + offset))[index] = asBuffer(value);
    }
}

// the strings are stored as a length word and the characters
void cFxString16PropertyDef::readValues(void* object, void* data) {
    cFxStringBuf* dst = (cFxStringBuf*)((u8*)object + getOffset());
    u32* src = (u32*)data;
    for (int count = getCount(); count != 0; count--) {
        u32 length = *src;
        const u16* chars = (const u16*)(src + 1);
        src = (u32*)((const u8*)chars + (((length + 1) * 2) & ~3));
        *dst = chars;
        dst++;
    }
}

void cFxString16PropertyDef::fixupValues() {}

int cFxString16PropertyDef::getByteSize(void* object) {
    int i;
    int size = 0;
    for (i = getCount() - 1; i >= 0; i--) {
        size += 4;
        cFxStringRep* rep = ((cFxStringBuf*)((u8*)object + getOffset()))[i].mpRep;
        int length = rep ? fxStringRepGetSize(rep) - 1 : 0;
        size += ((length + 1) * 2) & ~3;
    }
    return size;
}

// sVector4: four floats, comma separated
cFxStringBuf cSVector4PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    f32* v = (f32*)((u8*)object + offset) + index * 4;
    cFxStringBuf comma(",");
    return guiJoinText(guiJoinText(guiJoinText(guiJoinText(guiJoinText(guiJoinText(formatFloat(v[0]), comma), formatFloat(v[1])),
                                                                     comma),
                                                         formatFloat(v[2])),
                                             comma),
                       formatFloat(v[3]));
}

// sVector4: four floats of a comma separated text
void cSVector4PropertyDef::setString(void* object, const cFxString& value, int index) {
    char text[256];
    fxStringNarrow(value, text, 256);
    if (index < getCount()) {
        int offset = getOffset();
        f32* v = (f32*)((u8*)object + offset) + index * 4;
        sscanf(text, "%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3]);
    }
}

extern "C" void fxStringNarrow(const cFxString& string, char* out, u32 capacity) {
    u32 i;
    bool done;
    done = false;
    i = 0;
    while (i <= (string.mpRep ? (fxStringRepGetSize(string.mpRep) >> 1) - 1 : 0) && i < capacity && !done) {
        *out = (string.mpRep ? string.mpRep->mpChars : fxEmptyString16())[i];
        if (*out == 0) {
            done = true;
        }
        ++out;
        ++i;
    }
}

void cSVector4PropertyDef::readValues(void*, void*) {}

void cSVector4PropertyDef::fixupValues() {}

int cSVector4PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// sVectorXZ: two floats
cFxStringBuf cSVectorXZPropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    f32* v = (f32*)((u8*)object + offset) + index * 2;
    cFxStringBuf comma(",");
    return guiJoinText(guiJoinText(formatFloat(v[0]), comma), formatFloat(v[1]));
}

static char sText[256];

void cSVectorXZPropertyDef::setString(void* object, const cFxString& value, int index) {
    fxStringNarrow(value, sText, 256);
    if (index < getCount()) {
        int offset = getOffset();
        f32* v = (f32*)((u8*)object + offset) + index * 2;
        sscanf(sText, "%f,%f", &v[0], &v[1]);
    }
}

void cSVectorXZPropertyDef::readValues(void*, void*) {}

void cSVectorXZPropertyDef::fixupValues() {}

int cSVectorXZPropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cMatrix4x4: sixteen floats, comma separated
cFxStringBuf cMatrix4x4PropertyDef::getString(void* object, int index) {
    int offset = getOffset();
    f32* m = (f32*)((u8*)object + offset) + index * 16;
    cFxStringBuf comma(",");
#define JOIN(a, b) guiJoinText(guiJoinText(a, comma), b)
    return JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(JOIN(formatFloat(m[0]),
           formatFloat(m[1])), formatFloat(m[2])), formatFloat(m[3])), formatFloat(m[4])), formatFloat(m[5])),
           formatFloat(m[6])), formatFloat(m[7])), formatFloat(m[8])), formatFloat(m[9])), formatFloat(m[10])),
           formatFloat(m[11])), formatFloat(m[12])), formatFloat(m[13])), formatFloat(m[14])), formatFloat(m[15]));
#undef JOIN
}

// cMatrix4x4: sixteen floats
void cMatrix4x4PropertyDef::setString(void* object, const cFxString& value, int index) {
    char text[256];
    fxStringNarrow(value, text, 256);
    if (index < getCount()) {
        int offset = getOffset();
        f32* m = (f32*)((u8*)object + offset) + index * 16;
        sscanf(text, "%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f", &m[0], &m[1], &m[2], &m[3], &m[4], &m[5], &m[6],
               &m[7], &m[8], &m[9], &m[10], &m[11], &m[12], &m[13], &m[14], &m[15]);
    }
}

void cMatrix4x4PropertyDef::readValues(void*, void*) {}

void cMatrix4x4PropertyDef::fixupValues() {}

int cMatrix4x4PropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

// cU8Color: four bytes, comma separated
cFxStringBuf cSU8ColorPropertyDef::getString(void* object, int index) {
    cFxStringBuf comma(",");
    int offset = getOffset();
    u8* colour = (u8*)object + offset + index * 4;
    return guiJoinText(guiJoinText(guiJoinText(guiJoinText(guiJoinText(guiJoinText(formatNumber(colour[0]), comma),
                                                                                    formatNumber(colour[1])),
                                                                        comma),
                                                            formatNumber(colour[2])),
                                                comma),
                       formatNumber(colour[3]));
}

// cU8Color: four bytes
void cSU8ColorPropertyDef::setString(void* object, const cFxString& value, int index) {
    char text[256];
    fxStringNarrow(value, text, 256);
    if (index < getCount()) {
        int offset = getOffset();
        u8* color = (u8*)object + offset + index * 4;
        int r, g, b, a;
        sscanf(text, "%i,%i,%i,%i", &r, &g, &b, &a);
        color[0] = r;
        color[1] = g;
        color[2] = b;
        color[3] = a;
    }
}

void cSU8ColorPropertyDef::readValues(void*, void*) {}

void cSU8ColorPropertyDef::fixupValues() {}

int cSU8ColorPropertyDef::getByteSize(void*) {
    return mCount * mElemSize;
}

int cFloatPropertyDef::kind() {
    return 1;
}

cFlagValue::cFlagValue() {}

cFlagValue::cFlagValue(const cFxString& name, u32 value) : mpNext(0), mName(name), mValue(value) {}

// as cTypeLink::operator|
cFlagValue& cFlagValue::operator|(const cFlagValue& next) {
    cFlagValue* last = mpNext;
    if (last) {
        while (last->mpNext) {
            last = last->mpNext;
        }
    } else {
        last = this;
    }
    last->mpNext = const_cast<cFlagValue*>(&next);
    return *this;
}

cFlagValue* cFlagValue::clone() const {
    cFlagValue* copy = new cFlagValue;
    copy->mpNext = mpNext;
    copy->mName = mName;
    copy->mValue = mValue;
    return copy;
}

inline int Abs(int x) {
    return x < 0 ? -x : x;
}

inline cObjectChain::cObjectChain() : mpHead(0) {}

inline cPropertyGroupList::cPropertyGroupList() : mpHead(0) {}

// what getPropertyString answers for a member the class does not have
static cFxStringBuf sUndefined("<undefined>");

cFlagsDescriptor::cFlagsDescriptor(const cFxString& name, const cFlagValue& flags) : mpNext(0), mName(name) {
    cFlagValue* last[8];
    for (int i = 0; i < 8; i++) {
        mpFlag[i] = 0;
        last[i] = 0;
    }
    for (const cFlagValue* flag = &flags; flag; flag = flag->mpNext) {
        cFlagValue* copy = flag->clone();
        copy->mpNext = 0;
        int bucket = Abs(copy->mName.hash());
        if (bucket < 0) {
            bucket = -bucket;
        }
        bucket %= 8;
        if (!last[bucket]) {
            mpFlag[bucket] = copy;
        } else {
            last[bucket]->mpNext = copy;
        }
        last[bucket] = copy;
    }
    cReflectionManager::get().addFlagType(this);
}

int cFxString::hash() const {
    int h = 0;
    int length = mpRep ? (((u32*)mpRep->mpChars)[-1] >> 1) - 1 : 0;
    const char* chars = mpRep ? (const char*)mpRep->mpChars : (const char*)fxEmptyString16();
    for (int i = 0; i != length; i++) {
        h = h * 37 + chars[i];
    }
    return Abs(h);
}

cClassDescriptor::cClassDescriptor(const cFxString& name, const cFxString& baseName, cReflectFactory factory,
                                   const cTypeList* bases, int skipRegister)
    : pad_04(0), mOrdered(0), mpNextOrdered(0), mpBases(bases) {
    mName = name;
    mBaseName = baseName;
    mpNext = 0;
    mFactory = factory;
    if (skipRegister == 0) {
        cReflectionManager::get().addClass(this);
    }
}

cPropertyDefList::cPropertyDefList() : mpHead(0) {}

extern "C" int classDescriptorGetNameHash(const cClassDescriptor* descriptor) {
    return Abs(descriptor->mName.hash());
}

const cFxString* cClassDescriptor::getName() const {
    return &mName;
}

void cClassDescriptor::addProperty(cPropertyDef* property) {
    singlyLinkedListPush(&mProperties[property->hash() % 16], property, 4);
}

extern "C" {
int singlyLinkedListPush(void* list, void* node, int linkOffset) {
    *(void**)((u8*)node + linkOffset) = *(void**)list;
    *(void**)list = node;
    return 1;
}
}

cPropertyDef* cClassDescriptor::findProperty(const cFxString& name) {
    int bucket = Abs(name.hash());
    bucket %= 16;
    for (cPropertyDef* def = mProperties[bucket].mpHead; def; def = def->mpNext) {
        if (def->getName().mpRep == name.mpRep) {
            return def;
        }
    }
    return 0;
}

cFxStringBuf cClassDescriptor::getPropertyString(void* object, const cFxString& name, int index) {
    cPropertyDef* def = findProperty(name);
    if (def) {
        return def->getString(object, index);
    }
    return sUndefined;
}

cPropertyDef* cClassDescriptor::findPropertyConst(const cFxString& name) {
    return findProperty(name);
}

// the object's references by id (odd words: id * 2 + 1) to the objects; true when one is not found.
// Resource members (kind 3) also hand the resource to the object (setHandle).
bool cClassDescriptor::resolveReferences(void* object) {
    u32* word;
    u32 id;
    s32 value;
    int k;
    int offset;
    int j;
    int i;
    bool missing;
    cPropertyDef* def;
    cResource* resource;
    missing = false;
    for (i = 0; i < 16; i++) {
        for (def = mProperties[i].mpHead; def; def = def->mpNext) {
            switch (def->kind()) {
            case 2:
                for (j = 0; j < def->getCount(); j++) {
                    word = static_cast<cObjectPropertyDef*>(def)->getAddress(object, j);
                    id = *word;
                    if (id != 0 && (id & 1)) {
                        cObjectHeader* found = cReflectionManager::get().findObject(id >> 1);
                        if (found) {
                            *word = (u32)found;
                        } else {
                            missing = true;
                        }
                    }
                }
                break;
            case 3:
                resource = static_cast<cResource*>(def);
                for (k = 0; k < resource->cPropertyDef::getCount(); k++) {
                    offset = resource->cPropertyDef::getOffset();
                    value = *(s32*)((u8*)object + offset + k * 4);
                    if (value & 1) {
                        cResource* found = (cResource*)cReflectionManager::get().findObject(value >> 1);
                        if (found) {
                            *(cResource**)((u8*)object + offset + k * 4) = found;
                            resource->setHandle(object, found, k);
                        } else {
                            missing = true;
                        }
                    }
                }
                break;
            }
        }
    }
    return missing;
}

int cPropertyDef::kind() {
    return 0;
}

cReflect* classDescriptorCreateObject(cClassDescriptor* descriptor, cObjectCreateArgs args) {
    cObjectCreateArgs copy = args;
    cReflect* object = descriptor->mFactory(&copy);
    if (object) {
        singlyLinkedListPush(&descriptor->mObjects, object, 8);
    }
    return object;
}

void classDescriptorOrderAfterBases(cClassDescriptor* descriptor) {
    if (!descriptor->mOrdered) {
        descriptor->mOrdered = 1;
        for (cTypeLink* link = descriptor->mpBases->mpHead; link; link = link->mpNext) {
            cClassDescriptor* base = cReflectionManager::get().findClass(link->mName);
            if (base) {
                classDescriptorOrderAfterBases(base);
            }
        }
        cReflectionManager::get().addOrdered(descriptor);
    }
}

void cClassDescriptor::writeProperties(cWriter* writer, void* object) {
    for (cPropertyGroup* group = mGroups.mpHead; group; group = group->mpNext) {
        group->write(writer, object);
    }
}

void classDescriptorAddGroup(cClassDescriptor* descriptor, cPropertyGroup* group) {
    singlyLinkedListAppend(&descriptor->mGroups, group, 0);
}

// placement new: the null test of the address is the compiler's
void classDescriptorForgetObjects(cClassDescriptor* descriptor) {
    new (&descriptor->mObjects) cObjectChain;
}

void classDescriptorVisitObjects(cClassDescriptor* descriptor, void* visitor) {
    for (cObjectHeader* object = descriptor->mObjects.mpHead; object; object = object->mpNextInClass) {
        ((cReflectVisitor*)visitor)->visit(static_cast<cReflect*>(object));
    }
}
