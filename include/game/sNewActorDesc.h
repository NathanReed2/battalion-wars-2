// What the engine world takes to make an actor; the physics actor code fills it and reads it.
#ifndef GAME_SNEWACTORDESC_H
#define GAME_SNEWACTORDESC_H

#include "game/cAgeiaActorInterface.h"
#include "game/sShapeList.h"
#include "game/gtypes.h"
#include <stdio.h>
#include <string.h>
#include "MSL/internal/wstring.h"

struct sShapeDesc;

struct sNewActorDesc {
    sNewActorDesc() {
        memset(this, 0, sizeof(*this));
        mpShapeDesc = 0;
        density = 0.0f;
        setIdentity();
        flags = 0;
        userData = 0;
        name = 0;
        group = 0;
        mShapes.clear();
        type = 1;
    }

    void setIdentity() {
        mPose.m[0] = 1.0f;
        mPose.m[1] = 0.0f;
        mPose.m[2] = 0.0f;
        mPose.m[3] = 0.0f;
        mPose.m[4] = 1.0f;
        mPose.m[5] = 0.0f;
        mPose.m[6] = 0.0f;
        mPose.m[7] = 0.0f;
        mPose.m[8] = 1.0f;
        mPose.m[9] = mPose.m[10] = mPose.m[11] = 0.0f;
    }

  sActorMat34 mPose;
  sShapeDesc* mpShapeDesc;
  f32 density;
  u32 flags;
  u16 group;
  u16 pad_3E;
  u32 userData;
  u32 name;
  u32 type;
  sShapeList mShapes;              // NxActorDesc's shapes
};

#endif
