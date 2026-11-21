// Reflected class.
// The definition of a flying piece of debris (cIncidental is the live piece): its models, behaviour flags and the
// effects, explosion and sound it triggers.
#ifndef GAME_CINCIDENTALBASE_H
#define GAME_CINCIDENTALBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"

class cNodeHierarchy;
class cTypeList;
class cTequilaEffect;
class cSoundBase;
class sExplodeBase;

// eIncidentalFlag: ObjFlags bits
enum {
    IFLAG_BOUNCEONGROUND = 0x1,
    IFLAG_SHATTERONGROUND = 0x2,
    IFLAG_VANISHOFFSCREEN = 0x4,
    IFLAG_FACEALONGMOVEMENT = 0x8,
    IFLAG_RANDOMTUMBLE = 0x20,
    IFLAG_PICK_RANDOM_MODEL = 0x40,
    IFLAG_HITFLOOR_HIGHEST = 0x80,
    IFLAG_HITFLOOR_LOWEST = 0x100
};

class cIncidentalBase : public cBase {
public:
    REFLECT_DECLARE(cIncidentalBase)

    cIncidentalBase();
    virtual ~cIncidentalBase();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    // member names are the registered property names
  cNodeHierarchy* Model;
  cNodeHierarchy* randModel[10];           // IFLAG_PICK_RANDOM_MODEL picks one at random
  u32 ObjFlags;                            // IFLAG_*
  sExplodeBase* BurstExplodeType;          // started on landing
  cTequilaEffect* mTequilaTrailEffect;     // follows the piece
  cTequilaEffect* mTequilaShatterEffect;   // started where a SHATTERONGROUND piece lands
  cSoundBase* mFallToGroundSoundBase;
};

#endif
