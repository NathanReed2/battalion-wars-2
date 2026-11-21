// One effect the manager knows by name: made by cEffectManager::addDef, found by name with
// cEffectManager::find, started with cEffectManager::start. A pool item of the manager's list.
#ifndef GAME_CEFFECTDEF_H
#define GAME_CEFFECTDEF_H

#include "game/cPoolItem.h"

class cGrowPoolListBase;

class cEffectDef : public cPoolItem {
public:
    cEffectDef();
    virtual ~cEffectDef();
    static void* operator new(unsigned long, cGrowPoolListBase&);   // inline in cEffectManager
    static void operator delete(void*);                             // inline in cEffectManager

  int mIndex;                          // the engine's number of the effect (tequilaFindDefinition)
  char mName[0x40];                    // the name the game gave it
  char mEffectName[0x40];              // the engine's name for the index; find() compares it
  int mType;                           // 1 or 2: the camera effect follows the view (cEffectManager::updateCameraEffect)
  f32 mScale;                          // the constructor stores 1.0f
};

#endif
