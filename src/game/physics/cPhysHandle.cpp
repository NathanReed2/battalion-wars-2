// The physics handle base
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

#include "game/physics/physVecHelpers.h"

inline void initContact(sHandleContact& c) {
    c.mpOther = 0;
    c.mNormal.x = gOrigin.x;
    c.mNormal.y = gOrigin.y;
    c.mNormal.z = gOrigin.z;
    c.mNormal.w = gOrigin.w;
    c.mType = 0;
}

inline void initContacts(sHandleContact* first, sHandleContact* last) {
    do {
        initContact(*first);
        ++first;
    } while (first < last);
}

// four floats from a by-value vector
static inline void assign4(f32& x, f32& y, f32& z, f32& w, const sVector4& v) {
    x = v.x;
    y = v.y;
    z = v.z;
    w = v.w;
}

// the contacts reset from element 0
cPhysHandle::cPhysHandle() : mVelocityBlend(0.0f) {
    mEnabled = 0;
    mValid = 0;
    mbContainersRead = 0;
    mMass = 0.5f;
    mPosition.x = gOrigin.x;
    mPosition.y = gOrigin.y;
    mPosition.z = gOrigin.z;
    mPosition.w = gOrigin.w;
    assign4(mSizeX, mSizeY, mSizeZ, mSizeW, sVector4(1.0f, 1.0f, 1.0f, 1.0f));
    mMaxAngularVelocity = 5.0f;
    mLinearDamping = 0.5f;
    mAngularDamping = 0.5f;
    mBodyPosition.x = gOrigin.x;
    mBodyPosition.y = gOrigin.y;
    mBodyPosition.z = gOrigin.z;
    mBodyPosition.w = gOrigin.w;
    mLinearVelocity.x = gOrigin.x;
    mLinearVelocity.y = gOrigin.y;
    mLinearVelocity.z = gOrigin.z;
    mLinearVelocity.w = gOrigin.w;
    mRotationAngles.x = gOrigin.x;
    mRotationAngles.y = gOrigin.y;
    mRotationAngles.z = gOrigin.z;
    mRotationAngles.w = gOrigin.w;
    mAngularVelocity.x = gOrigin.x;
    mAngularVelocity.y = gOrigin.y;
    mAngularVelocity.z = gOrigin.z;
    mAngularVelocity.w = gOrigin.w;
    mpSet = 0;
    assign4(mExtents.x, mExtents.y, mExtents.z, mExtentScale, sVector4(1.0f, 1.0f, 1.0f, 1.0f));
    mbTerrainContact = 0;
    mbObjectContact = 0;
    mContactCount = 0;
    initContacts(mContacts, mContacts + 4);
    mPushScale = 1.0f;
    mPushResistance = 1.0f;
    mForceScale = 1.0f;
    mLateralDamping = 0.0f;
    mpStepper = 0;
    mCollisionGroup = 0;
    mbCacheHeightCells = 0;
    sVector3 origin = {0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 8; i++) {
        mParts[0].mSize[i].x = origin.x;
        mParts[0].mSize[i].y = origin.y;
        mParts[0].mSize[i].z = origin.z;
        mParts[0].mPosition[i].x = origin.x;
        mParts[0].mPosition[i].y = origin.y;
        mParts[0].mPosition[i].z = origin.z;
        mParts[1].mSize[i].x = origin.x;
        mParts[1].mSize[i].y = origin.y;
        mParts[1].mSize[i].z = origin.z;
        mParts[1].mPosition[i].x = origin.x;
        mParts[1].mPosition[i].y = origin.y;
        mParts[1].mPosition[i].z = origin.z;
        mParts[2].mSize[i].x = origin.x;
        mParts[2].mSize[i].y = origin.y;
        mParts[2].mSize[i].z = origin.z;
        mParts[2].mPosition[i].x = origin.x;
        mParts[2].mPosition[i].y = origin.y;
        mParts[2].mPosition[i].z = origin.z;
    }
}

extern "C" void physHandleReleaseContainers(cPhysHandle* self) {
    if (self->mpSet->mpMotorB) {
        delete self->mpSet->mpMotorB;
        self->mpSet->mpMotorB = 0;
    }
    if (self->mpSet->mpMotorC) {
        delete self->mpSet->mpMotorC;
        self->mpSet->mpMotorC = 0;
    }
    self->mpSet->mB.releaseAll();
    self->mpSet->mC.releaseAll();
    self->mpSet->mA.releaseAll();
    self->mValid = 0;
    self->mbContainersRead = 0;
}

extern "C" void physDriveMotorB(cPhysHandle* handle, f32 rate) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (self->mpSet->mB.mpBody) {
        self->mpSet->mpMotorB->setParameter(2, rate);
        self->mpSet->mpMotorB->setParameter(3, 3.402823466e+38f);
        self->mpSet->mpMotorB->enableMotor(1);
    }
}

extern "C" void physDriveMotorC(cPhysHandle* handle, f32 rate) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (self->mpSet->mC.mpBody) {
        self->mpSet->mpMotorC->setParameter(2, rate);
        self->mpSet->mpMotorC->setParameter(3, 3.402823466e+38f);
        self->mpSet->mpMotorC->enableMotor(1);
    }
}

extern "C" void physHandleResetRotation(cPhysHandle* handle) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (self->mValid) {
        f32 pose[16];
        psCopyMtx44(pose, gIdentityMatrix.m);
        sVector4 position;
        self->mpSet->mA.mpBody->getPositionVec4(&position);
        psCopyVec4(&pose[12], &position);
        self->setPoseFromMatrix((const cMatrix4x4*)pose, 0.0f, 0.0f);
    }
}

// the value of body C, 0 when invalid
extern "C" f32 physHandleGetBodyCPitch(cPhysHandle* handle) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (self->mValid) {
        return self->mpSet->mC.mpBody->getPitch();
    }
    return 0.0f;
}

// the elevation: motor C's value, 0 without it
extern "C" f32 physGetMotorCValue(cPhysHandle* handle) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (!self->mValid) {
        return 0.0f;
    }
    if (self->mpSet->mCountC) {
        return self->mpSet->mpMotorC->getAngle();
    }
    return 0.0f;
}

extern "C" f32 physGetMotorBValue(cPhysHandle* self) {
    if (!self->mValid) {
        return 0.0f;
    }
    if (self->mpSet->mCountB) {
        return self->mpSet->mpMotorB->getAngle();
    }
    return 0.0f;
}

// the pose of body B (0 without it)
extern "C" sPose* physGetBodyBPose(const cPhysHandle* handle, sPose* out) {
    const cPhysHandle* self = (const cPhysHandle*)handle;
    if (!self->mValid) {
        return 0;
    }
    if (!self->mpSet->mCountB) {
        return 0;
    }
    self->mpSet->mB.mpBody->getPose(out);
    return out;
}

extern "C" sPose* physCopyBodyCPose(const cPhysHandle* self, sPose* out) {
    if (!self->mValid) {
        return 0;
    }
    if (!self->mpSet->mCountC) {
        return 0;
    }
    self->mpSet->mC.mpBody->getPose(out);
    return out;
}

extern "C" sMatrix* physicsHandleGetPoseMatrix(const cPhysHandle* handle, sMatrix* out) {
    const cPhysHandle* self = (const cPhysHandle*)handle;
    if (self->mValid) {
        f32* m = (f32*)out;
        self->mpSet->mA.mpBody->getPose((sPose*)out);
        sVector4 offset;
        offset.x = -self->mPosition.x;
        offset.y = -self->mPosition.y;
        offset.z = -self->mPosition.z;
        sVector4 turned;
        psXformDirWAfterHigh(&turned, &offset, m);
        psAddVec3(m + 12, m + 12, &turned);
    } else {
        psCopyMtx44(out, &gIdentityMatrix);
    }
    return out;
}

// the actor's rotation angles (pitch, yaw, roll, 1) from the pose of body A; 0 when invalid
extern "C" const sVector4* physHandleGetRotationAngles(cPhysHandle* handle) {
    f32 z;
    cPhysHandle* self = (cPhysHandle*)handle;
    if (!self->mValid) {
        return 0;
    }
    f32 m[16];
    self->mpSet->mA.mpBody->getPose((sPose*)m);
    f32 forward = m[10];
    self->mRotationAngles.y = (f32)atan2(m[8], forward);
    self->mRotationAngles.x = -(f32)asin(m[9]);
    f32 s;
    f32 c;
    f32 yaw = -self->mRotationAngles.y;
    s = (f32)sin(yaw);
    c = (f32)cos(yaw);
    f32 x = m[4];
    z = m[6];
    m[6] = c * z - s * x;
    m[4] = s * z + c * x;
    yaw = -self->mRotationAngles.y;
    s = (f32)sin(yaw);
    c = (f32)cos(yaw);
    x = m[0];
    z = m[2];
    m[2] = c * z - s * x;
    m[0] = s * z + c * x;
    self->mRotationAngles.z = -(f32)atan2(m[4], m[0]);
    self->mRotationAngles.w = 1.0f;
    return &self->mRotationAngles;
}

void cPhysHandle::setVelocity(const sVector4* v) {
    psCopyVec4(&mLinearVelocity, v);
    mpSet->mA.mpBody->setLinearVelocityVec4(v);
    if (mpSet->mCountB) {
        mpSet->mB.mpBody->setLinearVelocityVec4(v);
    }
    if (mpSet->mCountC) {
        mpSet->mC.mpBody->setLinearVelocityVec4(v);
    }
}

extern "C" const sVector4* physHandleGetVelocity(cPhysHandle* handle) {
    cVehiclePhysHandle* self = (cVehiclePhysHandle*)handle;
    if (!self->mValid) {
        return 0;
    }
    if (!self->isPlain() && self->mbAtRest) {
        return &gOrigin;
    }
    return &self->mLinearVelocity;
}

extern "C" sVector4* physGetTrackerVelocity(cPhysHandle* self) {
    if (self->mValid) {
        return &self->mTracker.mVecB;
    }
    return 0;
}

void cPhysHandle::doNothing(int) {
}

extern "C" void physCacheHeightCellsAroundBody(cPhysHandle* self, cWorld* world, u32 stamp) {
    if (self->mValid) {
        sVector3 p;
        self->mpSet->mA.mpBody->getPositionVec3(&p);
        f32 box[6];
        box[0] = p.x - 5.0f;
        box[1] = 5.0f + p.x;
        box[2] = p.y - 5.0f;
        box[3] = 5.0f + p.y;
        box[4] = p.z - 5.0f;
        box[5] = 5.0f + p.z;
        if (box[0] > -2048.0f && box[1] < 2048.0f && box[4] > -2048.0f && box[5] < 2048.0f) {
            heightGridPoolEnsureCells((sHeightTilePool*)self->mpHeightTilePool, box, world, stamp);
        }
    }
}

extern "C" void physKeepContact(cPhysHandle* self, cPhysHandle* other, sVector4* normal, int type) {
    if ((u32)self->mContactCount < 4) {
        self->mContacts[self->mContactCount].mpOther = other;
        psCopyVec4(&self->mContacts[self->mContactCount].mNormal, normal);
        self->mContacts[self->mContactCount].mType = type;
        self->mContactCount++;
        return;
    }
    int best = type;
    int index = 4;
    if (self->mContacts[0].mType < best) {
        best = self->mContacts[0].mType;
        index = 0;
    }
    if (self->mContacts[1].mType < best) {
        best = self->mContacts[1].mType;
        index = 1;
    }
    if (self->mContacts[2].mType < best) {
        best = self->mContacts[2].mType;
        index = 2;
    }
    if (self->mContacts[3].mType < best) {
        index = 3;
    }
    if (index < 4) {
        self->mContacts[index].mpOther = other;
        psCopyVec4(&self->mContacts[index].mNormal, normal);
        self->mContacts[index].mType = type;
    }
}

// the chassis pose as a matrix (the identity when invalid)
extern "C" sPose* physGetBodyAPoseOrIdentity(const cPhysHandle* handle, sPose* out) {
    const cPhysHandle* self = (const cPhysHandle*)handle;
    if (self->mValid) {
        self->mpSet->mA.mpBody->getPose(out);
    } else {
        psCopyMtx44(out, &gIdentityMatrix);
    }
    return out;
}

extern "C" f32 physGetBodyAYaw(cPhysHandle* handle) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (self->mValid) {
        return self->mpSet->mA.mpBody->getYaw();
    }
    return 0.0f;
}

extern "C" void physPassVectorToBodyA(cPhysHandle* self, const sVector4* v) {
    psCopyVec4(&self->mAngularVelocity, v);
    self->mpSet->mA.mpBody->setAngularVelocityVec4(&self->mAngularVelocity);
}

// body A's force, kept in the handle
extern "C" sVector4* physGetBodyAForce(cPhysHandle* self) {
    self->mpSet->mA.mpBody->getForce(&self->mBodyForce);
    return &self->mBodyForce;
}

extern "C" void physSetBodyAForce(cPhysHandle* self) {
    self->mpSet->mA.mpBody->setForce();
}

// body A's torque, kept in the handle
extern "C" sVector4* physGetBodyATorque(cPhysHandle* self) {
    self->mpSet->mA.mpBody->getTorque(&self->mBodyTorque);
    return &self->mBodyTorque;
}

// passes the torque to body A
extern "C" void physSetBodyATorque(cPhysHandle* self, const sVector3* v) {
    self->mpSet->mA.mpBody->setTorque(v->x, v->y, v->z);
}

// scales the vector by the engine's push scale and adds it to body A as a local torque
void cPhysHandle::applyLocalTorque(sVector4* v) {
    f32 scale = physGetMassScale(this);
    psScaleVec4InPlace(v, scale);
    mpSet->mA.mpBody->addLocalTorque(v->x, v->y, v->z);
}

// as above, as a world torque
void cPhysHandle::applyTorque(sVector4* v) {
    f32 scale = physGetMassScale(this);
    psScaleVec4InPlace(v, scale);
    mpSet->mA.mpBody->addTorque(v->x, v->y, v->z);
}

void cPhysHandle::applyFireImpulse(f32 value) {
    f32 scale = physGetMassScale(this);
    f32 pose[16];
    f32 amount = value * (scale / 0.001f);
    if (mpSet->mC.mpBody) {
        physCopyBodyCPose(this, (sPose*)pose);
    } else {
        physGetBodyBPose(this, (sPose*)pose);
    }
    cEngineBody* body = mpSet->mB.mpBody;
    if (body) {
        f32 n = -amount;
        body->addForce(n * pose[8], n * pose[9], n * pose[10]);
    } else {
        f32 n = -amount;
        mpSet->mC.mpBody->addForce(n * pose[8], n * pose[9], n * pose[10]);
    }
}

// adds the vector scaled by the value and the handle's force scale to body A
void cPhysHandle::applyForce(const sVector4* v, f32 value) {
    f32 scale = value * mForceScale;
    mpSet->mA.mpBody->addForce(v->x * scale, v->y * scale, v->z * scale);
}

void cPhysHandle::applyForceAtPoint(const sVector4* position, const sVector4* direction, f32 value) {
    f32 amount = value * mForceScale * (physGetMassScale(this) / 0.001f);
    mpSet->mA.mpBody->addForceAtPos(direction->x * amount, direction->y * amount, direction->z * amount, position->x, position->y, position->z);
}

// the engine of the handle (2 without a record)
extern "C" int physHandleGetRecordKind(cPhysHandle* handle) {
    cPhysHandle* self = (cPhysHandle*)handle;
    if (self->mpStepper) {
        return self->mpStepper->mKind;
    }
    return 2;
}

extern "C" f32 physGetMassScale(cPhysHandle* self) {
    return physicsSceneGetEngineHeadY(self->mpStepper->mKind);
}
