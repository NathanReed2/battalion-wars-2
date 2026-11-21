// Reflected class. The area is a
// sphere of radius mAreaOfEffect around the object.
#ifndef GAME_CAMBIENTAREAPOINTSOUNDSPHERE_H
#define GAME_CAMBIENTAREAPOINTSOUNDSPHERE_H

#include "game/cAmbientAreaPointSound.h"
#include "game/cObjectCreateArgs.h"

class cAmbientAreaPointSoundSphere : public cAmbientAreaPointSound {
public:
    REFLECT_DECLARE(cAmbientAreaPointSoundSphere)

    cAmbientAreaPointSoundSphere();
    virtual ~cAmbientAreaPointSoundSphere();
    virtual int isCameraInArea();                  // (camera distance <= mAreaOfEffect)
    virtual void randomizePosition(sVector4*);        // (random x and z offset in the circle)
    virtual void onOneShotPlayed(sVector4*);        // empty
    virtual void onUpdated();                 // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    f32 mAreaOfEffect;           // "mAreaOfEffect" (sFloat32): 100; the radius
    u8 pad_AC[4];
};

#endif
