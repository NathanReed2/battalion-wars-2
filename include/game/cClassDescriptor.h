#ifndef GAME_CCLASSDESCRIPTOR_H
#define GAME_CCLASSDESCRIPTOR_H

#include "game/cFxString.h"
#include "game/cFxStringBuf.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cPropertyDefList.h"
#include "game/cObjectChain.h"
#include "game/cPropertyGroup.h"

class cPropertyDef;
class cPropertyGroup;
class cWriter;

// Everything the engine knows about one reflected class.
class cClassDescriptor {
public:
    cClassDescriptor(const cFxString& name, const cFxString& baseName, cReflectFactory factory,
                     const cTypeList* bases, int skipRegister);
    ~cClassDescriptor();

    const cFxString* getName() const;
    void addProperty(cPropertyDef* property);
    cPropertyDef* findProperty(const cFxString& name);
    cPropertyDef* findPropertyConst(const cFxString& name);
    cFxStringBuf getPropertyString(void* object, const cFxString& name, int index);
    bool resolveReferences(void* object);
    void writeProperties(cWriter* writer, void* object);

  cClassDescriptor* mpNext;                // chain of the manager's bucket
  u8 pad_04;
  u8 mOrdered;                             // set once the class is in the manager's base-first list
  u8 pad_06[2];
  cClassDescriptor* mpNextOrdered;         // link in the manager's base-first list
  cPropertyDefList mProperties[16];       // by the hash of the member's name
  cPropertyGroupList mGroups;              // the groups, in order
  cObjectChain mObjects;                   // the objects made by the factory
  cFxString mName;
  cFxString mBaseName;                     // the base the class is registered under
  cReflectFactory mFactory;
  const cTypeList* mpBases;
};

#endif
