// A sprite the mission scripts place (GetSprite).
#ifndef GAME_CSCRIPTSPRITE_H
#define GAME_CSCRIPTSPRITE_H

#include "game/cObject.h"
#include "game/cObjectCreateArgs.h"

class cSprite;
class cTypeList;

class cScriptSprite : public cObject {
public:
    REFLECT_DECLARE(cScriptSprite)

    cScriptSprite();
    virtual ~cScriptSprite();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cSprite* mSprite;            // read by cLevelSettings::getCOHeadHappy / getCOHeadSad
};

#endif
