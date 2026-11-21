// Reflected class. The area is a
// box of mAreaOfEffect around the object.
#ifndef GAME_CAMBIENTAREAPOINTSOUNDBOX_H
#define GAME_CAMBIENTAREAPOINTSOUNDBOX_H

#include "game/cAmbientAreaPointSound.h"
#include "game/cObjectCreateArgs.h"

class cAmbientAreaPointSoundBox : public cAmbientAreaPointSound {
public:
    REFLECT_DECLARE(cAmbientAreaPointSoundBox)

    cAmbientAreaPointSoundBox();
    virtual ~cAmbientAreaPointSoundBox();
    virtual int isCameraInArea();                  // (camera in the box's frame)
    virtual void randomizePosition(sVector4*);        // (random x and z offset in the box)
    virtual void onOneShotPlayed(sVector4*);        // empty
    virtual void onUpdated();                 // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    sVector4 mAreaOfEffect;      // "mAreaOfEffect" (sVector4): 20, 10, 5; the full extent of the box
};

#endif
