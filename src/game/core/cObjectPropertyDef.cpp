// The object reference property definition (cObjectPropertyDef).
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
#include "game/fxString.h"

cObjectPropertyDef::cObjectPropertyDef(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                       int offset, int count, int elemSize)
    : cPropertyDef(typeName, name, offset, count, elemSize) {
    registerFn(this);
}

cObjectPropertyDef::~cObjectPropertyDef() {}

u32 cObjectPropertyDef::getObject(void* object, int index) {
    return ((u32*)((char*)object + getOffset()))[index];
}

u32* cObjectPropertyDef::getAddress(void* object, int index) {
    u32* elements = (u32*)((char*)object + getOffset());
    return &elements[index];
}

// the id of the object the element refers to
cFxStringBuf cObjectPropertyDef::getString(void* object, int index) {
    cReflect* target = (cReflect*)getObject(object, index);
    if (!cReflectionManager::get().contains(target)) {
        return cFxStringBuf("0");
    }
    if (target) {
        return formatNumber((s64)target->mId);
    }
    return cFxStringBuf("0");
}

void cObjectPropertyDef::setString(void* object, const cFxString& text, int index) {
    int id = (int)fxString16ParseSigned(reinterpret_cast<const cFxStringBuf&>(text), 0, -1);
    cReflect* target = (cReflect*)cReflectionManager::get().findObject((u32)id);
    *getAddress(object, index) = (u32)target;
}

void cObjectPropertyDef::write(cWriter* writer) {
    writeHeader(writer, gXmlTagPointer);
}

// <Pointer name type elements> with an <Item> (the object's id) per element
void cObjectPropertyDef::write(cWriter* writer, void* object) {
    writer->beginElement(gXmlTagPointer, cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagName, cFxStringBuf(getName()), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagType, cFxStringBuf(getTypeName()), cFxStringEmpty<cFxString>::sValue);
    writer->writeAttribute(gXmlTagElements, formatNumber((s64)mCount), cFxStringEmpty<cFxString>::sValue);
    cReflect* target;
    for (int i = 0; i < mCount; i++) {
        writer->beginElement(gXmlTagItem, cFxStringEmpty<cFxString>::sValue);
        target = (cReflect*)getObject(object, i);
        if (target) {
            if (cReflectionManager::get().contains(target)) {
                writer->writeText(formatNumber((s64)target->mId));
            } else {
                writer->writeText(cFxStringBuf("0"));
            }
        } else {
            writer->writeText(cFxStringBuf("0"));
        }
        writer->endElement(gXmlTagItem, cFxStringEmpty<cFxString>::sValue);
    }
    writer->endElement(gXmlTagPointer, cFxStringEmpty<cFxString>::sValue);
}

int cObjectPropertyDef::kind() {
    return 2;
}
