// Reflected class.
#ifndef GAME_CINITIALISATIONSCRIPTENTITY_H
#define GAME_CINITIALISATIONSCRIPTENTITY_H

#include "game/cObject.h"
#include "game/cScriptEntityBase.h"

struct cObjectCreateArgs;

// Derives from cObject through cScriptEntityBase: its constructor stores cObject::mFlags = 0x30000, its
// destructor calls ~cObject; the reflection functions still call cEntity's (descriptor base "cEntity").
class cInitialisationScriptEntity : public cScriptEntityBase {
public:
    REFLECT_DECLARE(cInitialisationScriptEntity)

    cInitialisationScriptEntity();                      // inline in create
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    virtual void onLevelLoaded();                              // runs the script on this entity
    virtual ~cInitialisationScriptEntity() {}           // (deleting form)

    static cTypeList sBaseTypes;
};

#endif
