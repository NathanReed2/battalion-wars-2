// Body.cpp: the body class (constructor, destructor, joint / constraint groups, the sleep
// test, integration, forces, the body description, kinematic targets, the mass frame pose), and BodyState's
// constructor and destructor (BodyState's vtable lives with setLinearDamping, defined here).

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// NxBodyFlag NX_BF_KINEMATIC: a kinematic body is moved by the user, like the world
static const int NX_BF_KINEMATIC = 1 << 7;

// NX_SLEEP_INTERVAL
#define NX_SLEEP_INTERVAL (20.0f * 0.02f)

// copy with the end bound first, through its own pointer
template <class T>
static inline void copyBack(T* to, T* last, T* first)
{
    for (T* p = first; p != last; p++) {
        *to++ = *p;
    }
}

template <class T>
static inline void destroy(T* first, T* last)
{
    while (first != last) {
        first->~T();
        first++;
    }
}

// append's form with the size and capacity through NxArray's members
template <class T, class A>
static inline void growSized(NxArray<T, A>& array, u32 capacity)
{
    if (array.capacity() < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyBack(block, array.mEnd, array.mBegin);
        destroy(array.mBegin, array.mEnd);
        if (array.mBegin) {
            NxArray<T, A>::deallocate(array.mBegin);
        }
        array.mCapacityEnd = block + capacity;
        array.mEnd = block + (array.mEnd - array.mBegin);
        array.mBegin = block;
    }
}

template <class T, class A>
static inline void appendSized(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        growSized(array, (array.size() + 1) * 2);
    }
    *array.mEnd = value;
    array.mEnd++;
}

// The lowest free id of a pool, else a new one
static inline u32 getNewId(IDPool& pool)
{
    u32 id;
    u32 count = pool.mFreeIds.size();
    if (count != 0) {
        u32* ids = pool.mFreeIds.mBegin;
        id = ids[0];
        u32 index = 0;
        for (u32 i = 1; i < count; i++) {
            if (ids[i] < id) {
                id = ids[i];
                index = i;
            }
        }
        if (index != count - 1) { // replaceWithLast with the size at hand
            pool.mFreeIds[index] = pool.mFreeIds.back();
        }
        pool.mFreeIds.popBack();
    } else {
        id = pool.mNextId++;
    }
    return id;
}

static inline void setIdentity(NxMat34& pose)
{
    setZero(pose.translation);
    pose.rotation.m[0][0] = 1.0f;
    pose.rotation.m[0][1] = 0.0f;
    pose.rotation.m[0][2] = 0.0f;
    pose.rotation.m[1][0] = 0.0f;
    pose.rotation.m[1][1] = 1.0f;
    pose.rotation.m[1][2] = 0.0f;
    pose.rotation.m[2][0] = 0.0f;
    pose.rotation.m[2][1] = 0.0f;
    pose.rotation.m[2][2] = 1.0f;
}

// Pool words

// A group of one body
static inline void resetGroupInfo(sPxBodyGroupInfo& info, Body* body)
{
    info.mRoot = body;
    info.mRank = 0;
    info.mNext = 0;
    info.mTail = body;
    info.mConstraintCount = 0;
    info.mBodyCount = 1;
    info.mWakeCounter = 16448250.0f;
}

// NxBodyFlag
static const int NX_BF_POSE_SLEEP_TEST = 1 << 9;
static const int NX_BF_FILTER_SLEEP_VEL = 1 << 10;

// NxVec3::set and operator*= (inline)
static inline void sleepSet(NxVec3& v, f32 x, f32 y, f32 z) { v.x = x; v.y = y; v.z = z; }
static inline void sleepScaleIn(NxVec3& v, f32 f) { v.x *= f; v.y *= f; v.z *= f; }

// The group root's articulation is built again after the group changed
static inline Body* dropArticulation(Body* body)
{
    Body* root = body->jointGroupGetRoot();
    if (root->mpArticulation != 0) {
        delete root->mpArticulation;
        root->mpArticulation = 0;
    }
    return root;
}

// NxBodyFlag
static const int NX_BF_DISABLE_GRAVITY = 1 << 0;

// The rotation of a unit quaternion (NxMat33::fromQuat)
static inline void fromQuat(NxMat33& m, const NxQuat& q)
{
    const f32 x = q.x;
    const f32 y = q.y;
    const f32 z = q.z;
    const f32 w = q.w;
    m.m[0][0] = 1.0f - y * y * 2.0f - z * z * 2.0f;
    m.m[0][1] = x * y * 2.0f - w * z * 2.0f;
    m.m[0][2] = x * z * 2.0f + w * y * 2.0f;
    m.m[1][0] = x * y * 2.0f + w * z * 2.0f;
    m.m[1][1] = 1.0f - x * x * 2.0f - z * z * 2.0f;
    m.m[1][2] = y * z * 2.0f - w * x * 2.0f;
    m.m[2][0] = x * z * 2.0f - w * y * 2.0f;
    m.m[2][1] = y * z * 2.0f + w * x * 2.0f;
    m.m[2][2] = 1.0f - x * x * 2.0f - y * y * 2.0f;
}

// fromQuat with the components as arguments, for a quaternion that is not the body's own
static inline void fromQuatParts(NxMat33& m, f32 x, f32 y, f32 z, f32 w)
{
    m.m[0][0] = 1.0f - y * y * 2.0f - z * z * 2.0f;
    m.m[0][1] = x * y * 2.0f - w * z * 2.0f;
    m.m[0][2] = x * z * 2.0f + w * y * 2.0f;
    m.m[1][0] = x * y * 2.0f + w * z * 2.0f;
    m.m[1][1] = 1.0f - x * x * 2.0f - z * z * 2.0f;
    m.m[1][2] = y * z * 2.0f - w * x * 2.0f;
    m.m[2][0] = x * z * 2.0f - w * y * 2.0f;
    m.m[2][1] = y * z * 2.0f + w * x * 2.0f;
    m.m[2][2] = 1.0f - x * x * 2.0f - y * y * 2.0f;
}

// NxBodyFlag
static const int NX_BF_FROZEN_POS_X = 1 << 1;
static const int NX_BF_FROZEN_POS_Y = 1 << 2;
static const int NX_BF_FROZEN_POS_Z = 1 << 3;
static const int NX_BF_FROZEN_ROT_X = 1 << 4;
static const int NX_BF_FROZEN_ROT_Y = 1 << 5;
static const int NX_BF_FROZEN_ROT_Z = 1 << 6;
static const int NX_BF_FROZEN = 0x7E;

// MSL's cosf and sinf
static inline f32 cosf(f32 x)
{
    return (f32)cos(x);
}

static inline f32 sinf(f32 x)
{
    return (f32)sin(x);
}

// NxForceMode
enum NxForceMode {
    NX_FORCE,
    NX_IMPULSE,
    NX_VELOCITY_CHANGE,
    NX_SMOOTH_IMPULSE,
    NX_SMOOTH_VELOCITY_CHANGE,
    NX_ACCELERATION
};

// operator* (vector times scalar) and operator+: three-float constructors
static inline void product(NxVec3& result, const NxVec3& v, f32 s)
{
    assign(result, v.x * s, v.y * s, v.z * s);
}

extern "C" void transformInertiaTensor(NxVec3* diagonal, NxMat33* rotation, NxMat33* out); // Observable

// Joint flag 0x100: the jointed bodies collide
static const u32 JOINT_COLLISION_ENABLED = 0x100;

// NxMat33::toQuat
static inline void matrixToQuat(const NxMat33& m, NxQuat& q)
{
    f32 tr, s;
    tr = m.m[0][0] + m.m[1][1] + m.m[2][2];
    if (tr >= 0.0f) {
        s = PxFastSqrt(tr + 1.0f);
        q.w = 0.5f * s;
        s = 0.5f / s;
        q.x = (m.m[2][1] - m.m[1][2]) * s;
        q.y = (m.m[0][2] - m.m[2][0]) * s;
        q.z = (m.m[1][0] - m.m[0][1]) * s;
    } else {
        int i = 0;
        if (m.m[1][1] > m.m[0][0]) {
            i = 1;
        }
        if (m.m[2][2] > m.m[i][i]) {
            i = 2;
        }
        switch (i) {
        case 0:
            s = PxFastSqrt((m.m[0][0] - (m.m[1][1] + m.m[2][2])) + 1.0f);
            q.x = 0.5f * s;
            s = 0.5f / s;
            q.y = (m.m[0][1] + m.m[1][0]) * s;
            q.z = (m.m[2][0] + m.m[0][2]) * s;
            q.w = (m.m[2][1] - m.m[1][2]) * s;
            break;
        case 1:
            s = PxFastSqrt((m.m[1][1] - (m.m[2][2] + m.m[0][0])) + 1.0f);
            q.y = 0.5f * s;
            s = 0.5f / s;
            q.z = (m.m[1][2] + m.m[2][1]) * s;
            q.x = (m.m[0][1] + m.m[1][0]) * s;
            q.w = (m.m[0][2] - m.m[2][0]) * s;
            break;
        case 2:
            s = PxFastSqrt((m.m[2][2] - (m.m[0][0] + m.m[1][1])) + 1.0f);
            q.z = 0.5f * s;
            s = 0.5f / s;
            q.x = (m.m[2][0] + m.m[0][2]) * s;
            q.y = (m.m[1][2] + m.m[2][1]) * s;
            q.w = (m.m[1][0] - m.m[0][1]) * s;
        }
    }
}

// ---- the body's remaining methods, BodyState ----

extern "C" void removeBody__5SceneFR4Body(Scene* scene, Body* body);
extern "C" void notifyObservers(NxFoundation::Observable* subject, u32 event);
extern "C" void __dt__4BodyFv(Body* self, int flag);
extern "C" void updateActorFromBody2ActorChange__4BodyFv(Body* self);

// NxQuat::negate and NxMath::acos as inlines
static inline void quatNegate(NxQuat& q)
{
    q.x = -q.x;
    q.y = -q.y;
    q.z = -q.z;
    q.w = -q.w;
}

static inline f32 acosClamped(f32 f)
{
    if (f >= 1.0f) {
        return 0.0f;
    }
    if (f <= -1.0f) {
        return NxPiF32;
    }
    return ::acos(f);
}
extern "C" void observableEvent();
extern "C" void getAngularDamping__9BodyStateCFv();
extern "C" void getCCDMotionThreshold__9BodyStateCFv();
extern "C" void getId__9BodyStateFv();
extern "C" void getLinearDamping__9BodyStateCFv();
extern "C" void getSolverIterationCount__9BodyStateCFv();
extern "C" void getMaxAngVelSq__9BodyStateCFv();
extern "C" void getPublicFlags__9BodyStateCFv();
extern "C" void getSleepAngVelSq__9BodyStateCFv();
extern "C" void getSleepLinVelSq__9BodyStateCFv();
extern "C" void isGroupSleeping__4BodyFv();
extern "C" void setAngularDamping__9BodyStateFf();
extern "C" void setCCDMotionThreshold__9BodyStateFf();
extern "C" void setKinematic__4BodyFb();
extern "C" void setLinearDamping__9BodyStateFf();
extern "C" void setMaxAngVelSq__9BodyStateFf();
extern "C" void setPublicFlags__9BodyStateFUi();
extern "C" void setSleepAngVelSq__9BodyStateFf();
extern "C" void setSleepLinVelSq__9BodyStateFf();
extern "C" void setSolverIterationCount__9BodyStateFUi();
extern "C" void addForceAtPos__4BodyFPC6NxVec3PC6NxVec3i();
extern "C" void addSpatialForce__4BodyFPC6NxVec3PC6NxVec3i();
extern "C" void setKinematicTargetP__4BodyFPC6NxVec3();
extern "C" void setKinematicTargetQ__4BodyFPC6NxQuat();
extern "C" void setKinematicTargetPQ__4BodyFPC6NxVec3PC6NxQuat();

extern "C" bool isAwakeGroupRoot__4BodyFv(Body* self);
extern "C" void updateActorOnBody2WorldChange__4BodyFb(Body* self, int notify);
extern "C" void setShape__4BodyFP5Shape(Body* self, Shape* shape);
extern "C" void release__4BodyFv(Body* self);
extern "C" void setActor2WorldP__4BodyFRC6NxVec3(Body* self, const NxVec3* position);
extern "C" void setActor2WorldQ__4BodyFRC6NxQuat(Body* self, const NxQuat* orientation);
extern "C" void setActor2WorldPQ__4BodyFRC6NxVec3RC6NxQuat(Body* self, const NxVec3* position, const NxQuat* orientation);
extern "C" void setBody2ActorP__4BodyFRC6NxVec3(Body* self, const NxVec3* position);
extern "C" void setBody2ActorQ__4BodyFRC6NxQuat(Body* self, const NxQuat* orientation);
extern "C" void setBody2ActorPQ__4BodyFRC6NxVec3RC6NxQuat(Body* self, const NxVec3* position, const NxQuat* orientation);
extern "C" NxVec3 getActor2WorldP__4BodyCFv(const Body* self);
extern "C" NxQuat getActor2WorldQ__4BodyCFv(const Body* self);
extern "C" NxVec3 getLinearVelocity__4BodyCFv(const Body* self);
extern "C" void setLinearVelocity__4BodyFRC6NxVec3(Body* self, const NxVec3* velocity);
extern "C" NxVec3 getAngularVelocity__4BodyCFv(const Body* self);
extern "C" void setAngularVelocity__4BodyFRC6NxVec3(Body* self, const NxVec3* velocity);
extern "C" NxVec3 getBody2ActorP__4BodyCFv(const Body* self);
extern "C" NxQuat getBody2ActorQ__4BodyCFv(const Body* self);
extern "C" f32 getInverseMass__4BodyCFv(Body* self);
extern "C" void setInverseMass__4BodyFf(Body* self, f32 inverseMass);
extern "C" NxVec3 getInverseInertia__4BodyCFv(const Body* self);
extern "C" void setInverseInertia__4BodyFRC6NxVec3(Body* self, const NxVec3& inertia);
extern "C" f32 getSleepTimer__4BodyCFv(Body* self);
extern "C" void setSleepTimer__4BodyFf(Body* self, f32 counter);
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3(Body* self, const NxVec3* position);
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3RC6NxQuat(Body* self, const NxVec3* position, const NxQuat* orientation);
extern "C" void updateActorFromBody2ActorChange__4BodyFv(Body* self);

Body::Body(Scene* scene, const NvBodyDesc* desc, void* userData)
    : BodyState(getNewId(scene->mBodyIdPool))
{
    setIdentity(mPose);
    setIdentity(mPreviousPose);
    mpShape = (Shape*)userData;
    mpScene = scene;
    mPoseVersion = 0;
    setZero(mBiasedLinearVelocity);
    setZero(mBiasedAngularVelocity);
    mLastGroupSize = 1;
    mJointGroup.mRoot = 0;
    mInternalFlags = 0;
    mpArticulation = 0;
    mpSolverBody = 0;
    mCCDRadius = 0.0f;
    mGroupStamp = -1;
    mMinTimeOfImpact = 3.402823466e+38f;
    mForcedToSleepStamp = -1;
    setZero(mFilteredLinearVelocity);
    setZero(mFilteredAngularVelocity);
    jointGroupResetInfo();
    constraintGroupResetInfo();
    mPreviousPose = getPose();
    loadFromDesc(desc);
}

// gives the id back to the scene and dissolves the body's groups
Body::~Body()
{
    appendSized(mpScene->mBodyIdPool.mFreeIds, getId());
    Body* body = constraintGroupGetRoot();
    while (body != 0) {
        Body* next = body->mConstraintGroup.mNext;
        body->constraintGroupResetInfo();
        body = next;
    }
    jointGroupResetInfo();
    constraintGroupResetInfo();
}

u32 BodyState::getId()
{
    return mId;
}

void Body::copySolverVelocities()
{
    SolverBodyData* solverBody = (SolverBodyData*)mpSolverBody;
    setLinearVelocity(solverBody->mLinearVelocity);
    setAngularVelocity(solverBody->mAngularVelocity);
    mInternalFlags |= 0x20;
    mBiasedLinearVelocity = solverBody->mBiasedLinearVelocity;
    mBiasedAngularVelocity = solverBody->mBiasedAngularVelocity;
}

void BodyState::clearAccumulators()
{
    NxVec3 zero(0.0f, 0.0f, 0.0f);
    copy(mLinearAcceleration, zero);
    copy(mAngularAcceleration, zero);
    copy(mSmoothLinearVelocityChange, zero);
    copy(mSmoothAngularVelocityChange, zero);
}

// dissolves the joint group: every joint but the removed one goes to the list, every body is reset
void Body::invalidateJointGroup(Joint* removed, NxArray<Joint*>& joints)
{
    Body* body = jointGroupGetRoot();
    Joint* joint;
    while (body != 0) {
        joint = body->mpJointListHead0;
        while (joint != 0) {
            if (removed != joint) {
                appendSized(joints, joint);
            }
            Joint* next = joint->mpNextJointOfBody0;
            joint->mpNextJointOfBody0 = 0;
            joint->mpNextJointOfBody1 = 0;
            joint = next;
        }
        Body* next = body->mJointGroup.mNext;
        body->jointGroupResetInfo();
        body = next;
    }
}

Body* Body::jointGroupGetRoot()
{
    if (this != mJointGroup.mRoot) {
        mJointGroup.mRoot = mJointGroup.mRoot->jointGroupGetRoot();
    }
    return mJointGroup.mRoot;
}

Body* Body::constraintGroupGetRoot()
{
    if (this != mConstraintGroup.mRoot) {
        mConstraintGroup.mRoot = mConstraintGroup.mRoot->constraintGroupGetRoot();
    }
    return mConstraintGroup.mRoot;
}

// the body alone in its joint group again
void Body::jointGroupResetInfo()
{
    if (mJointGroup.mRoot == this && mpArticulation != 0) {
        delete mpArticulation;
        mpArticulation = 0;
    }
    resetGroupInfo(mJointGroup, this);
    mpJointListHead0 = 0;
    mpJointListHead1 = 0;
    mInternalFlags &= ~2;
    wakeUp(NX_SLEEP_INTERVAL);
}

// a group that changed size wakes up
void Body::groupSizeCheck()
{
    if (mLastGroupSize != mConstraintGroup.mRoot->mConstraintGroup.mBodyCount) {
        wakeUp(NX_SLEEP_INTERVAL);
    }
    mLastGroupSize = mConstraintGroup.mRoot->mConstraintGroup.mBodyCount;
}

// the sleep test: below both sleep velocities the timer runs down, else the body wakes up
void Body::sleepCheck(f32 dt)
{
    const NxVec3* linearVelocity;
    const NxVec3* angularVelocity;
    NxVec3 poseLinearVelocity;
    NxVec3 poseAngularVelocity;
    if ((getPublicFlags() & NX_BF_POSE_SLEEP_TEST) && dt * (dt * ((const IceMaths::Point&)getAngularVelocity()).SquareMagnitude()) < 1.0f) {
        // the velocities the pose moved with since the last step
        f32 invDt = 0.0f;
        if (dt > 0.0f) {
            invDt = 1.0f / dt;
        }
        linearVelocity = &poseLinearVelocity;
        angularVelocity = &poseAngularVelocity;
        poseLinearVelocity = (mPose.translation - mPreviousPose.translation) * invDt;
        NxMat33 delta;
        delta.multiplyTransposeRight(mPose.rotation, mPreviousPose.rotation);
        sleepSet(poseAngularVelocity, delta.m[1][2] + delta.m[2][1], delta.m[2][0] + delta.m[0][2], delta.m[0][1] + delta.m[1][0]);
        poseAngularVelocity *= 0.5f * invDt;
    } else if (mInternalFlags & 0x20) {
        linearVelocity = &mBiasedLinearVelocity;
        angularVelocity = &mBiasedAngularVelocity;
    } else {
        linearVelocity = &getLinearVelocity();
        angularVelocity = &getAngularVelocity();
    }

    f32 linearEnergy;
    f32 angularEnergy;
    if (getPublicFlags() & NX_BF_FILTER_SLEEP_VEL) {
        NxVec3 filteredLinear =
            nxVecScaled(mFilteredLinearVelocity, 0.9f) + nxScaledBy(0.100000024f, *linearVelocity);
        NxVec3 filteredAngular =
            nxVecScaled(mFilteredAngularVelocity, 0.9f) + nxScaledBy(0.100000024f, *angularVelocity);
        linearEnergy = 0.25f * nxMagSq(nxVecPlus(filteredLinear, mFilteredLinearVelocity));
        angularEnergy = 0.25f * nxMagSq(nxVecPlus(filteredAngular, mFilteredAngularVelocity));
        copy(mFilteredLinearVelocity, filteredLinear);
        copy(mFilteredAngularVelocity, filteredAngular);
    } else {
        linearEnergy = nxMagSq(*linearVelocity);
        angularEnergy = nxMagSq(*angularVelocity);
    }

    if (linearEnergy < getSleepLinVelSq() && angularEnergy < getSleepAngVelSq()) {
        f32 wakeCounter = mWakeCounter;
        if (wakeCounter) {
            wakeCounter -= dt;
            mWakeCounter = wakeCounter;
            if (wakeCounter < 0.0f) {
                mWakeCounter = 0.0f;
            }
        }
    } else {
        wakeUp(NX_SLEEP_INTERVAL);
    }
}

f32 BodyState::getSleepLinVelSq() const
{
    return mSleepLinVelSq;
}

f32 BodyState::getSleepAngVelSq() const
{
    return mSleepAngVelSq;
}

// a new joint joins its bodies' joint groups; the body with the lower id keeps it in its list
void Body::groupNotifyJoint(Joint& joint)
{
    Body* other;
    if (joint.mBody[0] != 0) {
        wakeUp(NX_SLEEP_INTERVAL);
        other = joint.mBody[1];
    } else {
        other = 0;
    }
    Body* root = dropArticulation(this);
    root->mJointGroup.mConstraintCount++;
    if (other != 0) {
        other->wakeUp(NX_SLEEP_INTERVAL);
        dropArticulation(other);
        // the body with the lower id keeps the joint
        Body* first;
        Body* second;
        if (other->getId() < getId()) {
            first = other;
            second = this;
        } else {
            second = other;
            first = this;
        }
        first->addToJointList(joint, second);
        jointGroupUnion(*other);
    } else {
        addToJointList(joint, 0);
        root->mInternalFlags |= 2;
    }
}

void Body::addToJointList(Joint& joint, Body* other)
{
    joint.mpNextJointOfBody0 = mpJointListHead0;
    mpJointListHead0 = &joint;
    if (other != 0) {
        joint.mpNextJointOfBody1 = other->mpJointListHead1;
        other->mpJointListHead1 = &joint;
    }
}

void Body::addToContactList(sPxContactListLink* pair)
{
    pair->mNext = mpContactList;
    mpContactList = pair;
}

// union by rank of the two joint groups; the root of the higher rank keeps the merged chain
void Body::jointGroupUnion(Body& other)
{
    Body* otherRoot = other.jointGroupGetRoot();
    Body* root = jointGroupGetRoot();
    if (otherRoot == root) {
        return;
    }
    Body* parent;
    Body* child;
    if (root->mJointGroup.mRank > otherRoot->mJointGroup.mRank) {
        parent = root;
        child = otherRoot;
    } else {
        otherRoot->mJointGroup.mRank++;
        parent = otherRoot;
        child = root;
    }
    child->mJointGroup.mRoot = parent->mJointGroup.mRoot;
    parent->mJointGroup.mTail->mJointGroup.mNext = child;
    parent->mJointGroup.mTail = child->mJointGroup.mTail;
    parent->mJointGroup.mConstraintCount += child->mJointGroup.mConstraintCount;
    parent->mJointGroup.mBodyCount += child->mJointGroup.mBodyCount;
    parent->mInternalFlags |= 2;
    child->mInternalFlags &= ~2;
}

// the same for the constraint groups
void Body::constraintGroupUnion(Body& other)
{
    Body* otherRoot = other.constraintGroupGetRoot();
    Body* root = constraintGroupGetRoot();
    if (otherRoot == root) {
        return;
    }
    Body* parent;
    Body* child;
    if (root->mConstraintGroup.mRank > otherRoot->mConstraintGroup.mRank) {
        parent = root;
        child = otherRoot;
    } else {
        otherRoot->mConstraintGroup.mRank++;
        parent = otherRoot;
        child = root;
    }
    child->mConstraintGroup.mRoot = parent->mConstraintGroup.mRoot;
    parent->mConstraintGroup.mTail->mConstraintGroup.mNext = child;
    parent->mConstraintGroup.mTail = child->mConstraintGroup.mTail;
    parent->mConstraintGroup.mConstraintCount += child->mConstraintGroup.mConstraintCount;
    parent->mConstraintGroup.mBodyCount += child->mConstraintGroup.mBodyCount;
    parent->mConstraintGroup.mWakeCounter += child->mConstraintGroup.mWakeCounter;
}

void Body::processNewJointGroup()
{
    Body* root = jointGroupGetRoot();
    if (root->mInternalFlags & 2) {
        root->createArticulation();
    }
}

void Body::processNewConstraintGroup()
{
    constraintGroupResetInfo();
}

// the constraint group starts as the joint group; its root keeps the largest solver iteration count of the chain
void Body::constraintGroupResetInfo()
{
    Body* root = jointGroupGetRoot();
    Body* body = root;
    if (root == this) {
        f32 largest = 0.0f;
        for (; body != 0; body = body->mJointGroup.mNext) {
            if (body->mWakeCounter > largest) {
                largest = body->mWakeCounter;
            }
        }
        root->mJointGroup.mWakeCounter = largest;
    } else {
        root->mJointGroup.mWakeCounter = 16448250.0f;
    }
    mConstraintGroup = mJointGroup;
    mContactCount = 0;
    mpContactList = 0;
}

// a shape pair touching the body (and the other body, if any): both count it, the pair goes to the list of
// the body with the lower id and the constraint groups merge
void Body::groupNotifyContact(Body* other, sPxContactListLink* pair)
{
    mContactCount++;
    if (other != 0) {
        other->mContactCount++;
    }
    constraintGroupGetRoot()->mConstraintGroup.mConstraintCount++;
    if (other != 0) {
        other->constraintGroupGetRoot();
        Body* owner = other->getId() < getId() ? other : this;
        owner->addToContactList(pair);
        constraintGroupUnion(*other);
    } else {
        addToContactList(pair);
    }
}

// the pose from the body's position and orientation
inline NxMat34 BodyState::getGlobalPose() const
{
    NxMat33 rotation;
    const NxQuat& orientation = getGlobalOrientationQuat();
    f32 qx = orientation.x;
    f32 qy = orientation.y;
    f32 qz = orientation.z;
    f32 qw = orientation.w;
    fromQuatParts(rotation, qx, qy, qz, qw);
    return NxMat34(rotation, mGlobalPosition);
}

// a kinematic body moves to its target in the first pass; any other body gets gravity, its accelerations,
// damping and the angular velocity limit
void Body::computeUnconstrainedVels(f32 dt, f32 invDt)
{
    if (getPublicFlags() & NX_BF_KINEMATIC) {
        if (mpScene->getLoopCounter() == 0) {
            f32 invLoopCount = mpScene->getInvLoopCount();
            if (getKinematicTarget()->mFlags & 2) {
                // the mass centre the target pose puts the body
                NxVec3 centre;
                if (getKinematicTarget()->mFlags & 1) {
                    centre = getKinematicTarget()->mOrientation.rot(getCMassLocalPose().translation) + getKinematicTarget()->mPosition;
                } else {
                    centre = getKinematicTarget()->mOrientation.rot(getCMassLocalPose().translation) + getGlobalPose().translation;
                }
                centre -= getPose().translation;
                setLinearVelocity(centre * invLoopCount * invDt);
            } else if (getKinematicTarget()->mFlags & 1) {
                NxVec3 move = getKinematicTarget()->mPosition - getGlobalPose().translation;
                setLinearVelocity(move * invLoopCount * invDt);
            } else {
                setLinearVelocity(NxVec3(0.0f, 0.0f, 0.0f));
            }

            if (getKinematicTarget()->mFlags & 2) {
                NxQuat inverse(getGlobalOrientationQuat());
                inverse.conjugate();
                NxQuat rotation;
                rotation.multiply(getKinematicTarget()->mOrientation, inverse);
                if (rotation.w < 0.0f) {
                    rotation.negate();
                }
                rotation.normalize();
                if (NxMath::abs(rotation.w - 1.0f) > 1e-6f) {
                    f32 turn = 2.0f * NxMath::acos(rotation.w);
                    f32 angle = turn * invDt;
                    NxVec3 axis(rotation.x, rotation.y, rotation.z);
                    axis *= angle * NxMath::recipSqrt(1.0f - rotation.w * rotation.w);
                    setAngularVelocity(axis * invLoopCount);
                } else {
                    setAngularVelocity(NxVec3(0.0f, 0.0f, 0.0f));
                }
            } else {
                setAngularVelocity(NxVec3(0.0f, 0.0f, 0.0f));
            }
            clearKinematicTarget();
        }
        return;
    }

    // SDK parameter 52: a body in several contacts takes a share of each
    f32 share;
    if (mContactCount > 1 && gPhysicsParameterValues[52]) {
        share = 1.0f / mContactCount;
    } else {
        share = 1.0f;
    }
    f32 invLoopCount = mpScene->getInvLoopCount();
    NxVec3 acceleration = getLinearAcceleration();
    if (!(getPublicFlags() & NX_BF_DISABLE_GRAVITY)) {
        acceleration += mpScene->getGravity();
    }
    setLinearVelocity(getLinearVelocity() + (getSmoothLinearVelocityChange() * invLoopCount + acceleration * dt) * share);
    setAngularVelocity(getAngularVelocity() + getSmoothAngularVelocityChange() * invLoopCount + getAngularAcceleration() * dt);

    f32 linearDamping = dt * getLinearDamping();
    f32 angularDamping = dt * getAngularDamping();
    if (linearDamping < 1.0f) {
        setLinearVelocity(getLinearVelocity() * (1.0f - linearDamping));
    } else {
        setLinearVelocity(NxVec3(0.0f, 0.0f, 0.0f));
    }
    if (angularDamping < 1.0f) {
        setAngularVelocity(getAngularVelocity() * (1.0f - angularDamping));
    } else {
        setAngularVelocity(NxVec3(0.0f, 0.0f, 0.0f));
    }

    f32 angularSpeedSq = ((const IceMaths::Point&)getAngularVelocity()).SquareMagnitude();
    if (angularSpeedSq > getMaxAngVelSq()) {
        setAngularVelocity(getAngularVelocity() * NxMath::sqrt(getMaxAngVelSq() / angularSpeedSq));
    }
}

f32 BodyState::getLinearDamping() const
{
    return mLinearDamping;
}

f32 BodyState::getAngularDamping() const
{
    return mAngularDamping;
}

f32 BodyState::getMaxAngVelSq() const
{
    return mMaxAngVelSq;
}

// each joint of the body's list resets its constraint range and makes its axis constraints (invDt unused;
// the caller passes it)
void Body::processJointsToAxisConstraints(void* pool, f32 dt, f32 invDt)
{
    for (Joint* joint = mpJointListHead0; joint != 0; joint = joint->mpNextJointOfBody0) {
        joint->mFirstRow = -1;
        joint->mRowCount = 0;
        joint->Joint::processToAxisConstraints(pool, dt);
    }
}

// NxParameter NX_CONTINUOUS_CD

// after the solver: frozen axes lose their velocity, the sleep test runs, the solver velocities follow
void Body::postSolve(f32 dt)
{
    if (getPublicFlags() & NX_BF_FROZEN) {
        NxVec3 linear;
        copy(linear, mCurrentLinearVelocity);
        NxVec3 angular;
        copy(angular, mCurrentAngularVelocity);
        if (getPublicFlags() & NX_BF_FROZEN_POS_X) {
            mBiasedLinearVelocity.x = 0.0f;
            linear.x = 0.0f;
        }
        if (getPublicFlags() & NX_BF_FROZEN_POS_Y) {
            mBiasedLinearVelocity.y = 0.0f;
            linear.y = 0.0f;
        }
        if (getPublicFlags() & NX_BF_FROZEN_POS_Z) {
            mBiasedLinearVelocity.z = 0.0f;
            linear.z = 0.0f;
        }
        if (getPublicFlags() & NX_BF_FROZEN_ROT_X) {
            mBiasedAngularVelocity.x = 0.0f;
            angular.x = 0.0f;
        }
        if (getPublicFlags() & NX_BF_FROZEN_ROT_Y) {
            mBiasedAngularVelocity.y = 0.0f;
            angular.y = 0.0f;
        }
        if (getPublicFlags() & NX_BF_FROZEN_ROT_Z) {
            mBiasedAngularVelocity.z = 0.0f;
            angular.z = 0.0f;
        }
        if ((mInternalFlags & 0x1000) && ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD) != 0.0f) {
            setZero(angular);
            setZero(mBiasedAngularVelocity);
        }
        copy(mCurrentLinearVelocity, linear);
        copy(mCurrentAngularVelocity, angular);
    }
    sleepCheck(dt);
    if (!(mInternalFlags & 0x20) || (getPublicFlags() & NX_BF_KINEMATIC)) {
        copy(mBiasedLinearVelocity, mCurrentLinearVelocity);
        copy(mBiasedAngularVelocity, mCurrentAngularVelocity);
    }
    mInternalFlags &= ~0x20;
}

// pose.t = pose.t + linearVelocity * dt
void Body::integratePosition(f32 dt)
{
    mPose.translation = nxVecPlus(mPose.translation, nxVecScaled(mBiasedLinearVelocity, dt));
}

void Body::integrateOrientation(f32 dt)
{
    integrateQuat(mPoseQuat, dt);
    updatePoseRotation();
    updateWorldInertia();
}

// turns the quaternion by the angular velocity over dt; false when the body does not turn
bool Body::integrateQuat(NxQuat& q, f32 dt)
{
    f32 z;
    f32 speedSq = mBiasedAngularVelocity.x * mBiasedAngularVelocity.x + mBiasedAngularVelocity.y * mBiasedAngularVelocity.y + mBiasedAngularVelocity.z * mBiasedAngularVelocity.z;
    if (speedSq != 0.0f) {
        f32 speed = PxFastSqrt(speedSq);
        f32 halfAngle = 0.5f * (dt * speed);
        f32 c = cosf(halfAngle);
        f32 s = sinf(halfAngle) / speed;
        NxQuat turn;
        NxVec3 axis;
        scaleZyxDeclXyz(axis, mBiasedAngularVelocity, s);
        turn.x = axis.x;
        turn.y = axis.y;
        turn.z = axis.z;
        turn.w = c;
        f32 w = turn.w * q.w - turn.x * q.x - turn.y * q.y - turn.z * q.z;
        f32 x = turn.w * q.x + q.w * turn.x + turn.y * q.z - q.y * turn.z;
        f32 y = turn.w * q.y + q.w * turn.y + turn.z * q.x - q.z * turn.x;
        z = turn.w * q.z + q.w * turn.z + turn.x * q.y - q.x * turn.y;
        q.y = y;
        q.x = x;
        q.z = z;
        q.w = w;
        const f32 mag = PxFastSqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (mag) {
            const f32 imag = 1.0f / mag;
            q.x *= imag;
            q.y *= imag;
            q.z *= imag;
            q.w *= imag;
        }
        return true;
    }
    return false;
}

// after the solver: the continuous collision flags, then the step's motion; the scene's last loop clears the
// accumulated forces
void Body::integrate(f32 dt)
{
    mPreviousPose = mPose;
    if ((mInternalFlags & 0x100) && ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD) != 0.0f) {
        if (mMinTimeOfImpact < 0.01f || (mMinTimeOfImpact >= 1.0f && mMinTimeOfImpact < 1.01f)) {
            mInternalFlags |= 0x800;
        } else {
            mInternalFlags &= ~0x1800;
        }
        mMinTimeOfImpact = 3.402823466e+38f;
        f32 speed = PxFastSqrt(nxMagSq(mBiasedAngularVelocity));
        if (speed * dt > 1.5393804f) {
            f32 s = 1.5393804f / (speed * dt);
            mBiasedAngularVelocity.x *= s;
            mBiasedAngularVelocity.y *= s;
            mBiasedAngularVelocity.z *= s;
        }
        f32 threshold = getCCDMotionThreshold();
        if (nxMagSq(mBiasedLinearVelocity) > threshold * threshold) {
            mInternalFlags |= 0x200;
        } else {
            mInternalFlags &= ~0x200;
        }
        if (speed * mCCDRadius > threshold) {
            mInternalFlags |= 0x400;
        } else {
            mInternalFlags &= ~0x400;
        }
    }
    f32 counter = mWakeCounter;
    if (IR(counter) != 0) {
        integratePosition(dt);
        integrateOrientation(dt);
    }
    if (mpScene->mLoopCount == mpScene->mLoopCounter + 1) {
        clearAccumulators();
    }
}

// BodyState::getCCDMotionThreshold
f32 BodyState::getCCDMotionThreshold() const
{
    return mCCDMotionThreshold;
}

// the box the bodies' bounding sphere (around the mass centre) sweeps from the last pose to this one
bool Body::getSweptBounds(NxBounds3& bounds)
{
    if (mCCDRadius != 0.0f && ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD) != 0.0f) {
        f32 from = mPreviousPose.translation.x;
        f32 to = mPose.translation.x;
        if (to > from) {
            bounds.min.x = from - mCCDRadius;
            bounds.max.x = to + mCCDRadius;
        } else {
            bounds.min.x = to - mCCDRadius;
            bounds.max.x = from + mCCDRadius;
        }
        from = mPreviousPose.translation.y;
        to = mPose.translation.y;
        if (to > from) {
            bounds.min.y = from - mCCDRadius;
            bounds.max.y = to + mCCDRadius;
        } else {
            bounds.min.y = to - mCCDRadius;
            bounds.max.y = from + mCCDRadius;
        }
        from = mPreviousPose.translation.z;
        to = mPose.translation.z;
        if (to > from) {
            bounds.min.z = from - mCCDRadius;
            bounds.max.z = to + mCCDRadius;
        } else {
            bounds.min.z = to - mCCDRadius;
            bounds.max.z = from + mCCDRadius;
        }
        return true;
    }
    return false;
}

// the radius around the mass centre that holds the shapes' bounding sphere (0: none)
void Body::updateCCDRadius(const NxSphere* sphere)
{
    if (sphere) {
        f32 centreX = sphere->center.x;
        f32 centreY = sphere->center.y;
        NxVec3 offset;
        offset.x = centreX - mPose.translation.x;
        offset.y = centreY - mPose.translation.y;
        offset.z = sphere->center.z - mPose.translation.z;
        mCCDRadius = PxFastSqrt(nxMagSq(offset)) + sphere->radius;
    } else {
        mCCDRadius = 0.0f;
    }
}

// addForceAtPos: the force and its torque about the mass centre
void Body::addForceAtPos(const NxVec3* force, const NxVec3* position, int mode)
{
    NxVec3 torque;
    NxVec3 arm;
    differenceZyxDeclXyz(arm, *position, mPose.translation);
    nxCrossInto(torque, arm, *force);
    addSpatialForce(force, &torque, mode);
}

// the torque turned by the inverse inertia
// addForce: mInverseMass is the inverse mass, mWorldInvInertia the world inverse inertia
void Body::addSpatialForce(const NxVec3* force, const NxVec3* torque, int mode)
{
    switch (mode) {
    case NX_FORCE:
        if (force) {
            f32 invMass = mInverseMass;
            NxVec3 f;
            product(f, *force, invMass);
            addTo(mLinearAcceleration, f);
        }
        if (torque) {
            NxVec3 t = nxMatTimes(mWorldInvInertia, *torque);
            addTo(mAngularAcceleration, t);
        }
        break;
    case NX_ACCELERATION:
        if (force) {
            addTo(mLinearAcceleration, *force);
        }
        if (torque) {
            addTo(mAngularAcceleration, *torque);
        }
        break;
    case NX_IMPULSE:
        if (force) {
            NxVec3 velocity;
            f32 invMass = mInverseMass;
            NxVec3 f;
            product(f, *force, invMass);
            sum(velocity, mLinearVelocity, f);
            mLinearVelocity = velocity;
            mCurrentLinearVelocity = mLinearVelocity;
        }
        if (torque) {
            NxVec3 velocity;
            NxVec3 t = nxMatTimes(mWorldInvInertia, *torque);
            sum(velocity, mAngularVelocity, t);
            mAngularVelocity = velocity;
            mCurrentAngularVelocity = mAngularVelocity;
        }
        break;
    case NX_VELOCITY_CHANGE:
        if (force) {
            NxVec3 velocity;
            sum(velocity, mLinearVelocity, *force);
            mLinearVelocity = velocity;
            mCurrentLinearVelocity = mLinearVelocity;
        }
        if (torque) {
            NxVec3 velocity;
            sum(velocity, mAngularVelocity, *torque);
            mAngularVelocity = velocity;
            mCurrentAngularVelocity = mAngularVelocity;
        }
        break;
    case NX_SMOOTH_IMPULSE:
        if (force) {
            f32 invMass = mInverseMass;
            NxVec3 f;
            product(f, *force, invMass);
            addTo(mSmoothLinearVelocityChange, f);
        }
        if (torque) {
            NxVec3 t = nxMatTimes(mWorldInvInertia, *torque);
            addTo(mSmoothAngularVelocityChange, t);
        }
        break;
    case NX_SMOOTH_VELOCITY_CHANGE:
        if (force) {
            addTo(mSmoothLinearVelocityChange, *force);
        }
        if (torque) {
            addTo(mSmoothAngularVelocityChange, *torque);
        }
        break;
    }
}

// Body::isGroupSleeping: no body of the constraint group has a wake counter left
bool Body::isGroupSleeping()
{
    for (Body* body = constraintGroupGetRoot(); body != 0; body = body->mConstraintGroup.mNext) {
        if (body->mSleepTimer > 0.0f) {
            return false;
        }
    }
    return true;
}

// setKinematicTarget position
void Body::setKinematicTargetP(const NxVec3* position)
{
    copy(mpKinematicTarget->mPosition, *position);
    mpKinematicTarget->mFlags |= 1;
}

// setKinematicTarget orientation
void Body::setKinematicTargetQ(const NxQuat* orientation)
{
    copy(mpKinematicTarget->mOrientation, *orientation);
    mpKinematicTarget->mFlags |= 2;
}

void Body::setKinematicTargetPQ(const NxVec3* position, const NxQuat* orientation)
{
    copy(mpKinematicTarget->mPosition, *position);
    mpKinematicTarget->mFlags |= 1;
    copy(mpKinematicTarget->mOrientation, *orientation);
    mpKinematicTarget->mFlags |= 2;
}

// the body's state from its description
void Body::loadFromDesc(const NvBodyDesc* desc)
{
    copy(mActor2WorldP, desc->position);
    copy(BodyState::mGlobalPosition, desc->position);
    copy(mActor2WorldQ, desc->orientation);
    copy(mGlobalOrientation, desc->orientation);
    setInverseMass(desc->inverseMass);
    setLinearDamping(desc->linearDamping);
    setAngularDamping(desc->angularDamping);
    copy(mCMassLocalPose.translation, desc->massPosition);
    mPoseVersion++;
    NxMat33 rotation;
    f32 qx = desc->massOrientation.x;
    f32 qy = desc->massOrientation.y;
    f32 qz = desc->massOrientation.z;
    f32 qw = desc->massOrientation.w;
    fromQuatParts(rotation, qx, qy, qz, qw);
    mCMassLocalPose.rotation = rotation;
    mPoseVersion++;
    copy(mInverseInertia, desc->inverseInertia);
    copy(mLinearVelocity, desc->linearVelocity);
    copy(mCurrentLinearVelocity, desc->linearVelocity);
    copy(mAngularVelocity, desc->angularVelocity);
    copy(mCurrentAngularVelocity, desc->angularVelocity);
    mSleepTimer = desc->wakeUpCounter;
    mWakeCounter = desc->wakeUpCounter;
    setSolverIterationCount(desc->solverIterationCount);
    setMaxAngVelSq(desc->maxAngVelSq);
    setSleepLinVelSq(desc->sleepLinVelSq);
    setSleepAngVelSq(desc->sleepAngVelSq);
    setCCDMotionThreshold(desc->CCDMotionThreshold);
    updatePoseFromMassFrame();
    setKinematic((desc->flags & NX_BF_KINEMATIC) != 0);
    setPublicFlags(desc->flags);
    invalidateArticulation();
}

// BodyState::setLinearDamping
void BodyState::setLinearDamping(f32 value)
{
    mLinearDamping = value;
}

// BodyState::setAngularDamping
void BodyState::setAngularDamping(f32 value)
{
    mAngularDamping = value;
}

// BodyState::setSolverIterationCount
void BodyState::setSolverIterationCount(NxU32 value)
{
    mSolverIterationCount = value;
}

// BodyState::setMaxAngVelSq
void BodyState::setMaxAngVelSq(f32 value)
{
    mMaxAngVelSq = value;
}

// BodyState::setSleepLinVelSq
void BodyState::setSleepLinVelSq(f32 value)
{
    mSleepLinVelSq = value;
}

// BodyState::setSleepAngVelSq
void BodyState::setSleepAngVelSq(f32 value)
{
    mSleepAngVelSq = value;
}

// BodyState::setCCDMotionThreshold
void BodyState::setCCDMotionThreshold(f32 value)
{
    mCCDMotionThreshold = value;
}

// BodyState::setPublicFlags
void BodyState::setPublicFlags(NxU32 value)
{
    mBodyFlags = value;
}

void Body::updateWorldInertia()
{
    transformInertiaTensor(&mInverseInertia, &mPose.rotation, &mWorldInvInertia);
}

// Body::setKinematic: a kinematic body owns a target record
void Body::setKinematic(bool kinematic)
{
    if (kinematic && !(getPublicFlags() & NX_BF_KINEMATIC)) {
        invalidateArticulation();
        setPublicFlags(getPublicFlags() | NX_BF_KINEMATIC);
        if (mpKinematicTarget == 0) {
            mpKinematicTarget = new (0x16) sPxKinematicTarget;
        }
        mpKinematicTarget->mFlags = 0;
    } else if (!kinematic && (getPublicFlags() & NX_BF_KINEMATIC)) {
        invalidateArticulation();
        setPublicFlags(getPublicFlags() & ~NX_BF_KINEMATIC);
        if (mpKinematicTarget) {
            delete mpKinematicTarget;
            mpKinematicTarget = 0;
        }
    }
}

// Body::invalidateArticulation: the joint group's articulation is rebuilt
void Body::invalidateArticulation()
{
    Body* root = jointGroupGetRoot();
    if (root->mpArticulation) {
        root->mInternalFlags |= 2;
    }
}

// Body::isAttachedByJoint: a joint between the two bodies turns their contacts off
bool Body::isAttachedByJoint(const Body& other) const
{
    for (Joint* joint = mpJointListHead0; joint != 0; joint = joint->mpNextJointOfBody0) {
        if (joint->mBody[0] == &other || joint->mBody[1] == &other) {
            return (joint->mFlags & JOINT_COLLISION_ENABLED) == 0;
        }
    }
    for (Joint* joint = other.mpJointListHead0; joint != 0; joint = joint->mpNextJointOfBody0) {
        if (joint->mBody[0] == this || joint->mBody[1] == this) {
            return (joint->mFlags & JOINT_COLLISION_ENABLED) == 0;
        }
    }
    return false;
}

// the mass frame's world pose from the actor's pose
void Body::updatePoseFromGlobal()
{
    const NxMat34& global = getGlobalPose();
    mPose = PxMultiplyMat34(global, mCMassLocalPose);
    matrixToQuat(mPose.rotation, mPoseQuat);
    updateWorldInertia();
    if (mpShape) {
        mpShape->poseChangeNotify(1);
    }
}

// the same after a new mass frame (loadFromDesc), then the radius around the new mass centre
void Body::updatePoseFromMassFrame()
{
    const NxMat34& global = getGlobalPose();
    mPose = PxMultiplyMat34(global, mCMassLocalPose);
    matrixToQuat(mPose.rotation, mPoseQuat);
    nxQuatNormalize(mPoseQuat);
    updateWorldInertia();
    if (mpShape) {
        NxSphere sphere;
        mpShape->computeWorldSphere(&sphere);
        updateCCDRadius(&sphere);
    }
}

// the actor's pose from the mass frame's
// world pose and the mass frame's local pose (global = world * local^-1), its position and orientation stored
extern "C" void updateActorFromBody2ActorChange__4BodyFv(Body* self)
{
    NxQuat q;
    NxMat34 global;
    setIdentity(global);
    global.multiplyInverseRTRight(self->mPose, self->mCMassLocalPose);
    copy(self->BodyState::mGlobalPosition, global.translation);
    matrixToQuat(global.rotation, q);
    copy(self->mGlobalOrientation, q);
}

// the pose's 3x3 from the quaternion
void Body::updatePoseRotation()
{
    fromQuat(mPose.rotation, mPoseQuat);
}

// Body::isAwakeGroupRoot: the constraint group's root with a wake counter left
extern "C" bool isAwakeGroupRoot__4BodyFv(Body* self)
{
    Body* root = self->constraintGroupGetRoot();
    if (root != self) {
        return false;
    }
    f32 counter = root->mConstraintGroup.mWakeCounter;
    return counter != 0.0f;
}

// not in a scene being stepped (index), the wake counter raised
void Body::wakeUp(f32 counter)
{
    if ((u32)mForcedToSleepStamp == (u32)mpScene->mTimeStamp) {
        return;
    }
    if (mWakeCounter < counter) {
        mWakeCounter = counter;
    }
}

// the actor pose from the mass pose, then the shape told
extern "C" void updateActorOnBody2WorldChange__4BodyFb(Body* self, int notify)
{
    updateActorFromBody2ActorChange__4BodyFv(self);
    if (self->mpShape) {
        self->mpShape->poseChangeNotify(notify);
    }
}

extern "C" void setShape__4BodyFP5Shape(Body* self, Shape* shape)
{
    self->mpShape = shape;
}

// release: out of the scene, the observers told, deleted
extern "C" void release__4BodyFv(Body* self)
{
    removeBody__5SceneFR4Body(self->mpScene, self);
    notifyObservers(&static_cast<NxFoundation::Observable&>(*self), 0x100);
    __dt__4BodyFv(self, 1);
}

// the global position
extern "C" void setActor2WorldP__4BodyFRC6NxVec3(Body* self, const NxVec3* position)
{
    copy(self->mActor2WorldP, *position);
    copy(self->BodyState::mGlobalPosition, *position);
    self->updatePoseFromGlobal();
}

// the global orientation
extern "C" void setActor2WorldQ__4BodyFRC6NxQuat(Body* self, const NxQuat* orientation)
{
    copy(self->mActor2WorldQ, *orientation);
    copy(self->mGlobalOrientation, *orientation);
    self->updatePoseFromGlobal();
}

// the global pose
extern "C" void setActor2WorldPQ__4BodyFRC6NxVec3RC6NxQuat(Body* self, const NxVec3* position, const NxQuat* orientation)
{
    copy(self->mActor2WorldQ, *orientation);
    copy(self->mGlobalOrientation, *orientation);
    copy(self->mActor2WorldP, *position);
    copy(self->BodyState::mGlobalPosition, *position);
    self->updatePoseFromGlobal();
}

// the mass frame's position
extern "C" void setBody2ActorP__4BodyFRC6NxVec3(Body* self, const NxVec3* position)
{
    copy(self->mCMassLocalPose.translation, *position);
    self->mPoseVersion++;
    self->updatePoseFromMassFrame();
}

// the mass frame's orientation
extern "C" void setBody2ActorQ__4BodyFRC6NxQuat(Body* self, const NxQuat* orientation)
{
    NxMat33 rotation;
    f32 qx = orientation->x;
    f32 qy = orientation->y;
    f32 qz = orientation->z;
    f32 qw = orientation->w;
    fromQuatParts(rotation, qx, qy, qz, qw);
    self->mCMassLocalPose.rotation = rotation;
    self->mPoseVersion++;
    self->updatePoseFromMassFrame();
}

// the mass frame's pose
extern "C" void setBody2ActorPQ__4BodyFRC6NxVec3RC6NxQuat(Body* self, const NxVec3* position, const NxQuat* orientation)
{
    NxMat33 rotation;
    f32 qx = orientation->x;
    f32 qy = orientation->y;
    f32 qz = orientation->z;
    f32 qw = orientation->w;
    fromQuatParts(rotation, qx, qy, qz, qw);
    self->mCMassLocalPose.rotation = rotation;
    self->mPoseVersion++;
    copy(self->mCMassLocalPose.translation, *position);
    self->mPoseVersion++;
    self->updatePoseFromMassFrame();
}

// the position, orientation, velocities, mass frame position
extern "C" NxVec3 getActor2WorldP__4BodyCFv(const Body* self)
{
    return self->mActor2WorldP;
}

extern "C" NxQuat getActor2WorldQ__4BodyCFv(const Body* self)
{
    return self->mActor2WorldQ;
}

extern "C" NxVec3 getLinearVelocity__4BodyCFv(const Body* self)
{
    return self->mLinearVelocity;
}

extern "C" void setLinearVelocity__4BodyFRC6NxVec3(Body* self, const NxVec3* velocity)
{
    copy(self->mLinearVelocity, *velocity);
    copy(self->mCurrentLinearVelocity, *velocity);
}

extern "C" NxVec3 getAngularVelocity__4BodyCFv(const Body* self)
{
    return self->mAngularVelocity;
}

extern "C" void setAngularVelocity__4BodyFRC6NxVec3(Body* self, const NxVec3* velocity)
{
    copy(self->mAngularVelocity, *velocity);
    copy(self->mCurrentAngularVelocity, *velocity);
}

extern "C" NxVec3 getBody2ActorP__4BodyCFv(const Body* self)
{
    return self->mCMassLocalPose.translation;
}

// the mass frame's orientation as a quaternion
extern "C" NxQuat getBody2ActorQ__4BodyCFv(const Body* self)
{
    NxQuat q;
    const NxMat33& m = self->mCMassLocalPose.rotation;
    matrixToQuat(m, q);
    return q;
}

extern "C" f32 getInverseMass__4BodyCFv(Body* self)
{
    return self->mInverseMass;
}

extern "C" void setInverseMass__4BodyFf(Body* self, f32 inverseMass)
{
    self->mInverseMass = inverseMass;
}

extern "C" NxVec3 getInverseInertia__4BodyCFv(const Body* self)
{
    return self->mInverseInertia;
}

extern "C" void setInverseInertia__4BodyFRC6NxVec3(Body* self, const NxVec3& inertia)
{
    copy(self->mInverseInertia, inertia);
}

// the wake counter; a positive one marks the scene's index, else -1
extern "C" f32 getSleepTimer__4BodyCFv(Body* self)
{
    return self->mSleepTimer;
}

extern "C" void setSleepTimer__4BodyFf(Body* self, f32 counter)
{
    if (counter < 0.0f) {
        self->mForcedToSleepStamp = self->mpScene->mTimeStamp + 1;
        counter = 0.0f;
    } else {
        self->mForcedToSleepStamp = -1;
    }
    self->mSleepTimer = counter;
    self->mWakeCounter = counter;
}

// moveGlobalPosition of a kinematic body: with continuous collision the velocity the move implies, then the
// mass frame's position and the actor pose from it
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3(Body* self, const NxVec3* position)
{
    if (0.0f != ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD)) {
        NxVec3 delta;
        differenceZyxDeclXyz(delta, *position, self->mPreviousPose.translation);
        f32 invDt = self->mpScene->mInvTimeStep;
        NxVec3 velocity;
        product(velocity, delta, invDt);
        copy(self->mBiasedLinearVelocity, velocity);
    }
    copy(self->mPose.translation, *position);
    updateActorOnBody2WorldChange__4BodyFb(self, 1);
}

// moveGlobalPose of a kinematic body: with continuous collision the angular velocity the move implies (the
// rotation from the last pose's orientation to the new one, as the kinematic target's in the step), then the
// orientation, the pose's 3x3 from it and the position
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3RC6NxQuat(Body* self, const NxVec3* position, const NxQuat* orientation)
{
    if (0.0f != ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD)) {
        NxQuat inverse;
        const NxMat33* last = &self->mPreviousPose.rotation;
        matrixToQuat(*last, inverse);
        nxQuatConjugate(inverse);
        NxQuat rotation;
        nxQuatMultiply(rotation, *orientation, inverse);
        if (rotation.w < 0.0f) {
            quatNegate(rotation);
        }
        nxQuatNormalize(rotation);
        if (fabsf(rotation.w - 1.0f) > 1e-6f) {
            f32 turn = 2.0f * acosClamped(rotation.w);
            f32 axisY, axisZ;
            axisZ = rotation.z;
            axisY = rotation.y;
            f32 rate = self->mpScene->mInvTimeStep;
            f32 angle = turn * rate;
            NxVec3 axis(rotation.x, axisY, axisZ);
            f32 sinSq = 1.0f - rotation.w * rotation.w;
            f32 scale = angle * (1.0f / PxFastSqrt(sinSq));
            axis.x *= scale;
            axis.y *= scale;
            axis.z *= scale;
            copy(self->mBiasedAngularVelocity, axis);
        } else {
            self->mBiasedAngularVelocity.z = 0.0f;
            self->mBiasedAngularVelocity.y = 0.0f;
            self->mBiasedAngularVelocity.x = 0.0f;
        }
    }
    self->mPoseQuat = *orientation;
    NxMat33 rotation;
    fromQuat(rotation, self->mPoseQuat);
    self->mPose.rotation = rotation;
    jointProjMoveTo__4BodyFRC6NxVec3(self, position);
}

int BodyState::getSolverIterationCount() const
{
    return mSolverIterationCount;
}

// the accumulators and the mass properties cleared, the mass frame the identity
BodyState::BodyState(u32 id)
    : mId(id)
{
    setZero(mLinearAcceleration);
    setZero(mAngularAcceleration);
    setZero(mSmoothLinearVelocityChange);
    setZero(mSmoothAngularVelocityChange);
    mpKinematicTarget = 0;
    mBodyStateFlags = 0;
    mBodyFlags = 0;
    mSolverIterationCount = 0;
    mLinearDamping = 0.0f;
    mAngularDamping = 0.0f;
    mInverseMass = 0.0f;
    mSleepLinVelSq = 0.0f;
    mSleepAngVelSq = 0.0f;
    mMaxAngVelSq = 0.0f;
    setZero(mInverseInertia);
    mCMassLocalPose.rotation.m[0][0] = 1.0f;
    mCMassLocalPose.rotation.m[0][1] = 0.0f;
    mCMassLocalPose.rotation.m[0][2] = 0.0f;
    mCMassLocalPose.rotation.m[1][0] = 0.0f;
    mCMassLocalPose.rotation.m[1][1] = 1.0f;
    mCMassLocalPose.rotation.m[1][2] = 0.0f;
    mCMassLocalPose.rotation.m[2][0] = 0.0f;
    mCMassLocalPose.rotation.m[2][1] = 0.0f;
    mCMassLocalPose.rotation.m[2][2] = 1.0f;
    setZero(mCMassLocalPose.translation);
}

// the kinematic target record freed
BodyState::~BodyState()
{
    if (mpKinematicTarget) {
        delete mpKinematicTarget;
        mpKinematicTarget = 0;
    }
}

extern "C" void* __vt__4Body[] = {
    0, 0, (void*)release__4BodyFv, (void*)getActor2WorldP__4BodyCFv, (void*)getActor2WorldQ__4BodyCFv, (void*)setActor2WorldP__4BodyFRC6NxVec3, (void*)setActor2WorldQ__4BodyFRC6NxQuat,
    (void*)setActor2WorldPQ__4BodyFRC6NxVec3RC6NxQuat, (void*)getLinearVelocity__4BodyCFv, (void*)setLinearVelocity__4BodyFRC6NxVec3, (void*)getAngularVelocity__4BodyCFv, (void*)setAngularVelocity__4BodyFRC6NxVec3,
    (void*)addForceAtPos__4BodyFPC6NxVec3PC6NxVec3i, (void*)addSpatialForce__4BodyFPC6NxVec3PC6NxVec3i,
    (void*)getSleepTimer__4BodyCFv, (void*)setSleepTimer__4BodyFf, (void*)isGroupSleeping__4BodyFv,
    (void*)getInverseMass__4BodyCFv, (void*)setInverseMass__4BodyFf, (void*)getInverseInertia__4BodyCFv, (void*)setInverseInertia__4BodyFRC6NxVec3,
    (void*)getBody2ActorP__4BodyCFv, (void*)getBody2ActorQ__4BodyCFv, (void*)setBody2ActorP__4BodyFRC6NxVec3, (void*)setBody2ActorQ__4BodyFRC6NxQuat, (void*)setBody2ActorPQ__4BodyFRC6NxVec3RC6NxQuat,
    (void*)getLinearDamping__9BodyStateCFv, (void*)setLinearDamping__9BodyStateFf,
    (void*)getAngularDamping__9BodyStateCFv, (void*)setAngularDamping__9BodyStateFf,
    (void*)getPublicFlags__9BodyStateCFv, (void*)setPublicFlags__9BodyStateFUi,
    (void*)getSleepLinVelSq__9BodyStateCFv, (void*)setSleepLinVelSq__9BodyStateFf,
    (void*)getSleepAngVelSq__9BodyStateCFv, (void*)setSleepAngVelSq__9BodyStateFf,
    (void*)getMaxAngVelSq__9BodyStateCFv, (void*)setMaxAngVelSq__9BodyStateFf,
    (void*)getSolverIterationCount__9BodyStateCFv, (void*)setSolverIterationCount__9BodyStateFUi,
    (void*)getCCDMotionThreshold__9BodyStateCFv, (void*)setCCDMotionThreshold__9BodyStateFf,
    (void*)setKinematic__4BodyFb, (void*)setKinematicTargetP__4BodyFPC6NxVec3,
    (void*)setKinematicTargetQ__4BodyFPC6NxQuat, (void*)setKinematicTargetPQ__4BodyFPC6NxVec3PC6NxQuat,
    (void*)getId__9BodyStateFv, 0, 0, (void*)observableEvent,
};
