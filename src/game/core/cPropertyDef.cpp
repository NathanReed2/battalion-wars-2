// Reflection base: the property groups (cPropertyGroup) and the base property definition (cPropertyDef).
#include "game/cPropertyGroup.h"
#include "game/cPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cEditHintList.h"
#include "game/cReflect.h"
#include "game/cXmlReader.h"
#include "game/cObjectRef.h"
#include "game/cClassDescriptor.h"
#include "game/cReflectionManager.h"
#include "game/cTypeList.h"
#include "game/cWriter.h"
#include "game/skinning_calls.h"
#include "game/cBasicPropertyDefs.h"
#include "game/fxString.h"

inline int Abs(int x) {
    return x < 0 ? -x : x;
}

// the group being filled and the groups it was opened inside
static cPropertyGroup* sCurrentGroup;

static cPropertyGroup* sGroupStack[2];

static int sGroupDepth;

cPropertyGroup::cPropertyGroup(const cFxString& name, const cFxStringBuf& description, cClassDescriptor* descriptor)
    : mpNext(0), mName(name), mDescription(description), mpFirst(0) {
    static cFxString sDefault("Default");
    if (name.mpRep == sDefault.mpRep) {     // a "Default" group starts over
        sGroupDepth = 0;
        sCurrentGroup = 0;
    }
    sGroupStack[sGroupDepth++] = sCurrentGroup;
    sCurrentGroup = this;
    classDescriptorAddGroup(descriptor, this);
}

int cPropertyGroup::addProperty(cPropertyDef* property) {
    return singlyLinkedListAppend(&mpFirst, property, 8);
}

void cPropertyGroup::write(cWriter* writer, void* object) {
    cPropertyDef* property = mpFirst;
    if (property) {
        writer->beginElement(gXmlTagGroup, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagName, cFxStringBuf(mName), cFxStringEmpty<cFxString>::sValue);
        for (; property; property = property->mpNextInGroup) {
            property->write(writer, object);
        }
        writer->endElement(gXmlTagGroup, cFxStringEmpty<cFxString>::sValue);
    }
}

cPropertyGroupEnd::cPropertyGroupEnd() {
    sCurrentGroup = sGroupStack[--sGroupDepth];
}

cPropertyDef::cPropertyDef() : mpNext(0), mpNextInGroup(0) {}

cPropertyDef::cPropertyDef(const char* typeName, const char* name, int offset, int count, int elemSize)
    : mpNext(0), mpNextInGroup(0) {
    mName = cFxString(name);
    mTypeName = cFxString(typeName);
    mOffset = offset;
    mCount = count;
    mElemSize = elemSize;
    if (sCurrentGroup) {
        sCurrentGroup->addProperty(this);
    }
}

cPropertyDef::~cPropertyDef() {}

// <tag name type elements shortdesc longdesc> and its edit hints
void cPropertyDef::writeHeader(cWriter* writer, const cFxString& tag) {
    writer->beginElement(tag, cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagName, cFxStringBuf(mName), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagType, cFxStringBuf(mTypeName), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagElements, formatNumber((s64)mCount), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagShortdesc, cFxStringEmpty<cFxStringBuf>::sValue, cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagLongdesc, cFxStringEmpty<cFxStringBuf>::sValue, cFxStringEmpty<cFxString>::sValue);
    cEditHintList hints;
    hints.write(writer);
    writer->endElement(tag, cFxStringEmpty<cFxString>::sValue);
}

int cPropertyDef::hash() const {
    int hash = 0;
    int length = mName.mpRep ? (((u32*)mName.mpRep->mpChars)[-1] >> 1) - 1 : 0;
    const char* chars = mName.mpRep ? (const char*)mName.mpRep->mpChars : (const char*)fxEmptyString16();
    for (int i = 0; i != length; i++) {
        hash = hash * 37 + chars[i];
    }
    hash = Abs(hash);
    if (hash < 0) {
        hash = -hash;
    }
    return hash;
}

const cFxString& cPropertyDef::getName() const {
    return mName;
}

const cFxString& cPropertyDef::getTypeName() const {
    return mTypeName;
}

int cPropertyDef::getOffset() const {
    return mOffset;
}

int cPropertyDef::getCount() const {
    return mCount;
}

int cPropertyDef::getElemSize() const {
    return mElemSize;
}
