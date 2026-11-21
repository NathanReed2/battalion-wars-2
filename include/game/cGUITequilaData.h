// Reflected class. A tequila effect shown by a cGUITequilaWidget.
#ifndef GAME_CGUITEQUILADATA_H
#define GAME_CGUITEQUILADATA_H

#include "game/cGUI3DEntityData.h"
#include "game/cEffectHandle.h"
#include "game/cObjectCreateArgs.h"

class cEffectDef;
class cTypeList;

class cGUITequilaData : public cGUI3DEntityData {
public:
    REFLECT_DECLARE(cGUITequilaData)
    REFLECT_DECLARE_SUPER(cGUITequilaData)
    cGUITequilaData();                              // inlined in create
    virtual ~cGUITequilaData();

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);    // the same code, unreferenced
    static cTypeList sBaseTypes;

  const cEffectDef* mpTequilaEffect;   // property mpTequilaEffect (a cTequilaEffect resource)
  cEffectHandle mHandle;
  u32 mInstanceId;                          // never stored
};

#endif
