// The reflected cActionParameterData (the parameters of one action type) and cActionParameters (one cActionParameterData
// per action type and transit flag), the default action data and the static initialiser with the flags enum and both
// classes' property tables.
#include "game/cActionParameterData.h"
#include "game/cActionParameters.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagValue.h"
#include "game/cFlagsDescriptor.h"
#include "game/cLevelSettings.h"
#include "game/net/cStopAndGuardOrder.h"

// cActionParameterData:
REFLECT_REGISTER_PROPERTY(cActionParameterData)

REFLECT_SAVE(cActionParameterData)

REFLECT_CREATE(cActionParameterData)

REFLECT_ISKINDOF(cActionParameterData, cEntity)

REFLECT_RESOLVE(cActionParameterData, cEntity)

REFLECT_GET_CLASS(cActionParameterData)

REFLECT_PROPERTIES(cActionParameterData, cEntity)

// cActionParameters:
REFLECT_REGISTER_PROPERTY(cActionParameters)

REFLECT_SAVE(cActionParameters)

REFLECT_CREATE(cActionParameters)

REFLECT_ISKINDOF(cActionParameters, cEntity)

REFLECT_RESOLVE(cActionParameters, cEntity)

REFLECT_GET_CLASS(cActionParameters)

REFLECT_PROPERTIES(cActionParameters, cEntity)

cActionParameterData::cActionParameterData() {
    mFlags = AP_SHOOT_ON_SIGHT | AP_RETURN_FIRE | AP_RETURN_FIRE_IF_ALLY_SHOT | AP_SHOOT_IF_IN_PERSONAL_SPACE
             | AP_ATTACK_UNTIL_NO_TARGETS | AP_ALLOW_REGROUP | AP_USE_COVER | AP_USE_PICKUPS
             | AP_RESPOND_TO_SUMMARY_ICONS | AP_INCLUDE_BONUS_FOR_PLAYERS_CURRENT_TARGET;
    mPSRangeOverride = 0.0f;
}

cActionParameterData::~cActionParameterData() {}

int cActionParameterData::getPool() {
    return 0;
}

void cActionParameterData::endCreate() {}

cActionParameters::cActionParameters() {
    mpWaitData = 0;
    mpWaitTransitData = 0;
    mpGuardData = 0;
    mpGuardTransitData = 0;
    mpAttackData = 0;
    mpAttackTransitData = 0;
    mpFollowData = 0;
    mpFollowTransitData = 0;
    mpPatrolData = 0;
    mpPatrolTransitData = 0;
    mpUseCoverData = 0;
    mpUseCoverTransitData = 0;
    mpRegroupData = 0;
    mpRegroupTransitData = 0;
    mpHideData = 0;
    mpHideTransitData = 0;
}

cActionParameters::~cActionParameters() {}

int cActionParameters::getPool() {
    return 0;
}

void cActionParameters::endCreate() {}

// ---- static initialiser: the default action data, the flags enum, both classes' statics and property tables ----

// the action data cLevelSettings::getActionData hands out without the level's (other units see it as an sActionData)
cActionParameterData gDefaultActionParameterData;

#define AP_FLAG(flag) cFlagValue(#flag, flag)

static cFlagsDescriptor sActionParameterFlags("eActionParameterFlags",
    AP_FLAG(AP_SHOOT_ON_SIGHT) | AP_FLAG(AP_RETURN_FIRE) | AP_FLAG(AP_RETURN_FIRE_IF_ALLY_SHOT)
    | AP_FLAG(AP_SHOOT_IF_IN_PERSONAL_SPACE) | AP_FLAG(AP_FOLLOW_TARGET_FOREVER) | AP_FLAG(AP_ATTACK_UNTIL_NO_TARGETS)
    | AP_FLAG(AP_ALLOW_REGROUP) | AP_FLAG(AP_USE_COVER) | AP_FLAG(AP_USE_PICKUPS) | AP_FLAG(AP_ALLOW_HIDING)
    | AP_FLAG(AP_RESPOND_TO_SUMMARY_ICONS) | AP_FLAG(AP_INCLUDE_BONUS_FOR_PLAYERS_CURRENT_TARGET));

REFLECT_STATICS(cActionParameterData, cEntity, cActionParameterData::create, cTypeLink(0))

REFLECT_REGISTRAR(cActionParameterDataRegistrar, sActionParameterDataRegistrar)

inline cActionParameterDataRegistrar::cActionParameterDataRegistrar() {
    REFLECT_PROPERTY(cSUInt32PropertyDef, cActionParameterData, "sUInt32", mFlags, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cActionParameterData, "sFloat", mPSRangeOverride, 1, 4);
}

REFLECT_STATICS(cActionParameters, cEntity, cActionParameters::create, cTypeLink(0))

REFLECT_REGISTRAR(cActionParametersRegistrar, sActionParametersRegistrar)

// one action data member, registered by its property name (the members keep the names other units use)
#define ACTION_DATA(Member, Name)                                                                                      static cObjectPropertyDef s_##Name("cActionParameterData", #Name, cActionParameters::registerProperty,                                                offsetof(cActionParameters, Member), 1, 4)

inline cActionParametersRegistrar::cActionParametersRegistrar() {
    ACTION_DATA(mpWaitData, mpWaitData);
    ACTION_DATA(mpWaitTransitData, mpWaitTransitData);
    ACTION_DATA(mpGuardData, mpGuardData);
    ACTION_DATA(mpGuardTransitData, mpGuardTransitData);
    ACTION_DATA(mpAttackData, mpAttackData);
    ACTION_DATA(mpAttackTransitData, mpAttackTransitData);
    ACTION_DATA(mpFollowData, mpFollowData);
    ACTION_DATA(mpFollowTransitData, mpFollowTransitData);
    ACTION_DATA(mpPatrolData, mpPatrolData);
    ACTION_DATA(mpPatrolTransitData, mpPatrolTransitData);
    ACTION_DATA(mpUseCoverData, mpUseCoverData);
    ACTION_DATA(mpUseCoverTransitData, mpUseCoverTransitData);
    ACTION_DATA(mpRegroupData, mpRegroupData);
    ACTION_DATA(mpRegroupTransitData, mpRegroupTransitData);
    ACTION_DATA(mpHideData, mpHideData);
    ACTION_DATA(mpHideTransitData, mpHideTransitData);
}
