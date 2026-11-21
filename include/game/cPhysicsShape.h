// Base of the wrappers around the engine's shapes.
#ifndef GAME_CPHYSICSSHAPE_H
#define GAME_CPHYSICSSHAPE_H

#include "game/gtypes.h"
#include "game/sVector3.h"
#include "game/sVector4.h"

class cAgeiaScene;
class NxShapeDesc;

class cPhysicsShape {
public:
    cPhysicsShape(cAgeiaScene* owner);
    virtual void release();
    virtual ~cPhysicsShape();
    virtual NxShapeDesc* getShapeDesc() = 0;
    virtual void updateShape() = 0;
    virtual void setPositionXYZ(f32 x, f32 y, f32 z) = 0;
    virtual void setPosition(const sVector4* v) = 0;
    virtual void setPositionVec3(const sVector3* v) = 0;
    virtual void getPosition(sVector4* out) const = 0;
    virtual void setOrientation(const f32* m) = 0;
    virtual void getTransform(f32* out) const = 0;
    virtual void setTransform(const f32* m) = 0;
    virtual void getOrientation(f32* out) const = 0;
    virtual void setCollisionEnabled(int on) = 0;
    virtual void setUserData(int value);
    virtual void drawDebug() = 0;
    static void operator delete(void* object);

  cAgeiaScene* mpOwner;
  s32 mKind;                      // shape kind: 0 box, 1 sphere, 2 capsule
  s32 mUserData;
};

#endif
