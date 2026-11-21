// Reflected class: the parameters of an
// action type (cActionParameters holds one per type and transit flag; sActionData is another view of the same
// object); the default one is gDefaultActionParameterData.
#ifndef GAME_CACTIONPARAMETERDATA_H
#define GAME_CACTIONPARAMETERDATA_H
#include "game/cEntity.h"

struct cObjectCreateArgs;
class cTypeList;

// The reflected flags "eActionParameterFlags": cActionParameterData::mFlags
enum eActionParameterFlags {
    AP_SHOOT_ON_SIGHT = 0x1,
    AP_RETURN_FIRE = 0x2,
    AP_RETURN_FIRE_IF_ALLY_SHOT = 0x4,
    AP_SHOOT_IF_IN_PERSONAL_SPACE = 0x8,
    AP_FOLLOW_TARGET_FOREVER = 0x10,
    AP_ATTACK_UNTIL_NO_TARGETS = 0x20,
    AP_ALLOW_REGROUP = 0x100,
    AP_USE_COVER = 0x200,
    AP_USE_PICKUPS = 0x400,
    AP_ALLOW_HIDING = 0x800,
    AP_RESPOND_TO_SUMMARY_ICONS = 0x1000,
    AP_INCLUDE_BONUS_FOR_PLAYERS_CURRENT_TARGET = 0x2000
};

class cActionParameterData : public cEntity {
public:
    REFLECT_DECLARE(cActionParameterData)
    static cTypeList sBaseTypes;
    cActionParameterData();
    virtual ~cActionParameterData();
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  u32 mFlags;                          // eActionParameterFlags; 0x372F by default
  f32 mPSRangeOverride;                // 0 by default; a personal space range (sActionData::mPSRangeOverride)
};
#endif
