#ifndef GAME_CSCRIPTENTITYBASE_H
#define GAME_CSCRIPTENTITYBASE_H

#include "game/cObject.h"
#include "game/cGameScriptRef.h"

// The script-entity base of cGlobalScriptEntity and cInitialisationScriptEntity: cObject, then the script member
// (property "mpScript", type "cGameScript").
class cScriptEntityBase : public cObject {
public:
    cScriptEntityBase() { mpScript = 0; }
    virtual ~cScriptEntityBase() {}
  cGameScriptRef* mpScript;
};

#endif
