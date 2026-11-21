// cVehicleCollisionResponse: the collision responses of a moving vehicle (ramming damage, bouncing off, hitting
// spheres and boxes).
#include "game/cObject.h"
#include "game/cPhysicsMaterial.h"
#include "game/cPhysicsGlobalParams.h"
#include "game/cPhysicsGlobalParamSet.h"
#include "game/cPhysicsEngine.h"
#include "game/cReflectedPhysicsParams.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cPhysicsObject.h"
#include "game/cBuildingImp.h"
#include "game/cUnit.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/physics_calls.h"
#include "game/cCamera.h"
#include "game/collision_tests.h"
#include "game/cCharacter.h"
#include "game/cSceneryCluster.h"
#include "game/cWaterVehicle.h"
#include "game/cWorld.h"
#include "game/cProbeHit.h"
#include "game/cGroundProbe.h"
#include "game/cGroundVehicle.h"
#include "game/cClassDescriptor.h"
#include "game/cSurfaceVehicle.h"
#include "game/net/cNetObjectMessage.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cRunOverWarningMessage.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/msl_math_calls.h"
#include "MSL/cmath"
#include "game/cPickup.h"
#include "game/cAnimatedModel.h"
#include "game/scalar_ops.h"
#include "game/cArmyAllegiance.h"
#include "game/cCutsceneSkip.h"
#include "game/cProjectile.h"
#include "game/cameraUpdate.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/cWeapon.h"

extern sPlayerManager* gPlayerControllers;  // player manager

// Tuning values of the impact damage.
static f32 sMinImpactSpeed = 1.0f;
static f32 sCollisionMassDivisor = 25.0f;
static f32 sPercentDivisor = 100.0f;
static f32 sImpulseScale = 10.0f;

// Two bounding spheres (w is the radius) overlap.
inline bool spheresOverlap(const sVector4& a, const sVector4& b) {
    f32 distSq = psDistSq3(&a, &b);
    f32 radius = a.w + b.w;
    f32 radiusSq = radius * radius;
    return distSq < radiusSq;
}

// Length with the guard of the inline square root.
static inline f32 lengthOf(const sVector4& v) {
    return fastSqrt(psLengthSq3(&v));
}

// |a| + |b|.
static inline f32 absSum(f32 a, f32 b) { return __fabsf(b) + absf(a); }

// xyz divided by the length already computed; zero when it is tiny (w kept).
// the unit's members through its real class (in the European version they move with cUnit)
static inline cSurfaceVehicle* surfaceOf(cPhysicsObject* unit) {
    return reinterpret_cast<cSurfaceVehicle*>(unit);
}

static inline sVector4 directionOf(const sVector4& v, f32 length) {
    sVector4 result;
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        result.x = v.x * inverse;
        result.y = v.y * inverse;
        result.z = v.z * inverse;
    } else {
        result.x = result.y = result.z = 0.0f;
    }
    result.w = v.w;
    return result;
}

// v seen from the frame of a matrix
static inline void toFrameOf(sVector4* out, const sVector4& v, const sMatrix& frame) {
    sMatrix inverse;
    invertRigid(inverse.mRow, frame.mRow);
    psXformDirWAfterHigh(out, &v, &inverse);
}

// the matrix axis, signed, of the face of `box` the direction (turned into the matrix's frame) points at
static inline void faceAxisInMatrix(sVector4* out, const sBounds* box, const sVector4* direction, const sMatrix* m) {
    sVector4 local;
    toFrameOf(&local, *direction, *m);
    switch (boundsFindFaceTowardDirection(box, &local)) {
    case 0:
        psCopyVec4(out, &m->mRow[0]);
        break;
    case 2:
        psCopyVec4(out, &m->mRow[1]);
        break;
    case 4:
        psCopyVec4(out, &m->mRow[2]);
        break;
    case 1: {
        sVector4 negated;
        psNeg3(&negated, m->mRow[0]);
        psCopyVec4(out, &negated);
        break;
    }
    case 3: {
        sVector4 negated;
        psNeg3(&negated, m->mRow[1]);
        psCopyVec4(out, &negated);
        break;
    }
    case 5: {
        sVector4 negated;
        psNeg3(&negated, m->mRow[2]);
        psCopyVec4(out, &negated);
        break;
    }
    }
}

extern "C" u32 unitGetFlags(cPhysicsObject* unit);

cVehicleCollisionResponse::cVehicleCollisionResponse() {}

// A unit hitting another object at speed: units (and buildings, for vehicles that flatten them) take damage from
// the speed, the vehicle's collision mass and, against buildings, the vehicle's building-damage scale; everything
// else that can be destroyed takes a fixed hit.
void cVehicleCollisionResponse::applyImpactDamage(cPhysicsObject* source, cPhysicsObject* target, int attacker, int, int) {
    bool flattensBuilding = false;
    if (target->isKindOf(&cBuildingImp::sClass)) {
        if (source->getSurfaceVehicleBase()->mFlag3AC != 0) {
            flattensBuilding = true;
        }
    }
    if (target->isKindOf(&cUnit::sClass) || flattensBuilding) {
        const sVector4* velocity = source->getVelocity();
        f32 speedSq = psLengthSq3(velocity);
        if (target->getMaterial() != 0 && speedSq > sMinImpactSpeed * sMinImpactSpeed) {
            sTransform* from = source->getBody();
            sTransform* to = target->getBody();
            sVector4 offset = psSub3(to->mMatrix.mRow[3], from->mMatrix.mRow[3]);
            velocity = source->getVelocity();
            // only when the source is moving towards the target
            if (psDot3(&offset, velocity) > 0.0f) {
                f32 speed = psSqrtNewton(speedSq);
                f32 damage = speed * (source->getPhysicsController()->getParams()->collisionMass / sCollisionMassDivisor);
                if (flattensBuilding) {
                    damage *= (f32)source->getSurfaceVehicleBase()->mScale3B0 / sPercentDivisor;
                }
                damage = clampInPlace(damage, 10.0f, 100.0f);
                target->getMaterial()->hit(source, attacker, (int)damage, 0, 1.0f);
            }
        }
    } else if (target->isKindOf(&cDestroyableObject::sClass) && target->mDestroyed == 0) {
        target->applyImpactDamage(source, attacker, 0x7D00, 0, 1.0f);
    }
}

const sVector4* cPhysicsObject::getVec248() {
    return &mVec248;
}

// A moving hull (a vehicle that moves or turns) touching `other`: damage when it rams something, else bounce off.
void cVehicleCollisionResponse::collideMovingHull(cPhysicsObject* unit, cPhysicsObject* other) {
    sContact contact;
    sVector4 point = gOrigin;
    if (unit == 0) {
        return;
    }
    if (!unit->isKindOf(&cWaterVehicle::sClass) && (surfaceOf(unit)->mpAttachPoints == 0 || surfaceOf(unit)->mpAttachPoints->mWheelCount == 0)) {
        return;
    }
    if (lengthOf(*unit->getVelocity()) == 0.0f) {
        if (lengthOf(unit->mAngularVelocity) == 0.0f) {
            return;
        }
    }
    int isCluster = other->isKindOf(&cSceneryCluster::sClass);
    sCollisionShape* shape = other->getRenderable()->getShape();
    if (!collisionShapeVsShape(unit->mpShape, &contact, shape, isCluster)) {
        return;
    }
    if (other->isCrushableBy(unit) && objectIsLive(reinterpret_cast<cObject*>(other))) {
        applyImpactDamage(unit, other, 7, 30, 50);
    } else {
        psCopyVec4(&point, &contact.mNormal);
        if ((other->getRenderable()->getShape()->mFlags & 8) == 0 || !(psDot3(&point, &gAxisY) > 0.9f)) {
            bounceOff(&point, unit, other);
        }
    }
}

// How much of an impact `unit` takes: the other's mass over both masses; 1 when it does not apply.
f32 cVehicleCollisionResponse::getImpactShare(cPhysicsObject* unit, cPhysicsObject* other) {
    bool applies = false;
    bool otherIsVehicle = other->isKindOf(&cSurfaceVehicle::sClass);
    if (surfaceOf(unit)->mFlags5F4 & 0x01000000) {
        applies = true;
    } else if (other->isKindOf(&cUnit::sClass) && (other->mFlags2EC & 0x180) == 0 &&
               (!otherIsVehicle || (surfaceOf(other)->mFlags5F4 & 0x01000000) == 0)) {
        applies = true;
    }
    if (applies) {
        f32 otherMass;
        if (otherIsVehicle) {
            otherMass = other->getPhysicsController()->getParams()->collisionMass;
        } else if (other->getMassComponent() != 0) {
            otherMass = other->getMassComponent()->getMass();
        } else {
            otherMass = 1.0f;
        }
        return otherMass / (otherMass + getCollisionMass());
    }
    return 1.0f;
}

// The unit's anchor point in world space: its local offset along the right axis plus the forward axis (at least 1).
void cVehicleCollisionResponse::getAnchorPoint(sVector4* out, cPhysicsObject* unit) {
    psCopyVec4(out, &unit->mVec248);
    f32 forward = psDot3(out, &unit->mForward);
    f32 alongRight = psDot3(out, &unit->mRight);
    f32 d = forward - 1.0f;
    forward = d >= 0.0f ? forward : 1.0f;
    sVector4 anchor = psAdd3(psScale4XyFirst(unit->mForward, forward), psScale4(unit->mRight, alongRight));
    psCopyVec4(out, &anchor);
}

// A vehicle's sphere against a target's sphere (horizontal distance only): reports the hit to the vehicle's hit handler.
void cVehicleCollisionResponse::hitSphere(cPhysicsObject* unit, const sVector4* sphere, cPhysicsObject* target,
                             const sVector4* otherSphere, sVector4* point, int kind, f32 limit) {
    if (unit->mCollidable == 0) {
        return;
    }
    sVector4 offset = psSub3(*sphere, *otherSphere);
    offset.y = 0.0f;
    f32 gap = lengthOf(offset) - sphere->w - otherSphere->w;
    f32 depth = maxByDifference(0.01f, gap);
    if (!(depth < limit)) {
        return;
    }
    sVector4 anchor;
    getAnchorPoint(&anchor, unit);
    sVector4 contact = psSub3(anchor, *point);
    sContactEvent event;
    event.mStrength = limit;
    event.mDepth = depth;
    event.mOther = target;
    event.mPoint = &contact;
    event.mNormal = &offset;
    if (target->isKindOf(&cCharacter::sClass)) {
        if (!armiesAreEqualOrArmy5(unit->mTeam, target->mTeam, 1) && !armiesAreAllied(unit->mTeam, target->mTeam)) {
            return;
        }
        if (!hitRespondCharacter(unit->getSurfaceController(), &event, &unit->getSurfaceController()->mHitList)) {
            return;
        }
        if (kind == 3) {
            return;
        }
        if (kind == 2) {
            return;
        }
        cRunOverWarningMessage message(unit);
        message.dispatch(target->mNetChannel);
    } else {
        if (kind == 2) {
            hitRespondKind2(unit->getSurfaceController(), &event, &unit->getSurfaceController()->mHitList);
        }
        if (kind == 3) {
            hitRespondKind3(unit->getSurfaceController(), &event, &unit->getSurfaceController()->mHitList);
        } else {
            hitRespondDefault(unit->getSurfaceController(), &event, &unit->getSurfaceController()->mHitList);
        }
    }
}

// A vehicle's sphere against an oriented box found in the world: the push-out direction is the hit face's normal, flattened.
void cVehicleCollisionResponse::hitBox(cPhysicsObject* unit, const sVector4* sphere, cPhysicsObject* target, void* world,
                          const sBox* box, f32 strength) {
    if (unit->mCollidable == 0) {
        return;
    }
    sVector4 toSphere = psSub3Pairs(*sphere, box->mCentre);     // unused
    // sweep bounds: the unit's shape bounds, stretched along its forward axis by the velocity component
    sShapeBody* shape = unit->getModel()->mpBody;
    f32 sweep[8];
    sweep[0] = shape->mBounds.mMin.x;
    sweep[1] = shape->mBounds.mMin.y;
    sweep[2] = shape->mBounds.mMin.z;
    sweep[3] = shape->mBounds.mMin.w;
    sweep[4] = shape->mBounds.mMax.x;
    sweep[5] = shape->mBounds.mMax.y;
    sweep[6] = shape->mBounds.mMax.z;
    sweep[7] = shape->mBounds.mMax.w;
    f32 forward = psDot3(&unit->mVec248, &unit->mForward);
    sweep[6] += 1.0f;
    if (forward > 0.0f) {
        sweep[6] += forward;
    } else {
        sweep[2] += forward;
    }
    sVector4 hitPoint;
    // boxB (world: the box's bounds), matrixB (the sBox rows), boxA (the sweep bounds), matrixA (the unit's axes and position)
    if (!boundsIntersectBoxesByEdges(static_cast<const sBounds*>(world), reinterpret_cast<const sMatrix*>(box),
                     reinterpret_cast<const sBounds*>(sweep), reinterpret_cast<const sMatrix*>(&unit->mRight), &hitPoint)) {
        return;
    }
    // position of the unit relative to the hit, in the box's frame
    sVector4 rel = psSub3(unit->mPosition, hitPoint);
    sVector4 normal;
    faceAxisInMatrix(&normal, static_cast<const sBounds*>(world), &rel, reinterpret_cast<const sMatrix*>(box));
    rel.y = 0.0f;
    f32 depth = lengthOf(rel) - sphere->w;
    bool flattened = false;
    if (normal.y != 0.0f) {
        normal.y = 0.0f;
        flattened = true;
    }
    if (psLengthSq3(&normal) < 0.01f) {
        return;
    }
    if (flattened) {
        f32 length = psSqrtNewton(psLengthSq3(&normal));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            normal.x *= inverse;
            normal.y *= inverse;
            normal.z *= inverse;
        } else {
            normal.x = normal.y = normal.z = 0.0f;
        }
    }
    sVector4 anchor;
    getAnchorPoint(&anchor, unit);
    sContactEvent event;
    event.mStrength = strength;
    event.mDepth = depth;
    event.mOther = target;
    event.mPoint = &anchor;
    event.mNormal = &normal;
    hitRespondDefault(unit->getSurfaceController(), &event, &unit->getSurfaceController()->mHitList);
}

// Contact between `unit` and `other`: a local player's unit is pushed back and slowed, any other unit hands the contact to its hit handler.
void cVehicleCollisionResponse::collide(cPhysicsObject* unit, cPhysicsObject* other) {
    sCollisionShape* shape = other->getRenderable()->getShape();
    if (other != 0 && shape != 0) {
        // bounding spheres must overlap
        const sVector4& mine = unit->mpShape->mSphere;
        const sVector4& theirs = shape->mSphere;
        if (!spheresOverlap(mine, theirs)) {
            return;
        }
    }
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, unit) && !unit->getUnitCategory()) {
        collideMovingHull(unit, other);
        return;
    }
    if (shape->mSolid == 0) {
        return;
    }
    if (other->isTankCrushable()) {
        if (!objectIsLive(reinterpret_cast<cObject*>(other))) {
            return;
        }
    }
    sContact contact;
    sVector4 push;
    sVector4 unusedOrigin = gOrigin;  // never read
    sTransform* unitTransform = unit->getBody();
    sTransform* otherTransform = other->getBody();
    unitTransform->mMatrix.mRow[2].w = 0.0f;
    unitTransform->mMatrix.mRow[1].w = 0.0f;
    unitTransform->mMatrix.mRow[0].w = 0.0f;
    unitTransform->mMatrix.mRow[3].w = 1.0f;
    otherTransform->mMatrix.mRow[2].w = 0.0f;
    otherTransform->mMatrix.mRow[1].w = 0.0f;
    otherTransform->mMatrix.mRow[0].w = 0.0f;
    otherTransform->mMatrix.mRow[3].w = 1.0f;
    u32 shapeFlags = other->getRenderable()->getShape()->mFlags;
    int isCluster = other->isKindOf(&cSceneryCluster::sClass);
    if (!collisionShapeVsShape(unit->mpShape, &contact, other->getRenderable()->getShape(), isCluster)) {
        return;
    }
    psCopyVec4HiSplit(&push, &contact.mNormal);
    if (unit->mFlags2EC & 1) {
        f32 ratio = unit->getSurfaceController()->mSpeedRatio;
        f32 speed = unit->mSpeed;
        if ((speed <= 2.0f) & (ratio > 1.0f)) {
            psAddVec3To(&unitTransform->mMatrix.mRow[3], &push);
            return;
        }
    }
    if (shapeFlags & 8) {
        if (push.y > 0.0f && push.y > absSum(push.z, push.x) / 4.0f) {
            return;
        }
    }
    if (other->isCrushableBy(unit)) {
        applyImpactDamage(unit, other, 4, 80, 120);
    }
    if (unit->mFlags2EC & 0x180) {
        return;
    }
    if (other->isKindOf(&cUnit::sClass) && (other->mFlags2EC & 1)) {
        return;
    }
    if (other->isKindOf(&cSurfaceVehicle::sClass)) {
        cSurfaceVehiclePhysics* controller = unit->getPhysicsController();
        controller->mFlagB1 = 1;
    } else {
        cSurfaceVehiclePhysics* controller = unit->getPhysicsController();
        controller->mFlagB0 = 1;
    }
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, unit)) {
        f32 share = getImpactShare(unit, other);
        sVector4 direction;
        sVector4 otherVelocity;
        f32 otherSpeed;
        if (other->getVelocityInterface() != 0) {
            psCopyVec4(&otherVelocity, other->getVelocityInterface()->getVelocity());
            otherSpeed = lengthOf(otherVelocity);
        } else {
            otherVelocity.x = otherVelocity.y = otherVelocity.z = otherVelocity.w = otherSpeed = 0.0f;
        }
        if (otherSpeed > 0.0f) {
            applyBump(&push, &otherVelocity, share * sImpulseScale);
        }
        f32 speed = lengthOf(*unit->getVelocity());
        if (speed) {
            sVector4 unitDirection = directionOf(*unit->getVelocity(), speed);
            psCopyVec4(&direction, &unitDirection);
        }
        // how head-on the unit runs into the contact surface
        sVector4 against = psNeg3Pairs(push);
        f32 headOn = psDot3(&against, &direction);
        if (headOn > 0.0f) {
            f32 room = 1.0f - headOn;
            f32 cut = room >= 0.0f ? headOn : 1.0f;
            psCopyVec4(&unitTransform->mMatrix.mRow[3], &unit->mLastFreePosition);
            sVector4 slowed = psScale4(direction, speed * (1.0f - cut));
            unitSetVelocity(unit, &slowed);
        }
    } else {
        unit->getSurfaceController()->resolveContact(unit, other, 0, &contact.mNormal);
        psCopyVec4(&unit->mLastContact, &push);
        unit->mHitCount++;
    }
}

// Elastic response of `unit` hitting `other` along `direction`: pushes the contact apart, changes velocity and spin.
void cVehicleCollisionResponse::bounceOff(sVector4* direction, cPhysicsObject* unit, cPhysicsObject* other) {
    sMatrix* unitMatrix = objectGetMatrix(unit->getBody());
    sMatrix* otherMatrix = objectGetMatrix(other->getBody());
    if (floatAbs(direction->y) > (floatAbs(direction->x) + floatAbs(direction->z)) / 2.0f) {
        // mostly vertical contact: bounce along the line between the two, mixed with the reversed velocity
        sVector4 between = vec3Sub(unitMatrix->mRow[3], otherMatrix->mRow[3]);
        vec3Normalize(&between);
        vec4Copy(direction, &vectorNegate3(*unit->getVelocity()));
        vec3Normalize(direction);
        vec3AddInPlace(direction, &between);
        if (vec3Dot(direction, &between) < 0.0f) {
            vec4ScaleInPlace(direction, -1.0f);
        }
        vec3Normalize(direction);
        direction->w = 1.0f;
    }
    // the unit's orientation as a matrix, positioned at the unit
    sMatrix orientation;
    __ct__10cMatrix4x4Fv(&orientation);
    sVector4 position;
    vec4CopyByFloats(&position, &unitMatrix->mRow[3]);
    matrixCopy(&orientation, reinterpret_cast<const sMatrix*>(&gIdentityMatrix));
    matrixRotateY(&orientation, unitGetRotationAngles(unit)->y);
    matrixRotateX(&orientation, unitGetRotationAngles(unit)->x);
    matrixRotateZ(&orientation, unitGetRotationAngles(unit)->z);
    vec4Copy(&orientation.mRow[3], &position);
    sVector4 contactPoint;
    __ct__8sVector4Fv(&contactPoint);
    matrixTransformPoint(getBodyOffset(), &orientation, &contactPoint);
    sVector4 relativeVelocity;
    vec4CopyByFloats(&relativeVelocity, unit->getVelocity());
    f32 mass;
    f32 armWeight;
    f32 backoff;
    f32 share;
    f32 impulse;
    if (other->isKindOf(surfaceVehicleGetClassDescriptor()) && (unitGetFlags(other) & 0x80) == 0) {
        f32 otherMass = other->getCollisionMass();
        share = otherMass / (otherMass + getTotalMass());
        vec3SubInPlace(&relativeVelocity, other->getVelocity());
        mass = getTotalMass();
        other->receiveImpulse(&contactPoint, mass, unit->getVec248());
    } else {
        share = 1.0f;
    }
    // impulse strength from the closing speed along the contact direction
    f32 closing = vec3Length(&relativeVelocity);
    if (closing > 0.0f) {
        f32 inverse = 1.0f / closing;
        relativeVelocity.x *= inverse;
        relativeVelocity.y *= inverse;
        relativeVelocity.z *= inverse;
    }
    f32 scaledAbsVec3Dot = 1.75f * floatAbs(vec3Dot(&relativeVelocity, direction));
    impulse = scaledAbsVec3Dot * closing;
    f32 impulseSize = fabsf(impulse);
    f32 impulseSign = 0.0f;
    if (impulseSize) {
        impulseSign = impulse / impulseSize;
    }
    f32 half = 0.5f;                      // read by the spin
    if (impulseSize < 15.0f) {
        impulse = 15.0f * impulseSign;
    }
    if (impulseSize > 5000.0f) {
        impulse = 5000.0f * impulseSign;
    }
    // torque arm: the local offset flattened vertically
    sVector4 arm;
    vec4CopyByFloats(&arm, getBodyOffset());
    if (vec3SquaredLength(&arm)) {
        arm.y *= 0.25f;
        sVector4 negArm = vec4ScaleInto(*(vec3Normalize(&arm)), -1.0f);
        matrixInverseTransformDirection(direction, &orientation, &arm);
        vec3Normalize(&arm);
        armWeight = mathClamp(0.5f * (1.0f - floatAbs(vec3Dot(&negArm, &arm))), 0.0f, 1.0f);
    } else {
        vec4Copy(&arm, direction);
        armWeight = 0.1f;
    }
    sVector4 linear = vec4ScaleInto(vec4ScaleInto(vec4ScaleInto(vec4Scale(*direction, impulse * share), getTotalMass()), 50.0f), 1.0f - armWeight);
    if (impulseSize > 250.0f) {
        impulse = 250.0f * impulseSign;
    }
    sVector4 angular = vec4ScaleInto(vec4ScaleInto(vec4ScaleInto(vec4Scale(arm, impulse * share), getTotalMass()), 25.0f), armWeight);
    sVector4 velocity;
    vec4CopyByFloats(&velocity, unit->getVelocity());
    sVector4 linearDirection;
    if (vec3SquaredLength(&velocity) > 0.0f) {
        vec3Normalize(&velocity);
    }
    vec4CopyByFloats(&linearDirection, &linear);
    if (vec3SquaredLength(&linearDirection) > 0.0f) {
        vec3Normalize(&linearDirection);
    }
    f32 along = vec3Dot(&velocity, &linearDirection);
    f32 speed = vec3Length(unit->getVelocity());
    if (along > 0.7f && speed > 25.0f) {
        vec4Copy(&linear, &gOrigin);
    }
    // spin from the arm and the push
    sVector4 offset;
    vec4CopyByFloats(&offset, getBodyOffset());
    sVector4 spin;
    __ct__8sVector4Fv(&spin);
    spin.x = 0.1f * (half * -(angular.y * offset.z));
    spin.x -= 0.1f * (half * (angular.z * offset.y));
    spin.y = half * (angular.z * offset.x);
    spin.y += half * (angular.x * offset.z);
    spin.z = 0.1f * (half * (angular.y * offset.x));
    spin.z += 0.1f * (half * (angular.x * offset.y));
    sVector4 spinChange = vec3Divide(spin, getMomentOfInertia());
    sVector4 deltaVelocity = vec3Divide(linear, getTotalMass());
    f32 step = gameGetFrameTime();
    unitSetAngularVelocity(unit, &vec3Add(*unitGetAngularVelocity(unit), vec4ScaleInto(spinChange, step)));
    // new velocity; the unit is also nudged back along its old velocity
    sVector4 newVelocity;
    vec4CopyByFloats(&newVelocity, &gOrigin);
    vec4Copy(&newVelocity, unit->getVelocity());
    sVector4 result = vec3Add(*unit->getVelocity(), vec4ScaleInto(deltaVelocity, gameGetFrameTime()));
    result.w = 1.0f;
    backoff = mathClamp(vec3Dot(unit->getVelocity(), &result), -1.0f, 0.0f);
    vec3AddInPlace(&unitMatrix->mRow[3], &vec4ScaleInto(vec4ScaleInto(vec4ScaleInto(newVelocity, backoff), 0.5f), gameGetFrameTime()));
    f32 resultSpeed = vec3Length(&result);
    f32 oldSpeed = vec3Length(unit->getVelocity());
    if (resultSpeed > 4.0f && oldSpeed > 4.0f) {
        if (resultSpeed > oldSpeed) {
            // keep the old speed
            unitSetVelocity(unit, &vec3Divide(vec4ScaleInto(result, oldSpeed), resultSpeed));
            vec3AddInPlace(&unitMatrix->mRow[3], &vec4ScaleInto(vec4ScaleInto(vec4ScaleInto(newVelocity, backoff), 0.5f), gameGetFrameTime()));
        } else {
            unitSetVelocity(unit, &result);
        }
    } else if (resultSpeed > 4.0f) {
        // slow unit: cap the new speed at 5
        unitSetVelocity(unit, &vec3Divide(vec4ScaleInto(result, 5.0f), resultSpeed));
        vec3AddInPlace(&unitMatrix->mRow[3], &vec4ScaleInto(vec4ScaleInto(vec4ScaleInto(newVelocity, backoff), 0.5f), gameGetFrameTime()));
    } else {
        unitSetVelocity(unit, &result);
    }
}

const sVector4* getBodyOffset() {
    return &gContactHitPoint;
}

f32 cPhysicsObject::getCollisionMass() {
    return getPhysicsController()->getParams()->collisionMass;
}
