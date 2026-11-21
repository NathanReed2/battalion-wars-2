// Base of the cheat code reader.
#ifndef GAME_CCHEATCODEREADERBASE_H
#define GAME_CCHEATCODEREADERBASE_H

#include "game/gtypes.h"

class cCheatCodeReaderBase {
public:
    cCheatCodeReaderBase();
    virtual ~cCheatCodeReaderBase();
    virtual void initialise() {}
    virtual void resetCheatState() {}
    virtual void scanButtons(void* view) = 0;     // cGame::updateEngine passes the view
    virtual int isGameRunning() { return !isGameFrozen(); }    // cGame::idleFrame tests it
    virtual void updateFreeCamera();
    virtual void drawOverlay();
    virtual int isHudHidden();                    // (defined in cCheatCodeReader); an int: cHUD::render tests it without extending a byte
    virtual bool isFreeCameraActive();                   // (defined in cCamera): false
    virtual int isGameFrozen() { return 0; }
    virtual int isPlayerInvulnerable();                   // unitIsInvulnerable tests it
    virtual int isArmyInvulnerable();                   // unitIsInvulnerable tests it before the army cheat

    void clearFlags();                      // clears the three flags, scale 1
    void init(int owner);

    static cCheatCodeReaderBase* sInstance;         // set by the constructor

  int mOwner;
  float mOffset;
  float mScale;
  u8 pad_10[4];
  u8 mFlag14;
  u8 mFlag15;
  u8 mFlag16;
};

#endif
