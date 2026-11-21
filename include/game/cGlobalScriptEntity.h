// Reflected class.
#ifndef GAME_CGLOBALSCRIPTENTITY_H
#define GAME_CGLOBALSCRIPTENTITY_H

#include "game/cObject.h"
#include "game/cHandleOwner.h"
#include "game/cScriptEntityBase.h"

class cUpdateHandle;
struct cObjectCreateArgs;

// Bases: cScriptEntityBase (cObject and mpScript; shared with
// cInitialisationScriptEntity) and cHandleOwner.
class cGlobalScriptEntity : public cScriptEntityBase, public cHandleOwner {
public:
    cGlobalScriptEntity();                      // out of line
    REFLECT_DECLARE(cGlobalScriptEntity)
    REFLECT_DECLARE_SUPER(cGlobalScriptEntity)
    virtual ~cGlobalScriptEntity();             // its destructors are out of line
    virtual void onLevelLoaded();                      // makes the handle when m_UpdateWhenPaused is set

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    virtual int onUpdate();                       // runs the script, returns 1; also the cHandleOwner base's update

  u8 mbAlive;                       // Kill clears it
  int m_UpdateWhenPaused;               // registered member "m_UpdateWhenPaused" (eBoolean)
  cUpdateHandle* mpHandle;          // made by onLevelLoaded from the pool
};

#endif
