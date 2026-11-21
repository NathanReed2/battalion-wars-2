#ifndef GAME_CBASE_H
#define GAME_CBASE_H

#include "game/cEntity.h"

// Reflected class with no members.
class cTypeList;

class cBase : public cEntity {
public:
    REFLECT_DECLARE(cBase)
    REFLECT_DECLARE_SUPER(cBase)

    static cTypeList sBaseTypes;
};

#endif
