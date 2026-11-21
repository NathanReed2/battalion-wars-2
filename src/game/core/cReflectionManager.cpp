// The reflection manager: every reflected class, enum and flags type by name, every object by id, and the loader for the
// reflection XML of the level files (elements Instances > Object / Delete / Hints). The scratch arena for the reflection
// list nodes is here too.
// cFxStringBuf.h declares gNoValue as a cFxStringBuf, which is how its users treat it; the object is a cFxString,
// so the declaration is hidden under another name here.
#define gNoValue gNoValueAsBuf
#include "game/cReflectionManager.h"
#include "game/cReflect.h"
#include "game/cReflectVisitor.h"
#include "game/cClassDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cFlagsDescriptor.h"
#include "game/cXmlReader.h"
#include "game/cFxString.h"
#include "game/cFxStringBuf.h"
#include "game/scratchArena.h"
#include "game/net/placement_new.h"
#include "game/main.h"
#include "game/cBasicPropertyDefs.h"
#include "game/fxString.h"
#include "game/reflectXml.h"
#undef gNoValue

#pragma explicit_zero_data on

// tags of the reflection XML (set up in reflectXml)
extern cFxString gXmlTagInstances;      // "Instances"
extern cFxString gXmlTagHints;          // "Hints"
extern cFxString gXmlTagInstanceCount;  // "InstanceCount"
extern cFxString gXmlTagDelete;         // "Delete"

// scratch arena
static u32 sScratchUsed;
static void* sScratch;
static bool sInitialised;       // the tables of the manager are cleared

cFxString gNoValue("<undefined>");

inline int Abs(int x) {
    return x < 0 ? -x : x;
}

inline bool sameName(const cFxString& a, const cFxString& b) {
    return a.mpRep == b.mpRep;
}

// the characters with the representation pointer read once (readInstanceCount's compare)
inline const u16* charsOnce(const cFxStringBuf& s) {
    cFxStringRep* rep = s.mpRep;
    return rep ? rep->chars() : fxEmptyString16();
}

inline int operator==(const cFxStringBuf& a, const cFxStringBuf& b) {
    return string16CompareThreeWay(charsOnce(a), b.chars(), 0, 0, 1, fxStringBufGetLength(&a), fxStringBufGetLength(&b));
}

// nodes of a circular list
inline cObjectHeader* firstNode(cObjectList& list) {
    return (cObjectHeader*)circularListNodeOrNull(&list, list.mHead.mFirst, 0);
}

inline cObjectHeader* nextNode(cObjectList& list, cObjectHeader* node) {
    return (cObjectHeader*)circularListNodeOrNull(&list, node->mpNext, 0);
}

cReflectionManager& cReflectionManager::get() {
    static cReflectionManager sInstance;
    return sInstance;
}

cReflectionManager::~cReflectionManager() {}

cClassDescriptorList::~cClassDescriptorList() {
    slistUnlinkAll(this, 8);
}

cObjectList::~cObjectList() {
    circularListUnlinkAll(this, 0);
}

void* allocScratch(unsigned long size) {
    if (!sScratch) {
        sScratch = malloc(0x8000);
    }
    char* result = (char*)sScratch;
    result += sScratchUsed;
    sScratchUsed = (sScratchUsed + size + 3) & ~3;
    return result;
}

cReflectionManager::cReflectionManager() {
    mOrdered.mpHead = 0;
    mFlag = 0;
    mNextId = 1;
    if (!sInitialised) {
        init();
    }
}

cObjectList::cObjectList() {
    mHead.mFirst = this;
    mHead.mLast = this;
}

extern s32 gNoObject[2]; // gNoObject, with its static initialiser
static s32 sClearedId[2] = {0, 0};

void cReflectionManager::registerObject(cReflect* object, cObjectId id) {
    u32 newId;
    if (!sInitialised) {
        init();
    }
    if (object) {
        s32 value = id.mValue;
        u32 slot;
        if (value == gNoObject[0]) {
            newId = mNextId + 1;
            mNextId = newId;
            object->mId = newId;
            slot = newId % 1024;
        } else {
            object->mId = value;
            slot = value % 1024;
        }
        mBuckets[slot].pushFront(object);
    }
}

bool cObjectList::pushFront(cObjectHeader* node) {
    cObjectHeader* first = (cObjectHeader*)mHead.mFirst;
    node->mpNext = first;
    node->mpPrev = (cObjectHeader*)this;
    mHead.mFirst = node;
    first->mpPrev = node;
    return true;
}

void cReflectionManager::removeObject(cReflect* object) {
    if (object->mId != gNoObject[0]) {
        mBuckets[object->mId % 1024].remove(object);
        object->mId = sClearedId[0];
    }
}

void cObjectList::remove(cObjectHeader* node) {
    cObjectHeader* next = node->mpNext;
    node->mpPrev->mpNext = next;
    next->mpPrev = node->mpPrev;
    node->mpNext = 0;
    node->mpPrev = 0;
}

void cReflectionManager::addObject(cReflect* object, const cObjectId& id) {
    removeObject(object);
    registerObject(object, id);
}

cObjectHeader* cReflectionManager::findObject(u32 id) {
    cObjectId key;
    key.mValue = id;
    return findObject(key);
}

cObjectHeader* cReflectionManager::findObject(const cObjectId& id) {
    if ((s32)id.mValue == gNoObject[0]) {
        return 0;
    }
    cObjectList& bucket = mBuckets[(s32)id.mValue % 1024];
    for (cObjectHeader* node = firstNode(bucket); node; node = nextNode(bucket, node)) {
        if (node->mId == (s32)id.mValue) {
            return node;
        }
    }
    for (cObjectHeader* node = firstNode(mPending); node; node = nextNode(mPending, node)) {
        if (node->mId == (s32)id.mValue) {
            return node;
        }
    }
    return 0;
}

bool cReflectionManager::contains(cReflect* object) {
    for (u32 i = 0; i < 1024; i++) {
        for (cObjectHeader* node = firstNode(mBuckets[i]); node; node = nextNode(mBuckets[i], node)) {
            if (node == object) {
                return true;
            }
        }
    }
    for (cObjectHeader* node = firstNode(mPending); node; node = nextNode(mPending, node)) {
        if (node == object) {
            return true;
        }
    }
    return false;
}

void cReflectionManager::init() {
    for (int i = 0; i < 256; i++) {
        mClasses[i] = 0;
    }
    sInitialised = true;
    mpRoot = 0;
    mFlag = 0;
}

void cReflectionManager::addClass(cClassDescriptor* descriptor) {
    if (!sInitialised) {
        init();
    }
    int slot = classDescriptorGetNameHash(descriptor) % 256;
    descriptor->mpNext = mClasses[slot];
    mClasses[slot] = descriptor;
}

void cReflectionManager::addOrdered(cClassDescriptor* descriptor) {
    singlyLinkedListAppend(&mOrdered, descriptor, 8);
}

void cReflectionManager::addEnum(cEnumDescriptor* type) {
    if (!sInitialised) {
        init();
    }
    int slot = Abs(type->mName.hash()) % 64;
    type->mpNext = mEnums[slot];
    mEnums[slot] = type;
}

void cReflectionManager::addFlagType(cFlagsDescriptor* type) {
    if (!sInitialised) {
        init();
    }
    int slot = Abs(type->mName.hash()) % 64;
    type->mpNext = mFlagTypes[slot];
    mFlagTypes[slot] = type;
}

cReflect* cReflectionManager::createObject(const cFxString& className, cObjectId id) {
    if ((s32)id.mValue != gNoObject[0]) {
        cObjectHeader* object = findObject(id);
        if (object) {
            return static_cast<cReflect*>(object);
        }
    }
    cClassDescriptor* descriptor = findClass(className);
    if (descriptor) {
        cObjectCreateArgs args;
        args.mId = id;
        return classDescriptorCreateObject(descriptor, args);
    }
    return 0;
}

cClassDescriptor* cReflectionManager::findClass(const cFxString& name) {
    int slot = Abs(name.hash());
    slot %= 256;
    for (cClassDescriptor* descriptor = mClasses[slot]; descriptor; descriptor = descriptor->mpNext) {
        if (descriptor->getName()->mpRep == name.mpRep) {
            return descriptor;
        }
    }
    return 0;
}

cEnumDescriptor* cReflectionManager::findEnum(const cFxString& name) {
    int slot = Abs(name.hash());
    slot %= 64;
    for (cEnumDescriptor* type = mEnums[slot]; type; type = type->mpNext) {
        if (type->mName.mpRep == name.mpRep) {
            return type;
        }
    }
    return 0;
}

void cReflectionManager::orderClasses() {
    for (int i = 0; i < 256; i++) {
        for (cClassDescriptor* descriptor = mClasses[i]; descriptor; descriptor = descriptor->mpNext) {
            descriptor->mOrdered = 0;
        }
    }
    slistUnlinkAll(&mOrdered, 8);
    for (int i = 0; i < 256; i++) {
        for (cClassDescriptor* descriptor = mClasses[i]; descriptor; descriptor = descriptor->mpNext) {
            classDescriptorOrderAfterBases(descriptor);
        }
    }
}

cReflect* cReflectionManager::load(cXmlReader* reader) {
    mIdBase = 0;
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
            if (sameName(reader->getName(), gXmlTagInstances)) {
                readInstances(reader);
            }
            break;
        }
    }
    return mpRoot;
}

void cReflectionManager::readInstances(cXmlReader* reader) {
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
            if (sameName(reader->getName(), gXmlTagObject)) {
                readObject(reader);
            } else if (sameName(reader->getName(), gXmlTagDelete)) {
                readDelete(reader);
            } else if (sameName(reader->getName(), gXmlTagHints)) {
                readHints(reader);
            } else {
                reader->skipElement();
            }
            break;
        }
    }
    resolveObjects();
}

bool cReflectionManager::resolveObjects() {
    bool unresolved = false;
    cObjectHeader* node = firstNode(mPending);
    while (node) {
        if (static_cast<cReflect*>(node)->resolve()) {
            node = nextNode(mPending, node);
            unresolved = true;
        } else {
            mPending.remove(node);
            mBuckets[node->mId % 1024].pushFront(node);
            node = firstNode(mPending);
        }
    }
    return unresolved;
}

// (static): skips the rest of an element whose start was read: its Item children, up to its end
void cReflectionManager::skipElement(cXmlReader* reader) {
    bool done = false;
    while (!done) {
        reader->advance();
        switch (reader->getMode()) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2: {
            bool innerDone = false;
            while (!innerDone) {
                reader->advance();
                switch (reader->getMode()) {
                case 3:
                case 6:
                case 7:
                    innerDone = true;
                    break;
                case 2:
                    if (sameName(reader->getName(), gXmlTagItem)) {
                        reader->advance();
                        reader->advance();
                    }
                    break;
                }
            }
            break;
        }
        }
    }
}

static inline cReflect* findById(u32 value) {
    cReflectionManager& manager = cReflectionManager::get();
    cObjectId key;
    key.mValue = value;
    return static_cast<cReflect*>(manager.findObject(key));
}

static inline cObjectId objectIdOf(u32 value) {
    cObjectId id;
    id.mValue = value;
    return id;
}

// <Object type="class" id="n">
void cReflectionManager::readObject(cXmlReader* reader) {
    cFxStringBuf className = reader->getAttribute(gXmlTagType, cFxStringBuf(gNoValue));
    s64 value = fxString16ParseSigned(reader->getAttribute(gXmlTagId, cFxStringBuf(gNoValue)), 0, -1);
    u32 id = (u32)value + mIdBase;
    cReflect* object = findById(id);
    if (!object) {
        object = createObject(cFxString(className), objectIdOf(id));
    }
    if (!object) {
        skipElement(reader);
        return;
    }
    object->loadProperties(reader);
    if (object->isRoot()) {
        mpRoot = object;
    }
}

// <InstanceCount type="class">n</InstanceCount>; the count is read and dropped
void cReflectionManager::readInstanceCount(cXmlReader* reader) {
    cFxStringBuf type = reader->getAttribute(gXmlTagType, cFxStringBuf(gNoValue));
    if (type == reinterpret_cast<const cFxStringBuf&>(gNoValue)) {
        reader->skipElement();
        return;
    }
    reader->advance();
    if (reader->getMode() == 4) {
        cFxStringBuf text = reader->getText();
        int end = 0;
        fxString16ParseUnsigned(text, &end, -1);
    }
    xmlReadEndTag(reader, cFxStringBuf(gXmlTagInstanceCount));
}

void cReflectionManager::readHints(cXmlReader* reader) {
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
            if (sameName(reader->getName(), gXmlTagInstanceCount)) {
                readInstanceCount(reader);
            } else {
                cFxString name = reader->getName();
                reader->skipElement();
            }
            break;
        }
    }
}

// <Delete id="n">
// the lookup through findById (as readObject)
void cReflectionManager::readDelete(cXmlReader* reader) {
    s64 value = fxString16ParseSigned(reader->getAttribute(gXmlTagId, cFxStringBuf(gNoValue)), 0, -1);
    cReflect* object = findById((u32)value + mIdBase);
    if (object) {
        if (mpRoot == object) {
            mpRoot = 0;
        }
        delete object;
    }
    xmlSkipBlankText(reader);
    xmlReadEndTag(reader, cFxStringBuf(gXmlTagDelete));
}

void cReflectionManager::clearInstances() {
    for (cClassDescriptor* descriptor = mOrdered.mpHead; descriptor; descriptor = descriptor->mpNextOrdered) {
        classDescriptorForgetObjects(descriptor);
    }
}

void cReflectionManager::visitObjects(void* visitor) {
    for (cClassDescriptor* descriptor = mOrdered.mpHead; descriptor; descriptor = descriptor->mpNextOrdered) {
        classDescriptorVisitObjects(descriptor, visitor);
    }
    for (cObjectHeader* node = firstNode(mPending); node; node = nextNode(mPending, node)) {
        reinterpret_cast<cReflectVisitor*>(visitor)->visit(static_cast<cReflect*>(node));
    }
}

void cReflectionManager::reset() {
    mpRoot = 0;
    mNextId = 0;
    for (int i = 0; i < 1024; i++) {
        new (&mBuckets[i]) cObjectList;
    }
    new (&mPending) cObjectList;
    mFlag = 0;
}
