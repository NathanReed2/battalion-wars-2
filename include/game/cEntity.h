#ifndef GAME_CENTITY_H
#define GAME_CENTITY_H

#include "game/cReflect.h"
#include "game/cWriter.h"

// Reflected class with no members. Adds the first
// level of property writing (writeProperties).
class cTypeList;

class cEntity : public cReflect {
public:
    REFLECT_DECLARE(cEntity)
    REFLECT_DECLARE_SUPER(cEntity)

    virtual void onLevelLoaded() {}                                       // empty; cEntityPostLoadVisitor calls it on every entity
    virtual void onLevelStart();                                         // empty; cEntityLevelStartVisitor calls it on every entity

    static cTypeList sBaseTypes;
};

#endif
