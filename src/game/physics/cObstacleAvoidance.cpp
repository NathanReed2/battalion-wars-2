// The obstacle nudge of an air vehicle's physics controller (cObstacleAvoidance) and the world query callback that feeds it.
#include "game/cObstacleAvoidance.h"
#include "game/cPhysicsObject.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cSceneryCluster.h"
#include "game/cAirVehicle.h"
#include "game/cWorld.h"
#include "game/cUnit.h"
#include "game/cWorldObject.h"
#include "game/cMovingUnit.h"
#include "game/cClassDescriptor.h"
#include "game/collision_tests.h"
#include "game/net/cGame.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/physics_calls.h"
#include "game/net/relation_calls.h"
#include "game/cMatrix4x4.h"
#include "game/vec_inlines.h"
#include "game/vec_ops.h"
#include "game/cPickup.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cImpactTableBase.h"

// sets v's length (xyz)
static inline void setLengthAssigned(sVector4& v, f32 length) {
    f32 wanted = length;
    f32 lengthSq = v.z * v.z + psLengthSqXy(&v);
    if (lengthSq > 1e-7f) {
        f32 three, half, square, estimate;
        estimate = rsqrtEstimate(lengthSq);
        half = 0.5f;
        three = 3.0f;
        square = estimate * estimate;
        f32 correction = three - square * lengthSq;
        estimate = correction * (estimate * half);
        f32 inverse = estimate >= 0.0f ? estimate : lengthSq;
        f32 scale = wanted * inverse;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

extern s32 gNoObject[2];

// One push vector, 8-aligned.
struct sPush {
    sVector4 mVector;
} __attribute__((aligned(8)));

// The pushes the sphere query finds, 15 at most.
struct sNearbyPushList {
  u32 mCount;
  sPush mPush[15];
    u8 mVertical;           // a push had a vertical part
};
static sNearbyPushList sNearbyPushes;

cObstacleAvoidance::cObstacleAvoidance() : mNudge(gOrigin) {}

// Scales xyz to length 1 (to 0 when shorter than 1e-6); w is kept.
static inline void normalize(sVector4& v) {
    f32 length = vecLength(&v);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// v seen from the frame of a matrix
static inline void toFrameOf(sVector4* out, const sVector4& v, const sMatrix& frame) {
    sMatrix inverse;
    invertRigid(inverse.mRow, frame.mRow);
    psXformDirWAfterHigh(out, &v, &inverse);
}

// the first two floats compared as one 64-bit word, the third as a float
static inline bool differs(const sVector4& a, const sVector4& b) {
    if (*reinterpret_cast<const s64*>(&a.x) == *reinterpret_cast<const s64*>(&b.x) && a.z == b.z) {
        return false;
    }
    return true;
}

// v moved by d, xyz
static inline void addTo(sVector4& v, const sVector4& d) {
    psAddVec3(&v, &v, &d);
}

// v scaled by s
static inline void scaleBy(sVector4& v, f32 s) {
    psScaleVec4(&v, &v, s);
}

// the push of everything within reach of the unit's sphere (nearbyCallback collects it), carried by the unit,
// turned into the unit's frame
int cObstacleAvoidance::avoidObstacles(cPhysicsObject* unit) {
    sNearbyPushes.mCount = 0;
    sNearbyPushes.mVertical = 0;
    sVector4 sphere;
    psCopyVec4Pairs(sphere, &unit->mpShape->mSphere);
    sphere.w += 5.0f;
    worldQuerySphere(gWorld, &sphere, unit->getTouchShapeMask(), nearbyCallback, unit, 3);
    if (sNearbyPushes.mCount != 0) {
        sVector4 sum = gOrigin;
        sVector4 copy;
        for (u32 i = 0; i < sNearbyPushes.mCount; i++) {
            psAddVec3(&sum, &sum, &sNearbyPushes.mPush[i].mVector);
        }
        f32 length = vecLength(&sum);
        if (length > 50.0f) {
            psScaleVec4(&sum, &sum, 50.0f / length);
        }
        sVector4 push = psScale4(sum, 0.05f);
        sTransform* placement = unit->getBody();
        psAddVec3(&placement->mMatrix.mRow[3], &placement->mMatrix.mRow[3], &push);
        toFrameOf(&sum, sum, unit->getBody()->mMatrix);
        sVector4 delta = psSub3(sum, mNudge);
        psCopyVec4(&copy, &delta);
        addTo(mNudge, delta);
        mNudge.w = 0.0f;
    } else if (differs(mNudge, gOrigin)) {
        scaleBy(mNudge, 0.65f);
        if (psLengthSq3(&mNudge) < 1.0f) {
            psCopyVec4(&mNudge, &gOrigin);
        }
    }
    sVector4 moved = psAdd3(unit->mLocalVelocity, mNudge);
    psCopyVec4(&unit->mLocalVelocity, &moved);
    return sNearbyPushes.mVertical;
}

extern "C" sAirVehicleImpactBase* physicsObjectGetBase(cPhysicsObject* unit) {
    return reinterpret_cast<sAirVehicleImpactBase*>(reinterpret_cast<cAirVehicle*>(unit)->mBase);
}

// the unit runs into another object: what it pushes against, the damage both take
void hitObstacle(cPhysicsObject* unit, cPhysicsObject* other) {
    cPhysicsObject* unitOther = 0;
    if (other->isKindOf(&cUnit::sClass)) {
        unitOther = other;
    }
    if (unitOther && (unitOther->mFlag2E8 & 1)) {
        return;
    }
    sCollisionShape* shape = other->mpShape;
    if (!shape || !shape->mSolid) {
        return;
    }
    sContact contact;
    contact.mHit = 1;
    if (!collisionShapeVsShape(unit->mpShape, &contact, other->mpShape, 0)) {
        return;
    }
    normalize(contact.mNormal);
    sVector4 velocity = *unit->getVelocity();
    if (psLengthSq3(&velocity) < 4.0f) {
        setLengthAssigned(velocity, 2.0f);
    }
    f32 closing = -psDot3(&contact.mNormal, &velocity);
    if (closing > 0.0f) {
        sVector4 push = psScale4(psScale4(contact.mNormal, closing), 0.97f);
        if (psLengthSq3(&push) < 4.0f) {
            setLengthAssigned(push, 2.0f);
        }
        if (__fabsf(push.y) > 0.01f) {
            sNearbyPushes.mVertical = 1;
        }
        psCopyVec4(&sNearbyPushes.mPush[sNearbyPushes.mCount++].mVector, &push);
        bool unitHasDriver = unit->mpDriver != 0;
        int inState2Or3 = 1;
        if (unit->getGroupType() != 2 && unit->getGroupType() != 3) {
            inState2Or3 = 0;
        }
        bool allied = false;
        bool otherIsAir = false;
        if (unitOther) {
            if (unitOther->isKindOf(&cAirVehicle::sClass)) {
                otherIsAir = true;
            }
        }
        if (otherIsAir) {
            if (unitOwnersAreAllied(reinterpret_cast<cNetObject*>(unitOther), reinterpret_cast<cNetObject*>(unit))) {
                allied = true;
            }
        }
        if (other->isKindOf(&cDestroyableObject::sClass)) {
            void* effects = static_cast<cDestroyableObject*>(static_cast<cEntity*>(other))->mpShape->mHardCollisionImpactTable;
            if (effects) {
                s8 kind = unit->getMaterial()->getSurface();
                sMatrix matrix = reinterpret_cast<const sMatrix&>(gIdentityMatrix);   // identity
                psCopyVec4(&matrix.mRow[3], &contact.mPoint);
                cObjectId id;
                id.mValue = gNoObject[0];
                impactPlayAtMatrix(effects, kind, &matrix, reinterpret_cast<cOrderUnit*>(unit), id, 0, 1.0f);
            }
            if (unitHasDriver) {
                if (other->isCrushableBy(unit) && !other->mDestroyed) {
                    other->applyImpactDamage(unit, 7, 0x7D00, 0, 1.0f);
                    return;
                }
            }
        }
        if (allied) {
            return;
        }
        if (unitHasDriver || !inState2Or3) {
            sAirVehicleImpactBase* unitBase = reinterpret_cast<sAirVehicleImpactBase*>(reinterpret_cast<cAirVehicle*>(unit)->mBase);
            f32 divisor = unitBase->mRammingResistance;
            unit->takeDamage(unit, 7, (int)(closing * unitBase->mObjectCollisionDamageRate / divisor), 0, 1.0f);
        }
    }
}

// called by the world for every shape the unit's enlarged sphere touches; false stops the query
bool nearbyCallback(sVector4* hitSphere, void* user) {
    cPhysicsObject* other = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(hitSphere) - offsetof(sCollisionShape, mSphere))->mpOwner;
    cPhysicsObject* unit = static_cast<cPhysicsObject*>(user);
    if (other->isKindOf(&cWorldObject::sClass)) {
        if (other->isKindOf(&cPickup::sClass) && (!gGame.mIsNetworkGame || !unit->mFlagBC)) {
            cObjectInReachMessage message(reinterpret_cast<cMovingUnit*>(other));
            message.dispatch(unit->mNetChannel);
            return true;
        }
        if (unit == other || sNearbyPushes.mCount >= 15) {
            return true;
        }
        if (other->isKindOf(&cSceneryCluster::sClass)) {
            airUnitTouchSceneryCluster(unit, hitSphere);
        } else {
            hitObstacle(unit, other);
        }
    }
    return sNearbyPushes.mCount != 15;
}
