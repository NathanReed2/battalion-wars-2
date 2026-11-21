// One aiming reticule of the HUD; cHUDVariables holds eight of them.
#ifndef GAME_CRETICULESTATE_H
#define GAME_CRETICULESTATE_H

#include "game/cBase.h"
#include "game/sU8Color.h"

class cSprite;
struct cObjectCreateArgs;
class cTypeList;

// The reflected enum "eReticuleBlendMode"
enum eReticuleBlendMode {
    RBM_Modulated = 0,
    RBM_Additive = 1
};

class cReticuleState : public cBase {
public:
    REFLECT_DECLARE(cReticuleState)
    static cTypeList sBaseTypes;

    cReticuleState();
    virtual ~cReticuleState();
    virtual void onLevelLoaded();                      // empty

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  cSprite* m_primarySprite;
  cSprite* m_secondarySprite;
  cSprite* m_secondaryNonLockSprite;
  cSprite* m_powerbarSpriteLeft;
  cSprite* m_powerbarSprite;
  cSprite* m_powerbarSpriteBg;
  sU8Color m_powerbarStartColour;
  sU8Color m_powerbarNormalEndColour;
  sU8Color m_powerbarAdvancedEndColour;
  sU8Color m_powerbarBgColour;
  s32 m_eBlendMode;                                  // eReticuleBlendMode
};

#endif
