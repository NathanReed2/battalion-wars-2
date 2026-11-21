// The root class cReflect with the loaders of its members, and its statics (the __sinit).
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

extern s32 gNoObject[2];

cReflect::cReflect() {
    mpNext = 0;
    mpPrev = 0;
    mpNextInClass = 0;
    mId = gNoObject[0];
    cObjectId id;
    id.mValue = gNoObject[0];
    cReflectionManager::get().registerObject(this, id);
}

cReflect::~cReflect() {
    cReflectionManager::get().removeObject(this);
}

const cClassDescriptor* cReflect::getClass() const {
    return &sClass;
}

const cClassDescriptor* cReflect::getStaticClass() {
    return &sClass;
}

const cFxString* cReflect::getClassName() const {
    return &sClassName;
}

cFxStringBuf cReflect::getProperty(const cFxString&, int) {
    return cFxStringBuf("");
}

cFxStringBuf cReflect::getPropertySuper(const cFxString&, int) {
    return cFxStringBuf("");
}

static inline void unlinkObject(cObjectHeader* node) {
    cObjectHeader* next = node->mpNext;
    node->mpPrev->mpNext = next;
    next->mpPrev = node->mpPrev;
    node->mpNext = 0;
    node->mpPrev = 0;
}

// the list head stands in for a node at its own address (cObjectList)
static inline void insertObject(cObjectList* list, cObjectHeader* node) {
    cObjectHeader* first = (cObjectHeader*)list->mHead.mFirst;
    node->mpNext = first;
    node->mpPrev = (cObjectHeader*)list;
    list->mHead.mFirst = node;
    first->mpPrev = node;
}

bool cReflect::loadProperties(cXmlReader* reader) {
    bool unresolved = false;
    bool done = false;
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (reader->getName().mpRep == gXmlTagAttribute.mpRep) {
                loadAttribute(reader);
            } else if (reader->getName().mpRep == gXmlTagEnum.mpRep) {
                loadEnum(reader);
            } else if (reader->getName().mpRep == gXmlTagGroup.mpRep) {
                if (loadGroup(reader)) {
                    unresolved = true;
                }
            } else if (reader->getName().mpRep == gXmlTagPointer.mpRep) {
                if (loadPointer(reader)) {
                    unresolved = true;
                }
            } else if (reader->getName().mpRep == gXmlTagResource.mpRep) {
                if (loadResource(reader)) {
                    unresolved = true;
                }
            }
            break;
        }
    }
    if (unresolved) {
        // the object waits in the manager's list of objects with unresolved references
        cReflectionManager::get();
        unlinkObject(this);
        insertObject(&cReflectionManager::get().mPending, this);
    }
    return unresolved;
}

bool cReflect::loadGroup(cXmlReader* reader) {
    bool done = false;
    bool unresolved = false;
    cFxStringBuf name = reader->getAttribute(gXmlTagName, asString(gNoValue));
    cFxStringBuf description = reader->getAttribute(gXmlTagDescription, asString(gNoValue));
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (reader->getName().mpRep == gXmlTagAttribute.mpRep) {
                loadAttribute(reader);
            } else if (reader->getName().mpRep == gXmlTagEnum.mpRep) {
                loadEnum(reader);
            } else if (reader->getName().mpRep == gXmlTagGroup.mpRep) {
                loadGroup(reader);
            } else if (reader->getName().mpRep == gXmlTagPointer.mpRep) {
                if (loadPointer(reader)) {
                    unresolved = true;
                }
            } else if (reader->getName().mpRep == gXmlTagResource.mpRep) {
                if (loadResource(reader)) {
                    unresolved = true;
                }
            }
            break;
        }
    }
    return unresolved;
}

// <Attribute name type> with an <Item> text per element
void cReflect::loadAttribute(cXmlReader* reader) {
    bool done = false;
    int index = 0;
    cFxStringBuf name = reader->getAttribute(gXmlTagName, asString(gNoValue));
    cFxStringBuf type = reader->getAttribute(gXmlTagType, asString(gNoValue));
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (reader->getName().mpRep == gXmlTagItem.mpRep) {
                reader->advance();
                setProperty(cFxString(name), asString(reader->getText()), index++);
                reader->advance();
            }
            break;
        }
    }
}

bool cReflect::setProperty(const cFxString&, const cFxString&, int) {
    return false;
}

// <Enum name type> with an <Item> text per element
void cReflect::loadEnum(cXmlReader* reader) {
    bool done = false;
    int index = 0;
    cFxStringBuf name = reader->getAttribute(gXmlTagName, asString(gNoValue));
    cFxStringBuf type = reader->getAttribute(gXmlTagType, asString(gNoValue));
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (reader->getName().mpRep == gXmlTagItem.mpRep) {
                reader->advance();
                setProperty(cFxString(name), asString(reader->getText()), index++);
                reader->advance();
            }
            break;
        }
    }
}

// <Pointer name type> with an <Item> object id per element; an id of an object not loaded yet is stored
// as (id << 1) | 1 for resolve() to find
bool cReflect::loadPointer(cXmlReader* reader) {
    bool done = false;
    bool unresolved = false;
    int index = 0;
    cFxStringBuf name = reader->getAttribute(gXmlTagName, asString(gNoValue));
    cFxStringBuf type = reader->getAttribute(gXmlTagType, asString(gNoValue));
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (reader->getName().mpRep == gXmlTagItem.mpRep) {
                reader->advance();
                int id = (int)fxString16ParseSigned(reader->getText(), 0, -1);
                if (id) {
                    id += cReflectionManager::get().mIdBase;
                    cReflect* target = (cReflect*)cReflectionManager::get().findObject((u32)id);
                    if (target) {
                        setPropertyInt(cFxString(name), (u32)target, index);
                    } else {
                        setPropertyInt(cFxString(name), (id << 1) | 1, index);
                        unresolved = true;
                    }
                } else {
                    setPropertyInt(cFxString(name), 0, index);
                }
                index++;
                reader->advance();
            }
            break;
        }
    }
    return unresolved;
}

bool cReflect::setPropertyInt(const cFxString&, u32, int) {
    return false;
}

// as loadPointer, for the resources
bool cReflect::loadResource(cXmlReader* reader) {
    bool done = false;
    bool unresolved = false;
    int index = 0;
    cFxStringBuf name = reader->getAttribute(gXmlTagName, asString(gNoValue));
    cFxStringBuf type = reader->getAttribute(gXmlTagType, asString(gNoValue));
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (reader->getName().mpRep == gXmlTagItem.mpRep) {
                reader->advance();
                int id = (int)fxString16ParseSigned(reader->getText(), 0, -1);
                if (id) {
                    id += cReflectionManager::get().mIdBase;
                    cReflect* target = (cReflect*)cReflectionManager::get().findObject((u32)id);
                    if (target) {
                        setPropertyHandle(cFxString(name), (u32)target, index);
                    } else {
                        setPropertyHandle(cFxString(name), (id << 1) | 1, index);
                        unresolved = true;
                    }
                } else {
                    setPropertyHandle(cFxString(name), 0, index);
                }
                index++;
                reader->advance();
            }
            break;
        }
    }
    return unresolved;
}

bool cReflect::setPropertyHandle(const cFxString&, u32, int) {
    return false;
}

bool cReflect::resolve() {
    return false;
}

void cReflect::save(cWriter*) {}

// (static initialiser)
cFxString cReflect::sClassName("cReflect");

static cTypeList sTypeList;

cClassDescriptor cReflect::sClass(cFxString("cReflect"), cFxStringEmpty<cFxString>::sValue, 0, &sTypeList, 0);

static cObjectRef sNoObjectRef;
