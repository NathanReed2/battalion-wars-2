// Interface base of the vehicle physics object: four pure virtuals that the physics object
// overrides. The collision responses called from cSurfaceVehicle
// take this base as `this`.
#ifndef GAME_CVEHICLECOLLISIONRESPONSE_H
#define GAME_CVEHICLECOLLISIONRESPONSE_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"

struct sVector4;

class cPhysicsObject;
class cHitHandler;

// What the collision test fills in (initialised from the origin).
struct sContact {
    // copies of gOrigin
    sContact() {
        psCopyVec4Pairs(mNormal, &gOrigin);
        psCopyVec4(&mPoint, &gOrigin);
        mHit = 0;
    }
  sVector4 mNormal;
  sVector4 mPoint;
  f32 mPenetration;
  u8 mHit;
};

// The hit passed to the hit handler.
struct sContactEvent {
  cPhysicsObject* mOther;
  f32 mStrength;
  f32 mDepth;
  const sVector4* mNormal;
  const sVector4* mPoint;
};

// An oriented box: three axes and a centre.
struct sBox {
  sVector4 mAxis[3];
  sVector4 mCentre;
};

class cVehicleCollisionResponse {
public:
    cVehicleCollisionResponse();
    virtual void applyBump(const sVector4* normal, const sVector4* velocity, f32 strength) = 0;
    virtual f32 getCollisionMass() = 0;
    virtual f32 getTotalMass() = 0;
    virtual f32 getMomentOfInertia() = 0;

    // Damage from running into `target` at speed, scaled by the controller's collision mass.
    void applyImpactDamage(cPhysicsObject* source, cPhysicsObject* target, int attacker, int, int);
    void collideMovingHull(cPhysicsObject* unit, cPhysicsObject* other);
    f32 getImpactShare(cPhysicsObject* unit, cPhysicsObject* other);
    void getAnchorPoint(sVector4* out, cPhysicsObject* unit);
    void hitSphere(cPhysicsObject* unit, const sVector4* sphere, cPhysicsObject* target, const sVector4* otherSphere,
                   sVector4* point, int kind, f32 limit);
    void hitBox(cPhysicsObject* unit, const sVector4* sphere, cPhysicsObject* target, void* world, const sBox* box,
                f32 strength);
    void collide(cPhysicsObject* unit, cPhysicsObject* other);
    void bounceOff(sVector4* direction, cPhysicsObject* unit, cPhysicsObject* other);
};

const sVector4* getBodyOffset();

#endif
