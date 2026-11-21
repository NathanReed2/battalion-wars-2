// The vehicle wheel
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sPhysWheelAllocSize;

#include "game/physics/physVecHelpers.h"

cPhysWheel::cPhysWheel()
    : mpBody(0), mpWrap(0), mpGauge(0), mRadius(0.0f), mSideAmount(0.0f), mJointId(0), mpOwner(0), mbContact(1) {
    psCopyVec4(&mOffset, &gZeroVector4);
}

cPhysWheel::~cPhysWheel() {
    release();
}

void* cPhysWheel::operator new(u32 size) {
    sPhysWheelAllocSize = size;
    return physicsAlloc(size);
}

void cPhysWheel::operator delete(void* block) {
    physicsFree(block, 0);
}

void cPhysWheel::initFromBounds(int a, sWheelJointBounds* bounds) {
    mJointId = a;
    mRadius = 0.5f * (bounds->mpBox->mMaxY - bounds->mpBox->mMinY);
    psCopyVec4(&mOffset, &bounds->mWheelOffset);
}

int cPhysWheel::build(cEngineHit* world, cEngineBody* other, const sVehiclePhysDesc* desc, f32 x, f32 y, f32 z, int, int, int steering) {
    if (mRadius == 0.0f) {
        return 0;
    }
    mpBody = world->createBody(1);
    if (!mpBody) {
        return 0;
    }
    sVector4 turn(1.0f, 0.0f, 0.0f, 1.57079637f);
    mpBody->setOrientationAxisAngle(&turn);
    mpBody->setSphereMass(desc->mWheelMass * physicsSceneGetEngineHeadY(world->mKind), mRadius);
    if (world->mKind == 1 && desc->mMaterialIndex >= 0) {
        mpWrap = (cWrapChild*)((cAgeiaScene*)world)->createShape(desc->mMaterialIndex, mRadius, 0);
    } else {
        mpWrap = world->createSphereShape(mRadius, 2, 0);
    }
    if (!mpWrap) {
        release();
        return 0;
    }
    mpBody->addShape(mpWrap);
    mpBody->setPosition(x + mOffset.x, 0.5f * desc->mSuspensionTravel + (y + mOffset.y - desc->mWheelYOffset), z + mOffset.z);
    mpGauge = world->createD6Joint(steering);
    if (!mpGauge) {
        release();
        return 0;
    }
    mpGauge->createJoint((sJointEnd*)other, (sJointEnd*)mpBody);   // the bodies are the objects sJointEnd describes
    sVector3 anchor;
    mpBody->getPositionVec3(&anchor);
    mpGauge->setAnchor(&anchor);
    sVector4 axis(1.0f, 0.0f, 0.0f, 0.0f);
    mpGauge->setAxis(&axis);
    mpGauge->setParameter(8, desc->mSuspensionSpring);
    mpGauge->setParameter(9, desc->mSuspensionDamping);
    mpGauge->setParameter(10, desc->mSuspensionTravel);
    mpGauge->setParameter(11, desc->mSuspensionRestitution);
    mpGauge->setParameter(6, 0.0f);
    if (steering) {
        mpGauge->setParameter(3, 3.402823466e+38f);
    }
    return 1;
}

void cPhysWheel::release() {
    if (mpGauge) {
        delete mpGauge;
        mpGauge = 0;
    }
    if (mpWrap) {
        delete mpWrap;
        mpWrap = 0;
    }
    if (mpBody) {
        delete mpBody;
        mpBody = 0;
    }
}

void cPhysWheel::attachRecord(f32 value) {
    mRec.mKind = 5;
    mRec.mSlipRatio = value;
    mRec.mpOwner = this;
    if (mpWrap) {
        mpWrap->setUserData(&mRec);
    }
}

void cPhysWheel::addToSideSum(int which, f32* sumA, f32* sumB) {
    if (mpGauge) {
        f32 amount = mRadius * mpGauge->getRelativeAngularVelocity();
        mSideAmount = amount;
        if (which) {
            *sumB += amount;
        } else {
            *sumA += amount;
        }
    }
}

void cPhysWheel::steerAndDrive(const sTrackCommand* command, int side, int steering, int, f32 length, f32 width) {
    if (!mpGauge) {
        return;
    }
    f32 limit = 0.0f;
    if (steering) {
        f32 tangent = (f32)tan(command->mWheelAngle);
        f32 angle;
        if (tangent != 0.0f) {
            f32 turn = length / tangent;
            if (side == 0) {
                turn += width;
            } else {
                turn -= width;
            }
            limit = unitClamp(std::fabs(width / turn));
            angle = (f32)atan(length / turn);
        } else {
            angle = command->mWheelAngle;
        }
        if (side == 0) {
            angle = angle - 0.1f;
        } else {
            angle += 0.1f;
        }
        mpGauge->setParameter(2, 20.0f * (angle - angleWrapPi(mpGauge->getSteeringAngle())));
    }
    if (hasContact()) {
        if (side) {
            f32 speed = command->mTargetSpeedB / mRadius;
            speed -= limit * speed;
            mpGauge->setParameter(6, speed);
        } else {
            f32 speed = command->mTargetSpeedA / mRadius;
            speed -= limit * speed;
            mpGauge->setParameter(6, speed);
        }
    } else {
        mpGauge->setParameter(7, 0.0f);
    }
}

// the contact flag
inline int cPhysWheel::hasContact() {
    return mbContact;
}

int cPhysWheel::enable() {
    if (mpBody) {
        mpBody->setLinearVelocity(0.0f, 0.0f, 0.0f);
        mpBody->setAngularVelocity(0.0f, 0.0f, 0.0f);
        mpBody->setEnabled(1);
        mpBody->setCollisionEnabled(1);
        mpWrap->setCollisionEnabled(1);
        return 1;
    }
    return 0;
}

void cPhysWheel::disable() {
    if (mpBody) {
        mpBody->setLinearVelocity(0.0f, 0.0f, 0.0f);
        mpBody->setAngularVelocity(0.0f, 0.0f, 0.0f);
        mpBody->setEnabled(0);
        mpBody->setCollisionEnabled(0);
        mpWrap->setCollisionEnabled(0);
    }
}

void cPhysWheel::setMatrix(const cMatrix4x4* matrix) {
    if (mpBody) {
        mpBody->setOrientationMatrix(matrix);
        mpGauge->setChildMatrix(matrix);
    }
}

void cPhysWheel::setVelocity(const sVector4* v) {
    if (mpBody) {
        mpBody->setLinearVelocityVec4(v);
        mpGauge->setChildVelocity(v);
    }
}

void cPhysWheel::setPositionFromMatrixOffset(const cMatrix4x4* matrix, f32 x, f32 y, f32 z) {
    if (mpBody) {
        sVector4 offset;
        offset.x = mOffset.x + x;
        offset.y = mOffset.y + y;
        offset.z = mOffset.z + z;
        sVector4 turned;
        psXformDirWAfterHigh(&turned, &offset, matrix);
        mpBody->setPosition(matrix->m[3][0] + turned.x, matrix->m[3][1] + turned.y, matrix->m[3][2] + turned.z);
        mpGauge->setChildPositionXYZ(matrix->m[3][0] + turned.x, matrix->m[3][1] + turned.y, matrix->m[3][2] + turned.z);
    }
}

void cPhysWheel::setPositionFromMatrix(const cMatrix4x4* matrix) {
    if (mpBody) {
        sVector4 offset;
        offset.x = mOffset.x;
        offset.y = mOffset.y;
        offset.z = mOffset.z;
        sVector4 turned;
        psXformDirWAfterHigh(&turned, &offset, matrix);
        mpBody->setPosition(matrix->m[3][0] + turned.x, matrix->m[3][1] + turned.y, matrix->m[3][2] + turned.z);
        mpGauge->setChildPositionXYZ(matrix->m[3][0] + turned.x, matrix->m[3][1] + turned.y, matrix->m[3][2] + turned.z);
    }
}

void cPhysWheel::drawShape(const u8* arg) {
    if (mpWrap) {
        f32 pose[16];
        mpWrap->getTransform(pose);
        physCallDrawHook(pose, mRadius, arg);
    }
}

void cPhysWheel::setOwner(cPhysHandle* value) {
    mpOwner = value;
    mpBody->setUserData((int)value);
}

int cPhysWheel::writeMatrixForId(void*, const sMatrix* parent, u32 id, sMatrix* out, int) const {
    if (id == mJointId && mpBody) {
        sMatrix pose;
        mpBody->getPose(reinterpret_cast<sPose*>(&pose));
        sMatrix world;
        matrixMultiply(&world, &pose, parent);
        psCopyMtx44(out, &world);
        return 1;
    }
    psCopyMtx44(out, &gIdentityMatrix);
    return 0;
}

// passes the argument to the body and the gauge body as their solver iteration count
void cPhysWheel::forwardToBodies(int arg) {
    if (mpBody) {
        mpBody->setSolverIterationCount(arg);
        cEngineBody2* other = (cEngineBody2*)mpGauge->getChild();
        if (other) {
            other->setSolverIterationCount(arg);
        }
    }
}

sVector4* cPhysWheel::getOffset() {
    return &mOffset;
}

cEngineBody* cPhysWheel::getBodyById(u32 value) {
    if (mJointId == value) {
        return mpBody;
    }
    return 0;
}

int cPhysWheel::hasId(u32 value) {
    return mJointId == value;
}

// the side amount
f32 cPhysWheel::getSideAmount() {
    return mSideAmount;
}
