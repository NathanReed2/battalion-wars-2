#ifndef GAME_PHYSICS_CAGEIASHAPEDESCS_H
#define GAME_PHYSICS_CAGEIASHAPEDESCS_H
#include "game/physics/cEngineInterfaces.h"

#include "game/cPhysicsShape.h"

class NxShapeDesc;
#include "game/cAgeiaShape.h"
#include "physx/NxShapeDesc.h"

class NxBoxShapeDesc : public NxShapeDesc {
public:
    NxBoxShapeDesc() : NxShapeDesc(2) {
        setToDefault();
    }
    virtual ~NxBoxShapeDesc() {}
    virtual void setToDefault();
    virtual bool isValid() const;

  sVector3 dimensions;
};

class NxCapsuleShapeDesc : public NxShapeDesc {
public:
    NxCapsuleShapeDesc() : NxShapeDesc(3) {
        setToDefault();
    }
    virtual ~NxCapsuleShapeDesc() {}
    virtual void setToDefault();
    virtual bool isValid() const;

  f32 radius;
  f32 height;
  s32 flags;
};

class NxSphereShapeDesc : public NxShapeDesc {
public:
    NxSphereShapeDesc() : NxShapeDesc(1) {
        setToDefault();
    }
    virtual ~NxSphereShapeDesc() {}
    virtual void setToDefault();
    virtual bool isValid() const;

  f32 radius;
};

#endif
