// The plain physics handle
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

const sFloatConstant kPlainBodyMinSideVelocity = {-0.01f, 0.0f};   // the body's lowest x / z velocity

#include "game/physics/physVecHelpers.h"

cPlainPhysHandle::cPlainPhysHandle() {
    mpSet = &mSet;
}

// no destructor slot: release() through the vtable, then the set's and the base's inline destructors
cPlainPhysHandle::~cPlainPhysHandle() {
    release();
}

// operator delete of the body class
void cPlainPhysHandle::operator delete(void* object) {
    physicsFree(object, 0);
}

extern "C" u32 physHandleSetUp(cPlainPhysHandle* self, void* owner, const sPhysDesc* desc, cEngineHit* world, int param, f32 x, f32 y, f32 z) {   // param: not read
    f32 px = x;
    f32 py = y;
    f32 pz = z;
    self->mpStepper = world;
    self->mpHeightTilePool = owner;
    if (!self->mbContainersRead) {
        return 0;
    }
    if (self->mValid) {
        return 1;
    }
    self->mValid = 1;
    self->mMass = (desc->mMass[0] + desc->mMass[1] + desc->mMass[2]) * physGetMassScale(self);
    psCopyVec4(&self->mPosition, &desc->mPosition);
    psCopyVec4(&self->mSizeX, &desc->mSize);
    self->mMaxAngularVelocity = desc->mFriction;
    if (!physBuildContainersFromDesc(self, px, py, pz, world, desc)) {
        self->release();
        self->mValid = 0;
        return 0;
    }
    self->mTeam = desc->mTeam;
    self->disable();
    bodyTrackerSetBody(&self->mTracker, self->mpSet->mA.mpBody);
    self->mRecs[0].mKind = 4;
    self->mRecs[1].mpOwner = self;
    self->mRecs[0].mpOwner = self;
    self->mpSet->mA.broadcast(self->mRecs);
    if (self->mpSet->mCountB) {
        self->mpSet->mB.broadcast(self->mRecs);
    }
    if (self->mpSet->mCountC) {
        self->mpSet->mC.broadcast(self->mRecs);
    }
    self->mBuoyancy = desc->mGroundFriction;
    self->mCollisionGroup = desc->mRevision;
    return 1;
}

// the body's position from a by-value vector
static inline void setBodyPosition(cEngineBody* body, const sVector4& position) {
    body->setPositionVec4((const sVector3*)&position);
}

// the inertia of container A, the bodies and the motors that join B to A and C to B (or A)
extern "C" int physBuildContainersFromDesc(cPhysHandle* self, f32 x, f32 y, f32 z, cEngineHit* world, const sPhysDesc* desc) {
    if (!self->mValid) {
        return 1;
    }
    f32 matrix[16];
    sVector4 offset(x, y, z, 1.0f);
    sVector3 size;
    psSetIdentity44OneZero(matrix);
    self->mpSet->mA.setCount(self->mpSet->mCountA);

    // centre of container A, weighted by the volumes of its boxes
    sVector3 inertia = {0, 0, 0};
    sVector3 delta = {0, 0, 0};
    sVector3 centre = {0, 0, 0};
    f32 totalVolume = 0.0f;
    for (int i = 0; i < self->mpSet->mCountA; i++) {
        f32 volume = self->mParts[0].mSize[i].z * (self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].y);
        totalVolume += volume;
        addTo(centre, scaled(self->mParts[0].mPosition[i], volume));
    }
    f32 scale = physGetMassScale(self);
    f32 density = desc->mMass[0] * scale / totalVolume;
    f32 inverse = 1.0f / totalVolume;
    centre.x = centre.x * inverse;
    centre.y = centre.y * inverse;
    centre.z = centre.z * inverse;
    // inertia of the boxes about the centre (box formula and parallel axis)
    for (int i = 0; i < self->mpSet->mCountA; i++) {
        f32 mass = density * (self->mParts[0].mSize[i].z * (self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].y));
        assign3(delta, sub3(self->mParts[0].mPosition[i], centre));
        inertia.x += mass * (self->mParts[0].mSize[i].y * self->mParts[0].mSize[i].y + self->mParts[0].mSize[i].z * self->mParts[0].mSize[i].z) / 12.0f;
        inertia.y += mass * (self->mParts[0].mSize[i].z * self->mParts[0].mSize[i].z + self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].x) / 12.0f;
        inertia.z += mass * (self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].x + self->mParts[0].mSize[i].y * self->mParts[0].mSize[i].y) / 12.0f;
        inertia.x += mass * (delta.y * delta.y + delta.z * delta.z);
        inertia.y += mass * (delta.z * delta.z + delta.x * delta.x);
        inertia.z += mass * (delta.x * delta.x + delta.y * delta.y);
    }
    scaleBy(inertia, 12.0f / (desc->mMass[0] * physGetMassScale(self)));
    self->mExtents.x = psSqrtNewton(halved(inertia.y + inertia.z - inertia.x));
    self->mExtents.y = psSqrtNewton(halved(inertia.z + inertia.x - inertia.y));
    self->mExtents.z = psSqrtNewton(halved(inertia.x + inertia.y - inertia.z));

    if (desc->mUseExtents) {
        size = self->mExtents;
    } else {
        size.x = self->mSizeX;
        size.y = self->mSizeY;
        size.z = self->mSizeZ;
    }
    if (desc->mForceScale > 0.0f) {
        self->mForceScale = desc->mForceScale;
    } else {
        self->mForceScale = 0.25f * (self->mSizeY * (self->mSizeX + self->mSizeZ));
    }

    // container A
    for (int i = 0; i < self->mpSet->mCountA; i++) {
        f32 value;
        if (i == 0) {
            value = desc->mMass[0] * physGetMassScale(self);
        } else {
            value = 1e-5f;
        }
        setTranslation(matrix, sVector4(self->mParts[0].mPosition[i].x, self->mParts[0].mPosition[i].y, self->mParts[0].mPosition[i].z, 1.0f));
        self->mpSet->mA.setEntry(i, 0, &self->mParts[0].mSize[i], matrix, value);
    }
    sVector3 descPosition = {desc->mPosition.x, desc->mPosition.y, desc->mPosition.z};
    if (!physContainerBuildEngineObjects(&self->mpSet->mA, world, &size, &descPosition, 0)) {
        return 0;
    }
    cEngineBody* bodyA = self->mpSet->mA.mpBody;
    bodyA->setUserData((int)self);
    setBodyPosition(bodyA, psAdd3(offset, desc->mPosition));
    bodyA->setSolverIterationCount(desc->mSolverIterationCount);
    self->mBodyPosition.x = x + desc->mPosition.x;
    self->mBodyPosition.y = y + desc->mPosition.y;
    self->mBodyPosition.z = z + desc->mPosition.z;
    self->mBodyPosition.w = 1.0f;
    psSetIdentity44OneZero(self->mMatrix);

    // container B, joined to A
    self->mpSet->mB.setCount(self->mpSet->mCountB);
    if (self->mpSet->mCountB) {
        for (int i = 0; i < self->mpSet->mCountB; i++) {
            sVector3 relative = sub3(self->mParts[1].mPosition[i], self->mParts[1].mPosition[0]);
            f32 value;
            if (i == 0) {
                value = desc->mMass[1] * physGetMassScale(self);
            } else {
                value = 1e-5f;
            }
            setTranslation(matrix, sVector4(relative.x, relative.y, relative.z, 1.0f));
            self->mpSet->mB.setEntry(i, 0, &self->mParts[1].mSize[i], matrix, value);
        }
        if (!physContainerBuildEngineObjects(&self->mpSet->mB, world, 0, 0, 0)) {
            return 0;
        }
        self->mpSet->mB.mpBody->setPosition(x + self->mParts[1].mPosition[0].x, y + self->mParts[1].mPosition[0].y, z + self->mParts[1].mPosition[0].z);
        self->mpSet->mB.forwardToBody(desc->mSolverIterationCount);
        self->mpSet->mpMotorB = world->createRevoluteJoint();
        if (!self->mpSet->mpMotorB) {
            return 0;
        }
        self->mpSet->mpMotorB->createJoint(bodyA, self->mpSet->mB.mpBody);
        sVector3 anchor = self->mpSet->mB.mpBody->getPosition();
        sVector3 axis;
        set3(axis, 0.0f, 1.0f, 0.0f);
        self->mpSet->mpMotorB->setAnchor(&anchor);
        self->mpSet->mpMotorB->setAxis(&axis);
        self->mpSet->mB.mpBody->setUserData((int)self);
    }

    // container C, joined to B (or to A without B)
    self->mpSet->mC.setCount(self->mpSet->mCountC);
    if (self->mpSet->mCountC) {
        for (int i = 0; i < self->mpSet->mCountC; i++) {
            sVector3 relative = sub3(self->mParts[2].mPosition[i], self->mParts[2].mPosition[0]);
            f32 value;
            if (i == 0) {
                value = desc->mMass[2] * physGetMassScale(self);
            } else {
                value = 1e-5f;
            }
            setTranslation(matrix, sVector4(relative.x, relative.y, relative.z, 1.0f));
            self->mpSet->mC.setEntry(i, 0, &self->mParts[2].mSize[i], matrix, value);
        }
        if (!physContainerBuildEngineObjects(&self->mpSet->mC, world, 0, 0, 0)) {
            return 0;
        }
        self->mpSet->mC.mpBody->setPosition(x + self->mParts[2].mPosition[0].x, y + self->mParts[2].mPosition[0].y, z + self->mParts[2].mPosition[0].z);
        self->mpSet->mC.forwardToBody(desc->mSolverIterationCount);
        self->mpSet->mpMotorC = world->createRevoluteJoint();
        if (!self->mpSet->mpMotorC) {
            return 0;
        }
        if (self->mpSet->mCountB) {
            self->mpSet->mpMotorC->createJoint(self->mpSet->mB.mpBody, self->mpSet->mC.mpBody);
            sVector3 anchor = self->mpSet->mB.mpBody->getPosition();
            self->mpSet->mpMotorC->setAnchor(&anchor);
        } else {
            self->mpSet->mpMotorC->createJoint(bodyA, self->mpSet->mC.mpBody);
            sVector3 anchor;
            anchor.x = self->mParts[2].mPosition[0].x;
            anchor.y = self->mParts[2].mPosition[0].y;
            anchor.z = self->mParts[2].mPosition[0].z;
            self->mpSet->mpMotorC->setAnchor(&anchor);
        }
        sVector3 axis;
        set3(axis, 1.0f, 0.0f, 0.0f);
        self->mpSet->mpMotorC->setAxis(&axis);
        self->mpSet->mC.mpBody->setUserData((int)self);
    }
    return 1;
}

// sets the poses of the slot containers from a matrix: A takes it as it is; with a B container the matrix is
// turned about y by angleB and handed to A's body again, with a C container it is turned about x by
// angleC and handed to C's body; every container's body is placed by the matrix applied to the
// container's offset
void cPlainPhysHandle::setPoseFromMatrix(const cMatrix4x4* matrix, f32 angleB, f32 angleC) {
    cMatrix4x4 local = *matrix;
    if (mValid) {
        mpSet->mA.mpBody->setOrientationMatrix(matrix);
        if (mpSet->mCountB) {
            f32 sine = sin(angleB);
            f32 cosine = cos(angleB);
            psRotateYRow2First(local, sine, cosine);
            mpSet->mA.mpBody->setOrientationMatrix(&local);
        }
        if (mpSet->mCountC) {
            f32 sine = sin(angleC);
            f32 cosine = cos(angleC);
            psRotateXPairs(local.m[0], sine, cosine);
            mpSet->mC.mpBody->setOrientationMatrix(&local);
        }

        sVector4 offset;
        sVector4 moved;
        offset.x = mPosition.x;
        offset.y = mPosition.y;
        offset.z = mPosition.z;
        psXformDirWAfterHigh(&moved, &offset, matrix);
        mpSet->mA.mpBody->setPosition(matrix->m[3][0] + moved.x, matrix->m[3][1] + moved.y, matrix->m[3][2] + moved.z);
        mBodyPosition.x = matrix->m[3][0] + moved.x;
        mBodyPosition.y = matrix->m[3][1] + moved.y;
        mBodyPosition.z = matrix->m[3][2] + moved.z;
        mBodyPosition.w = 1.0f;
        psCopyMtx44(mMatrix, matrix);

        if (mpSet->mCountB) {
            offset.x = mParts[1].mPosition[0].x;
            offset.y = mParts[1].mPosition[0].y;
            offset.z = mParts[1].mPosition[0].z;
            psXformDirWAfterHigh(&moved, &offset, matrix);
            mpSet->mB.mpBody->setPosition(matrix->m[3][0] + moved.x, matrix->m[3][1] + moved.y, matrix->m[3][2] + moved.z);
        }
        if (mpSet->mCountC) {
            offset.x = mParts[2].mPosition[0].x;
            offset.y = mParts[2].mPosition[0].y;
            offset.z = mParts[2].mPosition[0].z;
            psXformDirWAfterHigh(&moved, &offset, matrix);
            mpSet->mC.mpBody->setPosition(matrix->m[3][0] + moved.x, matrix->m[3][1] + moved.y, matrix->m[3][2] + moved.z);
        }
    }
}

// The nodes of the model that carry kind 0x98 (filled by cPlainPhysHandle::readContainersFromModel through the tag query; ten at most)
cModelNode* sPlainHandleTaggedNodes[10];

// reads the three slot containers' boxes from the model's node tree: the chain of kind 0x1F nodes below the root
// is container A, below the first kind 10 node's kind 0x14 child B and its kind 0x15 child C (or A's chain when it has no
// 0x14 child); sizes are the boxes' extents and each position adds the one before it; then the nodes of kind 0x98 are collected
u32 cPlainPhysHandle::readContainersFromModel(cAnimatedModel* __restrict model) {
    mpSet->mCountA = 0;
    for (cJoint* node = jointFindChildByKind(reinterpret_cast<cJoint*>(model->mpNode), 0x1F); node; node = jointFindChildByKind(node, 0x1F)) {
        sContactInfo* box = node->mpInfo;
        mParts[0].mSize[mpSet->mCountA].x = box->mBox.mMax.x - box->mBox.mMin.x;
        mParts[0].mSize[mpSet->mCountA].y = box->mBox.mMax.y - box->mBox.mMin.y;
        mParts[0].mSize[mpSet->mCountA].z = box->mBox.mMax.z - box->mBox.mMin.z;
        mParts[0].mPosition[mpSet->mCountA].x = node->mLocalPosition.x;
        mParts[0].mPosition[mpSet->mCountA].y = node->mLocalPosition.y;
        mParts[0].mPosition[mpSet->mCountA].z = node->mLocalPosition.z;
        if (mpSet->mCountA >= 1) {
            sVector3* previous = &mParts[0].mPosition[mpSet->mCountA - 1];
            sVector3* current = &mParts[0].mPosition[mpSet->mCountA];
            current->x = current->x + previous->x;
            current->y = current->y + previous->y;
            current->z = current->z + previous->z;
        }
        mpSet->mCountA++;
    }
    if (mpSet->mCountA == 0) {
        return 0;
    }
    mpSet->mCountB = 0;
    mpSet->mCountC = 0;

    cJoint* joint = jointFindByKind(reinterpret_cast<cJoint*>(model->mpNode), 10, 0);
    if (joint) {
        cJoint* second = jointFindChildByKind(joint, 0x14);
        cJoint* node = 0;
        if (second) {
            node = jointFindChildByKind(second, 0x1F);
        }
        for (; node; node = jointFindChildByKind(node, 0x1F)) {
            sContactInfo* box = node->mpInfo;
            mParts[1].mSize[mpSet->mCountB].x = box->mBox.mMax.x - box->mBox.mMin.x;
            mParts[1].mSize[mpSet->mCountB].y = box->mBox.mMax.y - box->mBox.mMin.y;
            mParts[1].mSize[mpSet->mCountB].z = box->mBox.mMax.z - box->mBox.mMin.z;
            mParts[1].mPosition[mpSet->mCountB].x = node->mLocalPosition.x;
            mParts[1].mPosition[mpSet->mCountB].y = node->mLocalPosition.y;
            mParts[1].mPosition[mpSet->mCountB].z = node->mLocalPosition.z;
            if (mpSet->mCountB >= 1) {
                mParts[1].mPosition[mpSet->mCountB].x = mParts[1].mPosition[mpSet->mCountB].x + mParts[1].mPosition[mpSet->mCountB - 1].x;
                mParts[1].mPosition[mpSet->mCountB].y = mParts[1].mPosition[mpSet->mCountB].y + mParts[1].mPosition[mpSet->mCountB - 1].y;
                mParts[1].mPosition[mpSet->mCountB].z = mParts[1].mPosition[mpSet->mCountB].z + mParts[1].mPosition[mpSet->mCountB - 1].z;
            } else {
                mParts[1].mPosition[mpSet->mCountB].x = mParts[1].mPosition[mpSet->mCountB].x + (second->mLocalPosition.x + joint->mLocalPosition.x);
                mParts[1].mPosition[mpSet->mCountB].y = mParts[1].mPosition[mpSet->mCountB].y + (second->mLocalPosition.y + joint->mLocalPosition.y);
                mParts[1].mPosition[mpSet->mCountB].z = mParts[1].mPosition[mpSet->mCountB].z + (second->mLocalPosition.z + joint->mLocalPosition.z);
            }
            mpSet->mCountB++;
        }

        cJoint* third;
        if (second) {
            third = jointFindChildByKind(second, 0x15);
        } else {
            third = jointFindChildByKind(joint, 0x15);
        }
        if (third) {
            for (node = jointFindChildByKind(third, 0x1F); node; node = jointFindChildByKind(node, 0x1F)) {
                sContactInfo* box = node->mpInfo;
                mParts[2].mSize[mpSet->mCountC].x = box->mBox.mMax.x - box->mBox.mMin.x;
                mParts[2].mSize[mpSet->mCountC].y = box->mBox.mMax.y - box->mBox.mMin.y;
                mParts[2].mSize[mpSet->mCountC].z = box->mBox.mMax.z - box->mBox.mMin.z;
                mParts[2].mPosition[mpSet->mCountC].x = node->mLocalPosition.x;
                mParts[2].mPosition[mpSet->mCountC].y = node->mLocalPosition.y;
                mParts[2].mPosition[mpSet->mCountC].z = node->mLocalPosition.z;
                if (mpSet->mCountC == 0) {
                    if (second == 0) {
                        mParts[2].mPosition[mpSet->mCountC].x = mParts[2].mPosition[mpSet->mCountC].x + (third->mLocalPosition.x + joint->mLocalPosition.x);
                        mParts[2].mPosition[mpSet->mCountC].y = mParts[2].mPosition[mpSet->mCountC].y + (third->mLocalPosition.y + joint->mLocalPosition.y);
                        mParts[2].mPosition[mpSet->mCountC].z = mParts[2].mPosition[mpSet->mCountC].z + (third->mLocalPosition.z + joint->mLocalPosition.z);
                    } else {
                        mParts[2].mPosition[mpSet->mCountC].x = mParts[2].mPosition[mpSet->mCountC].x + (joint->mLocalPosition.x + (third->mLocalPosition.x + second->mLocalPosition.x));
                        mParts[2].mPosition[mpSet->mCountC].y = mParts[2].mPosition[mpSet->mCountC].y + (joint->mLocalPosition.y + (third->mLocalPosition.y + second->mLocalPosition.y));
                        mParts[2].mPosition[mpSet->mCountC].z = mParts[2].mPosition[mpSet->mCountC].z + (joint->mLocalPosition.z + (third->mLocalPosition.z + second->mLocalPosition.z));
                    }
                } else {
                    mParts[2].mPosition[mpSet->mCountC].x = mParts[2].mPosition[mpSet->mCountC].x + mParts[2].mPosition[mpSet->mCountC - 1].x;
                    mParts[2].mPosition[mpSet->mCountC].y = mParts[2].mPosition[mpSet->mCountC].y + mParts[2].mPosition[mpSet->mCountC - 1].y;
                    mParts[2].mPosition[mpSet->mCountC].z = mParts[2].mPosition[mpSet->mCountC].z + mParts[2].mPosition[mpSet->mCountC - 1].z;
                }
                mpSet->mCountC++;
            }
        }
    }

    sNodeTagQuery query;
    query.mType = 0x98;
    query.mMaximum = 10;
    query.mCount = 0;
    query.mpNodes = sPlainHandleTaggedNodes;
    query.mpParents = 0;
    modelNodeTreeWalk(model->mpNode, modelNodeCollectByType, 0, &query);
    mbContainersRead = 1;
    return 1;
}

void cPlainPhysHandle::disable() {
    if (mValid) {
        mEnabled = 0;
        mpSet->mA.disable();
        if (mpSet->mCountB) {
            mpSet->mB.disable();
        }
        if (mpSet->mCountC) {
            mpSet->mC.disable();
        }
    }
}

u8 cPlainPhysHandle::enable() {
    if (!mValid) {
        return 0;
    }
    mEnabled = 1;
    mpSet->mA.enable();
    if (mpSet->mCountB) {
        mpSet->mB.enable();
    }
    if (mpSet->mCountC) {
        mpSet->mC.enable();
    }
    return mEnabled;
}

// takes the vehicle's body A one step: keeps the push inside bounds, takes out a quarter of the sideways part
// (along the body's first axis) of the push, hands the pushes to the body and clamps the velocities it gives back
void cPlainPhysHandle::updateBodyState() {
    sVector4 negatedLinear;
    sVector4 negatedAngular;
    psNeg3(&negatedLinear, mLinearVelocity);
    psNeg3(&negatedAngular, mAngularVelocity);
    cEngineBody* body = mpSet->mA.mpBody;
    sVector4 push = gOrigin;
    body->getLinearVelocityVec4(&push);
    f32 y = push.y;
    f32 x = push.x;
    f32 z = push.z;
    {
        f32 d = 2.0f - y;
        y = d >= 0.0f ? y : 2.0f;
    }
    {
        f32 d = 30.0f - x;
        if (d < 0.0f) {
            x = 30.0f;
        }
    }
    {
        f32 d = 30.0f - z;
        if (d < 0.0f) {
            z = 30.0f;
        }
    }
    {
        f32 d = x - -30.0f;
        if (d < 0.0f) {
            x = -30.0f;
        }
    }
    {
        f32 d = z - -30.0f;
        if (d < 0.0f) {
            z = -30.0f;
        }
    }
    push.y = y;
    push.x = x;
    push.z = z;
    f32 pose[16];
    body->getPose((sPose*)pose);
    f32 along = psDot3(&push, pose);
    sVector4 part = psScale4(psScale4(*(sVector4*)pose, along), 0.25f);
    psSubVec3FromKeep(&push, &part);
    body->setLinearVelocityVec4(&push);
    body->getLinearVelocityVec4(&mLinearVelocity);
    body->getAngularVelocityVec4(&push);
    f32 vx = push.x;
    f32 vy = push.y;
    f32 vz = push.z;
    {
        f32 d = 0.01f - vx;
        if (d < 0.0f) {
            vx = 0.01f;
        }
    }
    {
        f32 d = vx - kPlainBodyMinSideVelocity.mValue;
        if (d < 0.0f) {
            vx = kPlainBodyMinSideVelocity.mValue;
        }
    }
    {
        f32 d = 0.2f - vy;
        if (d < 0.0f) {
            vy = 0.2f;
        }
    }
    {
        f32 d = vy - -0.2f;
        if (d < 0.0f) {
            vy = -0.2f;
        }
    }
    {
        f32 d = 0.01f - vz;
        if (d < 0.0f) {
            vz = 0.01f;
        }
    }
    {
        f32 d = vz - kPlainBodyMinSideVelocity.mValue;
        if (d < 0.0f) {
            vz = kPlainBodyMinSideVelocity.mValue;
        }
    }
    push.x = vx;
    push.y = vy;
    push.z = vz;
    body->setAngularVelocityVec4(&push);
    body->getAngularVelocityVec4(&mAngularVelocity);
    psAddVec3To(&negatedLinear, &mLinearVelocity);
    psAddVec3To(&negatedAngular, &mAngularVelocity);
}

void cPlainPhysHandle::doNothing(int) {
}

void cPlainPhysHandle::release() {
    mContactCount = 0;
    physHandleReleaseContainers(this);
}

int cPlainPhysHandle::isPlain() {
    return 1;
}
