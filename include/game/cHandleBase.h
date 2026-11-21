#ifndef GAME_CHANDLEBASE_H
#define GAME_CHANDLEBASE_H

#include "game/gtypes.h"

struct cAttachPoint;
struct sVector4;
struct sTequilaFrame;
class cHandleBase;

// The handle's functions that have no C++ owner proven yet (the functions of cHandleBaseSetters and cHandleBase); the handle is a
// link of the mover list (cTequilaParticleSystem) whose mpEffect is the sTequilaFrame the engine moves
extern "C" {
void effectHandleSetPositionXyz(cHandleBase*, const sVector4*);
void effectHandleSetOrientation(cHandleBase*, const sVector4*);
void handleBaseRemoveFromList(cHandleBase*);                         // unlinks the handle from the list (the destructor's call)
void effectHandleSetFrame(cHandleBase*, void*);
void effectHandleClearFrame(cHandleBase*);
void effectHandleSetPosition(cHandleBase*, sVector4*);
void effectHandleSetRotationRows(cHandleBase*, sVector4*);
void effectHandleSetRotationRowsTransposed(cHandleBase*, sVector4*);   // not const: see cHandleBase   //
void effectHandleSetTimeStamp(cHandleBase*, f32);
void effectHandleSetFrameFlags(cHandleBase*, int);
void effectHandlePushOnList(cHandleBase*);
void effectHandleInterpolateRenderPosition(cHandleBase*);
void effectHandleRemoveFromList(cHandleBase*);
}

// Handle to a running particle/sound effect.
class cHandleBase {
public:
    cHandleBase();
    ~cHandleBase();
    void stop(int immediate);
    int isActive() const;
    void setAttachPoint(const cAttachPoint* attach);
    void setIntensity(const void* data, f32 value);

  cHandleBase* mpNext;                        // the list of movers (cTequilaParticleSystem)
  sTequilaFrame* mpEffect;
};

#endif
