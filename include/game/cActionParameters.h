// Reflected class.
#ifndef GAME_CACTIONPARAMETERS_H
#define GAME_CACTIONPARAMETERS_H

#include "game/cEntity.h"

struct sActionData;            // cActionParameterData as other units see it; the default one is the object
struct cObjectCreateArgs;
class cTypeList;

class cActionParameters : public cEntity {
public:
    REFLECT_DECLARE(cActionParameters)
    static cTypeList sBaseTypes;
    cActionParameters();
    virtual ~cActionParameters();
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    // The pairs cLevelSettings::getActionData reads: [type][flag set]
  sActionData* mpWaitData;                       // property mpWaitData
  sActionData* mpWaitTransitData;                       // property mpWaitTransitData
  sActionData* mpGuardData;                       // property mpGuardData
  sActionData* mpGuardTransitData;                       // property mpGuardTransitData
  sActionData* mpAttackData;                       // property mpAttackData
  sActionData* mpAttackTransitData;                       // property mpAttackTransitData
  sActionData* mpFollowData;                       // property mpFollowData
  sActionData* mpFollowTransitData;                       // property mpFollowTransitData
  sActionData* mpPatrolData;                       // property mpPatrolData
  sActionData* mpPatrolTransitData;                       // property mpPatrolTransitData
  sActionData* mpUseCoverData;                       // property mpUseCoverData
  sActionData* mpUseCoverTransitData;                       // property mpUseCoverTransitData
  sActionData* mpRegroupData;                       // property mpRegroupData
  sActionData* mpRegroupTransitData;                       // property mpRegroupTransitData
  sActionData* mpHideData;                       // property mpHideData
  sActionData* mpHideTransitData;                       // property mpHideTransitData
};

#endif
