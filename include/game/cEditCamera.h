// Reflected class. Its own writeProperties follows cEntity's virtuals;
// the descriptor's base is cReflect.
#ifndef GAME_CEDITCAMERA_H
#define GAME_CEDITCAMERA_H

#include "game/cEntity.h"
#include "game/cMatrix4x4.h"

class cTypeList;
struct cObjectCreateArgs;

class cEditCamera : public cEntity {
public:
    REFLECT_DECLARE(cEditCamera)

    cEditCamera();                                                  // also files itself in sCameras
    virtual ~cEditCamera();                                         // strong after the constructor
    static cReflect* create(const cObjectCreateArgs*);

    static cTypeList sBaseTypes;
    static cEditCamera* sCameras[2];                                // the first two cameras created

  u8 pad_14[4];
  cMatrix4x4 mMatrix;                                  // registered property "mMatrix"
  f32 mRoll;                                           // registered property "mRoll"
  u8 mbActive;                                           // 0 in the constructor
  u8 pad_5D[3];
};

#endif
