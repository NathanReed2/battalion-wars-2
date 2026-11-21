// Wrapper of a shape; cAgeiaBody reads mpDesc and calls setShape.
#ifndef GAME_CAGEIASHAPE_H
#define GAME_CAGEIASHAPE_H

#include "game/cPhysicsShape.h"

class cEngineShape;

extern "C" {
// shape wrapper initialisers
void physShapeInitBox(class cAgeiaShape* self, f32 a, f32 b, f32 c, int material);
void physShapeInitSphereByIndex(class cAgeiaShape* self, f32 a, int material);
void physShapeInitSphereById(class cAgeiaShape* self, f32 a, u16 material);
void physShapeInitCapsule(class cAgeiaShape* self, f32 a, f32 b, int material);
}

// Wrapper of a shape; mpShape is the engine's shape, mpDesc its description record
class cAgeiaShape : public cPhysicsShape {
public:
    cAgeiaShape(cAgeiaScene* owner);
    static void* operator new(u32 size);
    static void operator delete(void* object);

    virtual void release();
    virtual ~cAgeiaShape();
    virtual NxShapeDesc* getShapeDesc();
    virtual void updateShape();
    virtual void setPositionXYZ(f32 x, f32 y, f32 z);
    virtual void setPosition(const sVector4* v);
    virtual void setPositionVec3(const sVector3* v);
    virtual void getPosition(sVector4* out) const;
    virtual void setOrientation(const f32* m);
    virtual void getTransform(f32* out) const;
    virtual void setTransform(const f32* m);
    virtual void getOrientation(f32* out) const;
    virtual void setCollisionEnabled(int on);
    virtual void setUserData(int value);
    virtual void drawDebug();

    void applyPose();
    void setShape(cEngineShape* shape);
    NxShapeDesc* getDesc() const { return mpDesc; }    // inline

  cEngineShape* mpShape;
  sVector3 mDimensions;
  f32 mPose[16];
  NxShapeDesc* mpDesc;
  u32 pad_64;
};

#endif
