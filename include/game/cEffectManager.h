// The effect manager (global gEffectManager): owns the effect engine (a cEffectPlatform), the
// definitions of the effects loaded by name, and the camera effect with its fade.
#ifndef GAME_CEFFECTMANAGER_H
#define GAME_CEFFECTMANAGER_H

#include "game/cEffectHandle.h"
#include "game/sVector3.h"
#include "game/sVector4.h"
#include "game/cEffectDefList.h"

class cEffectPlatform;
class cEffectDef;

class cEffectManager {
public:
    cEffectManager();
    ~cEffectManager();
    static void* operator new(unsigned long);
    static void operator delete(void*);
    static void create();
    static void destroy();
    void update(int, int, int, int);                                                     // the game loop's per-frame call (mode, arg1, arg2, arg3)
    void sortParticles(int);                                                                 // (enable)
    void advanceParticles(int);                                                                  // (enable)
    void updateCameraEffect(int);                                                       // (enable)
    void flush();
    cEffectDef* createDef();
    void addDef(const char*, const char*, int);                                         // (name, effectFile, type)
    int loadEffect(int, int, const char*, int);                                         // (file, size, name, type)
    // start: the position (x, y, z) is read through the pointer
    void start(const cEffectDef* effect, cEffectHandle* handle, const sVector3* position, int a, int b);
    void stopEffect(const cEffectDef*);                                                 // (effect)
    cEffectDef* find(const char*) const;                                                     // by the engine's name, ignoring case (name)
    void setDrawParticleLists(u8);                                                            // stores the argument in the engine's byte +4

  cEffectPlatform* mpEngine;
  u32 mDefCount;                   // definitions added so far
  cEffectDefList mDefs;             // the definitions (cEffectDefList.h)
  const cEffectDef* mpCameraEffect;
  cEffectHandle mCameraHandle;
    // the camera effect
  f32 mCameraEffectIntensity;      // SetCameraEffectIntensity
  s8 mCameraEffectFade;            // 1 fading in, -1 fading out
  u8 pad_55[3];
  f32 mCameraEffectFadeElapsed;    // reset to 0 when a fade starts
  f32 mCameraEffectFadeTime;       // the fade's length in seconds
  u8 mFlushing;                    // set while flush() runs
  u8 pad_61[7];
  sVector4 mCameraPosition;         // gOrigin at first; the engine copies the camera's position row here
};
extern cEffectManager* gEffectManager;

#endif
