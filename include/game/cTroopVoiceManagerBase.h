#ifndef GAME_CTROOPVOICEMANAGERBASE_H
#define GAME_CTROOPVOICEMANAGERBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cTroopVoiceMessageBase;

class cTroopVoiceManagerBase : public cBase {
public:
    REFLECT_DECLARE(cTroopVoiceManagerBase)
    static cTypeList sBaseTypes;
    cTroopVoiceManagerBase();
    virtual ~cTroopVoiceManagerBase();
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  cTroopVoiceMessageBase* mMessage[47];       // by message id (anything above 0x2E gives 0)
};

extern "C" cTroopVoiceMessageBase* troopVoiceManagerGetMessage(cTroopVoiceManagerBase* manager, int id);

#endif
