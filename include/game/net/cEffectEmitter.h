// cEffectEmitter: an effect definition plus position that starts and stops its effect through the effect manager.
#ifndef GAME_NET_CEFFECTEMITTER_H
#define GAME_NET_CEFFECTEMITTER_H

#include "game/cEffectManager.h"
#include "game/sVector4.h"

// Four floats without sVector4's constructor: the emitter's position member is not default-constructed.
struct sPosition4 {
    void set(const sVector4& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        w = v.w;
    }

  f32 x;
  f32 y;
  f32 z;
    f32 w;
};

class cEffectEmitter : public cEffectHandle {
public:
    cEffectEmitter();
    ~cEffectEmitter();
    void setActive(int active);
    void setActiveInRange(const void* owner, const sVector4* position, f32 range);
    void init(const cEffectDef* effect, const sVector4* position, int flagA, int flagB);
    void setAttach(const cAttachPoint* attach);
    void clear();

  const cEffectDef* mpEffect;
  u32 mFlagA : 1;          // passed to cEffectManager::start
    u32 mWanted : 1;                    // setActive(1) was called
    u32 mStarted : 1;                   // the effect is running
    u32 mFlagB : 1;                     // set by init; setActive(0) leaves the effect alone while it is set
    u32 mReserved : 28;                 // cleared by the constructor
  sPosition4 mPosition;
};

#endif
