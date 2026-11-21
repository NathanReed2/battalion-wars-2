// cLevelLoader's functions from levelBucketInit to select, and cXmlReader's members. Included once by
// cLevelLoader.cpp.
#ifndef GAME_CLEVELLOADERIMPL_H
#define GAME_CLEVELLOADERIMPL_H

void levelBucketInit(sLevelBucket* place) {
    if (place) {                                        // a placement new of the bucket (the header's bucket has no constructor)
        place->mFirst = reinterpret_cast<sLevelBucket*>(reinterpret_cast<char*>(place) - 8);
        place->mLast = place->mFirst;
    }
}

inline void cNamedEntry::operator delete(void* element) {
    cGrowPoolListBase::giveBack(element);
}

// the key and the name by their out-of-line destructors
cNamedEntry::~cNamedEntry() {
}

void levelLoaderCreateGameDataAndResources(void* object) {
    cLevelLoader* loader = static_cast<cLevelLoader*>(object);
    loader->mpSound = new (gResourceTag, 1) cMissionData;
    loader->mpResources = new (gResourceTag, 1) cResourceManager;
}

void* levelsGetMissions(void* object) {
    return &static_cast<cLevelLoader*>(object)->mMissions;
}

// reads @os:data/levels.xml: each level element of the root (levelLoaderReadLevelElements), then every level's own file
// (levelLoaderReadAllLevels)
void levelLoaderReadLevelsXml(cLevelLoader* loader) {
    cXmlFileStream stream;
    streamOpenFile(&stream, cFilePath("@os:data/levels.xml"), 1, 0, 0, 0x1000, 0x1000);
    cXmlMarkupParser parser;
    parser.open(reinterpret_cast<int>(&stream));
    bool done = false;
    while (!done) {
        parser.next();
        switch (parser.mMode) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (isElement(&parser, kLevelXmlLevels)) {
                levelLoaderReadLevelElements(loader, &parser);
            }
            break;
        }
    }
    stream.close();
    levelLoaderReadAllLevels(loader);
}

void levelLoaderReadAllLevels(cLevelLoader* loader) {
    cLevelDescription* level = *reinterpret_cast<cLevelDescription**>(&loader->mMissions);
    if (level == reinterpret_cast<cLevelDescription*>(&loader->mMissions)) {
        level = 0;
    }
    cLevelDescription* end = reinterpret_cast<cLevelDescription*>(&loader->mMissions);
    while (level != 0) {
        levelReadFile(level);
        cLevelDescription* next = level->mpNext;
        level = next == end ? 0 : next;
    }
}

// the first level of a bucket
static inline cLevelDescription* firstIn(const sLevelBucket& bucket) {
    return reinterpret_cast<cLevelDescription*>(bucket.mFirst);
}

// the root's level elements up to its end: each makes a level (file, name, the two numbers, the game type by
// classify; the constructor's first argument is the loader), numbered in its game type's list, appended to the missions
// and filed in the name buckets
void levelLoaderReadLevelElements(cLevelLoader* loader, cXmlMarkupParser* parser) {
    s16 index = 0;
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
        case 6:
        case 7:
            if (xmlParserGetElementName(parser) == kLevelXmlLevels) {
                done = true;
            }
            break;
        case 2:
            if (xmlParserGetElementName(parser) == kLevelXmlLevel) {
                cFxString8 file(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlFilename), kLevelXmlUndefined));
                cFxString name(fxStringBufToLower(asString(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlName), kLevelXmlUndefined))));
                int first = fxString16ParseUnsigned(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlPlayers), cFxStringBuf("1")), 0, -1);
                int second = fxString16ParseUnsigned(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlPhysics), cFxStringBuf("2")), 0, -1);
                int kind = loader->classify(fxStringBufToLower(asString(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlGametype),
                                                                                             cFxStringBuf(kLevelXmlSingleplayer)))));
                cLevelDescription* level = new (gGameTag, 1)
                    cLevelDescription(reinterpret_cast<int>(loader), name, file, kind, first, second);
                sGameTypeLevels* gt = &loader->mGameTypes[kind];
                gt->mLevels[gt->mCount] = index;
                index++;
                gt->mCount++;
                cLevelDescription* last = static_cast<cLevelDescription*>(loader->mMissions.mpPrev);
                level->mpNext = reinterpret_cast<cLevelDescription*>(&loader->mMissions);
                level->mpPrev = reinterpret_cast<u32>(last);
                last->mpNext = level;
                loader->mMissions.mpPrev = level;
                int slot = labs(levelNameHash(asBuffer(level->mName))) % 32;
                cLevelDescription* head = firstIn(loader->mLevels.mBuckets[slot]);
                level->mpBucketNext = reinterpret_cast<u32>(head);
                level->mpBucketPrev = reinterpret_cast<u32>(reinterpret_cast<char*>(&loader->mLevels.mBuckets[slot]) - 8);
                loader->mLevels.mBuckets[slot].mFirst = reinterpret_cast<sLevelBucket*>(level);
                head->mpBucketPrev = reinterpret_cast<u32>(level);
                loader->mLevels.mCount++;
            }
            break;
        }
    }
}

// --- level loader state (cLevelLoader) ---

extern "C" {
extern int gCurrentMemoryFrame;                // 1 or 2 while a level is being set up
cListHead<cResourceRef>* levelGetResourceList0(cLevelDescription* level);
cListHead<cResourceRef>* levelGetResourceList2(cLevelDescription* level);
cListHead<cResourceRef>* levelGetResourceList4(cLevelDescription* level);
cListHead<cResourceRef>* levelGetResourceList1(cLevelDescription* level);
cListHead<cResourceRef>* levelGetResourceList3(cLevelDescription* level);
cListHead<cResourceRef>* levelGetResourceList5(cLevelDescription* level);
cFxString8* levelGetCompoundFileName(cLevelDescription* level);
}
void shutdownMemoryFrame(int mode);           // (cSizeClassPool)
extern cMemTag gLevelTag;

// cFxStringBuf's assignments, out of line
static inline void assign(cFxStringBuf& dst, const cFxStringBuf& src) {
    dst = src;
}

static inline void assign(cFxStringBuf& dst, const u16* chars) {
    dst = chars;
}

static inline int operator==(const cFxStringBuf& a, const cFxStringBuf& b) {
    return string16CompareThreeWay(a.chars(), b.chars(), 0, 0, 1, a.length(), b.length());
}

// the same compare against a cFxString (the level file's game type names), read through its rep as cFxStringBuf does
static inline int operator==(const cFxStringBuf& a, const cFxString& b) {
    return string16CompareThreeWay(a.chars(), b.mpRep ? b.mpRep->chars() : fxEmptyString16(), 0, 0, 1, a.length(),
                                   b.mpRep ? (((u32*)b.mpRep->mpChars)[-1] >> 1) - 1 : 0);
}

int cLevelLoader::classify(const cFxStringBuf& name) {
    if (name == kLevelXmlFrontend2) {
        return 1;
    }
    if (name == kLevelXmlFrontend) {
        return 0;
    }
    if (name == kLevelXmlSingleplayer) {
        return 2;
    }
    if (name == kLevelXmlSkirmish) {
        return 3;
    }
    if (name == kLevelXmlAssault) {
        return 4;
    }
    if (name == kLevelXmlCoOp) {
        return 5;
    }
    if (name == kLevelXmlMiniGame) {
        return 6;
    }
    return 7;
}

void cLevelLoader::enterMode2() {
    cReflectionManager::get().reset();
    shutdownMemoryFrame(2);
    heapPopSlot(2);
    mState = 2;
}

void cLevelLoader::enterMode1() {
    shutdownMemoryFrame(1);
    heapPopSlot(1);
    mpResources = 0;
    mpSound = 0;
    mState = 1;
}

void cLevelLoader::reset() {
    if (gCurrentMemoryFrame == 2) {
        enterMode2();
    }
    if (gCurrentMemoryFrame == 1) {
        enterMode1();
    }
    mState = 0;
}

void cLevelLoader::loadLevelFile(cLevelDescription* level, void*) {
    switch (gCurrentMemoryFrame) {
    case 0:
        heapPushSlot(1);
        break;
    }
    if (levelGetCompoundFileName(level)->length() > 1) {
        cXmlReader reader;
        int ok = textReaderOpenFile(&reader, fxString8Concat(cFxString8("@os:Data/CompoundFiles/"), *levelGetCompoundFileName(level)).chars());
        if (ok) {
            cReflectionManager::get().load(&reader);
            reader.mStream.close();
        }
    }
    mState = 1;
}

void cLevelLoader::startSound(cLevelDescription* level) {
    if (mpSound && level) {
        cNamedEntry* entry = levelFindNamedEntry(level, reinterpret_cast<const cFxString*>(&mSelected));
        mpSound->load(mLanguage.mName.chars(), entry->mName.chars());
    }
}

extern cMemTag gResourceTag;

void cLevelLoader::loadPhase2(cLevelDescription* level, void* buffer) {
    loadList(levelGetResourceList0(level), &gResourceTag, buffer);
    loadList(levelGetResourceList2(level), &gResourceTag, buffer);
    loadList(levelGetResourceList4(level), &gResourceTag, buffer);
    mState = 2;
}

void cLevelLoader::loadPhase3(cLevelDescription* level, void* buffer) {
    loadList(levelGetResourceList1(level), &gLevelTag, buffer);
    loadList(levelGetResourceList3(level), &gLevelTag, buffer);
    loadList(levelGetResourceList5(level), &gLevelTag, buffer);
    mState = 3;
}

void cLevelLoader::loadList(cListHead<cResourceRef>* __restrict list, const cMemTag* tag, void* buffer) {
    cResourceRef* item = list->mpFirst;
    while (item != list->mpEnd) {
        loadItem(item, tag, buffer);
        item = listNext(item);
    }
}

void cLevelLoader::loadItem(const cResourceRef* item, const cMemTag* tag, void* buffer) {
    cFxString8 name = item->getName();
    cFxString8 ext3 = fxString8Substring(reinterpret_cast<const cFxString8Buf&>(name), name.length() - 3, -1);
    cFxString8 ext6 = fxString8Substring(reinterpret_cast<const cFxString8Buf&>(name), name.length() - 6, -1);
    if (ext3.equals(kExtRes) || ext6.equals(kExtResGz)) {
        cCompoundFileLoader* loader = new (*tag, 1) cCompoundFileLoader;
        cFxString8 path("Data/CompoundFiles/");
        loader->load(&path, &name, buffer, 100);
    } else if (ext3.equals(kExtXml) || ext6.equals(kExtXmlGz)) {
        cXmlReader reader;
        int ok = textReaderOpenFile(&reader, fxString8Concat(cFxString8("@os:Data/CompoundFiles/"), name).chars());
        if (ok) {
            cLoadProgressScope scope(reinterpret_cast<cProgressSink*>(buffer), 100, getGameFileSize(reader.mStream.mHandle));
            cReflectionManager::get().load(&reader);
            reader.mStream.close();
        }
    }
}

cFxString8 cResourceRef::getName() const {
    return mName;
}

void cLevelLoader::select(const cFxString* key) {
    cNamedEntry* entry = mEntries.head()->mpFirst;
    cNamedEntry* end = mEntries.head()->mpEnd;
    for (; entry != end; entry = listNext(entry)) {
        if (entry->mKey.mpRep == key->mpRep) {
            fxStringAssign(reinterpret_cast<cFxString*>(&mSelected), key);
            fxStringAssign(reinterpret_cast<cFxString*>(&mLanguage.mKey), reinterpret_cast<const cFxString*>(&entry->mKey));      // the entry's key is a cStringTemp (cNamedEntry.h)
            mLanguage.mName.assign(entry->mName);
            break;
        }
    }
}

// --- cXmlReader: text file reader ---

int cXmlReader::isSpace(int c) {
    int result = 0;
    int d = c + 0xFFF7;
    if ((u16)d <= 0x17 && ((1 << d) & 0x800013)) {
        result = 1;
    }
    return result;
}

int cXmlReader::getLineNumber() {
    return 0;
}

cFxStringBuf cXmlReader::getText() {
    return xmlParserGetText(&mParser);
}

cFxStringBuf cXmlReader::getAttributeValue(int index) {
    return xmlParserGetAttributeValue(&mParser, index);
}

cFxStringBuf cXmlReader::getAttribute(const cFxString& name, const cFxStringBuf& defaultValue) {
    return mParser.getAttribute(asBuffer(name), defaultValue);
}

int cXmlReader::getItemCount() {
    return mParser.mItems.mCount;
}

cFxString cXmlReader::getAttributeName(int index) {
    return xmlParserGetAttributeName(&mParser, index);
}

cFxString cXmlReader::getName() {
    return xmlParserGetElementName(&mParser);
}

int cXmlReader::getMode() {
    return mParser.mMode;
}

int cXmlReader::readHexBytes(char* out, int maxBytes) {
    return mParser.readHexBytes(out, maxBytes);
}

void cXmlReader::skipElement() {
    mParser.skipElement();
}

void cXmlReader::advance() {
    mParser.next();
}

#endif
