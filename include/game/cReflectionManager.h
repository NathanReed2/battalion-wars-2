#ifndef GAME_CREFLECTIONMANAGER_H
#define GAME_CREFLECTIONMANAGER_H

#include "game/cObjectId.h"
#include "game/cObjectList.h"
#include "game/cClassDescriptorList.h"
#include "game/gtypes.h"

class cReflect;
class cObjectHeader;
class cClassDescriptor;
class cEnumDescriptor;
class cFlagsDescriptor;
class cXmlReader;
class cFxString;

// The object manager: every reflected class, enum and flags type by name, every object by id,
// and the loader for the level files' reflection XML (the elements Instances, Object, Delete, Hints).
class cReflectionManager {
public:
    static cReflectionManager& get();
    cReflectionManager();
    ~cReflectionManager();
    void registerObject(cReflect*, cObjectId);                       // files the object under the id (a new one for gNoObject)
    void removeObject(cReflect*);
    void addObject(cReflect* object, const cObjectId& id);           // removeObject, then registerObject
    cObjectHeader* findObject(u32);
    cObjectHeader* findObject(const cObjectId&);                         // 0 when unknown
    bool contains(cReflect*);
    void init();
    void addClass(cClassDescriptor*);                                // files the class by its name
    void addOrdered(cClassDescriptor*);                              // appends to the base-first list
    void addEnum(cEnumDescriptor*);                                     // files the enum type by its name
    void addFlagType(cFlagsDescriptor*);
    cReflect* createObject(const cFxString&, cObjectId);      // the object with the id, else a new one of the class
    cClassDescriptor* findClass(const cFxString&);                   // 0 when none has the name
    cEnumDescriptor* findEnum(const cFxString&);                        // 0 when none has the name
    void orderClasses();
    cReflect* load(cXmlReader*);                                   // reads a reflection file, returns its root object
    void readInstances(cXmlReader*);
    bool resolveObjects();                                           // true when some object still has unresolved references
    static void skipElement(cXmlReader*);
    void readObject(cXmlReader*);
    void readInstanceCount(cXmlReader*);
    void readHints(cXmlReader*);
    void readDelete(cXmlReader*);
    void clearInstances();
    void visitObjects(void*);                                        // the visitor's first virtual is visit(cReflect*)
    void reset();

  u32 mNextId;                                       // last id handed out
  s32 mIdBase;                                       // added to the ids a file gives, 0 per load
  cReflect* mpRoot;                                  // the object that answered isRoot while loading
  cClassDescriptor* mClasses[256];                   // by the hash of the name
  cEnumDescriptor* mEnums[64];
  cFlagsDescriptor* mFlagTypes[64];
  cObjectList mBuckets[1024];                        // objects by id % 1024
  cObjectList mPending;                              // objects the loader has not resolved yet
  cClassDescriptorList mOrdered;
  u8 mFlag;                                          // set to 1 by cGame::loadMission; cGUIAdvancedWidget::onPropertyChanged tests it
};

#endif
