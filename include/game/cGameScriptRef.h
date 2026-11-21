// The script a property of type "cGameScript" refers to.
#ifndef GAME_CGAMESCRIPTREF_H
#define GAME_CGAMESCRIPTREF_H

#include "game/cFxString8.h"

class cObject;

// The script entities call runForEntity with the entity, then finishRun.
class cGameScriptRef {
public:
    virtual void destroyScript(); virtual void load(); virtual void unload();
    virtual void runForEntity(cObject* entity);
    virtual void finishRun();
  u8 pad_4[4];
  cFxString8 mName;
};

#endif
