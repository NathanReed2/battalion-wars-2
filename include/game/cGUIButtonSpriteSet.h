// Reflected class. The four sprites a button shows in its states.
#ifndef GAME_CGUIBUTTONSPRITESET_H
#define GAME_CGUIBUTTONSPRITESET_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cSprite;

class cGUIButtonSpriteSet : public cEntity {
public:
    REFLECT_DECLARE(cGUIButtonSpriteSet)
    REFLECT_DECLARE_SUPER(cGUIButtonSpriteSet)
    static cTypeList sBaseTypes;

    cGUIButtonSpriteSet() {
        mpDisabled = 0;
        mpNormal = 0;
        mpSelected = 0;
        mpActivated = 0;
    }

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* createCopy(const cObjectCreateArgs* args); // same code, not referenced
    static int getPool();
    static void endCreate();

    cSprite* getSprite(int state) const { return (&mpDisabled)[state]; }   // the four are in one row

  cSprite* mpDisabled;                // registered members, type "cSprite"; indexed by button state
  cSprite* mpNormal;
  cSprite* mpSelected;
  cSprite* mpActivated;
};

#endif
