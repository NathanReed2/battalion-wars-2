// Articulation.cpp: building a joint group's articulation, the node trees of its bodies.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// NxBodyFlag NX_BF_KINEMATIC (2.2.0 NxBodyDesc.h): a kinematic body is moved by the user, like the world
static const int NX_BF_KINEMATIC = 1 << 7;

// NxErrorCode NXE_DB_INFO (2.2.0 Nx.h)
static const int NXE_DB_INFO = 205;

// One body of the group with the joint the articulation's tree starts
struct BodyRank {
  Body* mBody;
  int mJointCount;
  Joint* mRootJoint; // the last joint to a static or kinematic body
  u32 mScore;        // the sort key, highest first
};

struct BodyRankHigher {
    bool operator()(const BodyRank& a, const BodyRank& b) { return a.mScore > b.mScore; }
};

// No body (the world) or a kinematic one
static inline bool isStaticOrKinematic(Body* body)
{
    return body == 0 || (body->getPublicFlags() & NX_BF_KINEMATIC);
}

static inline Body* otherBody(Joint* joint, Body* body)
{
    return body == joint->mBody[0] ? joint->mBody[1] : joint->mBody[0];
}

void PxReportDebugInfo(int code, const char* file, int line, const char* fmt, ...);
Articulation* buildArticulation(Body* group);
ArticulationNode* buildArticulationTree(Body* root, Joint* rootJoint);
ArticulationNode* buildArticulationTree(ArticulationNode* parent, Body* body, Joint* parentJoint, bool& unused);
ArticulationNode* createArticulationNode(ArticulationNode* parent, Body* body, Joint* joint);

// The box-box contact routine's 3x3, row major
class ROT {
public:
    ROT() {}
    // member by member
    ROT& operator=(const ROT& o)
    {
        m[0][0] = o.m[0][0];
        m[0][1] = o.m[0][1];
        m[0][2] = o.m[0][2];
        m[1][0] = o.m[1][0];
        m[1][1] = o.m[1][1];
        m[1][2] = o.m[1][2];
        m[2][0] = o.m[2][0];
        m[2][1] = o.m[2][1];
        m[2][2] = o.m[2][2];
        return *this;
    }
    ROT(f32 m00, f32 m01, f32 m02, f32 m10, f32 m11, f32 m12, f32 m20, f32 m21, f32 m22)
    {
        m[0][0] = m00;
        m[0][1] = m01;
        m[0][2] = m02;
        m[1][0] = m10;
        m[1][1] = m11;
        m[1][2] = m12;
        m[2][0] = m20;
        m[2][1] = m21;
        m[2][2] = m22;
    }

    // the rows
    ROT(const IceMaths::Point& r0, const IceMaths::Point& r1, const IceMaths::Point& r2)
    {
        m[0][0] = r0.x;
        m[0][1] = r0.y;
        m[0][2] = r0.z;
        m[1][0] = r1.x;
        m[1][1] = r1.y;
        m[1][2] = r1.z;
        m[2][0] = r2.x;
        m[2][1] = r2.y;
        m[2][2] = r2.z;
    }

  f32 m[3][3];
};

// R times v (each row of R against v; ROT's operator family, operator/ above)
static inline IceMaths::PointValue operator*(const ROT& R, const IceMaths::PointValue& v)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[0][1] + v.z * R.m[0][2],
                                v.x * R.m[1][0] + v.y * R.m[1][1] + v.z * R.m[1][2],
                                v.x * R.m[2][0] + v.y * R.m[2][1] + v.z * R.m[2][2]);
}

// v times R (each column of R against v)
static inline IceMaths::PointValue operator*(const IceMaths::Point& v, const ROT& R)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[1][0] + v.z * R.m[2][0],
                                v.x * R.m[0][1] + v.y * R.m[1][1] + v.z * R.m[2][1],
                                v.x * R.m[0][2] + v.y * R.m[1][2] + v.z * R.m[2][2]);
}

void PxReportDebugInfo(int code, const char* file, int line, const char* fmt, ...);
void scoreJoint(Joint* joint, BodyRank* entry);
Articulation* buildArticulation(Body* group);
ArticulationNode* buildArticulationTree(Body* root, Joint* rootJoint);
ArticulationNode* buildArticulationTree(ArticulationNode* parent, Body* body, Joint* parentJoint, bool& unused);
ArticulationNode* createArticulationNode(ArticulationNode* parent, Body* body, Joint* joint);
ROT operator/(const ROT& a, const ROT& b);

void Body::createArticulation()
{
    mInternalFlags &= ~2;
    Articulation* articulation = buildArticulation(this);
    if (articulation == 0) {
        PxReportDebugInfo(NXE_DB_INFO, "Articulation.cpp", 57, "No articulateable joints in group.\n");
    } else {
        mpArticulation = articulation;
    }
}

// the debug build's message; empty here
void PxReportDebugInfo(int code, const char* file, int line, const char* fmt, ...)
{
}

// a joint to a static or kinematic body makes its body a likely root
void scoreJoint(Joint* joint, BodyRank* entry)
{
    Body* other = otherBody(joint, entry->mBody);
    if (isStaticOrKinematic(other)) {
        entry->mScore += 100000;
        if (joint->getProjectionMode()) {
            entry->mScore += 100;
        }
        entry->mRootJoint = joint;
    } else {
        entry->mScore += 1000;
    }
}

int BodyState::getPublicFlags() const
{
    return mBodyFlags;
}

int Joint::getProjectionMode()
{
    return mProjectionMode;
}

// one tree per body not yet in one, best scored bodies first
Articulation* buildArticulation(Body* group)
{
    NxFoundation::NxArraySDK<BodyRank> entries;
    for (Body* body = group; body != 0; body = body->mJointGroup.mNext) {
        body->mInternalFlags &= ~8;
        BodyRank entry;
        entry.mBody = body;
        entry.mScore = 0;
        entry.mJointCount = 0;
        entry.mRootJoint = 0;
        for (Joint* joint = body->mpJointListHead0; joint != 0; joint = joint->mpNextJointOfBody0) {
            scoreJoint(joint, &entry);
        }
        for (Joint* joint = body->mpJointListHead1; joint != 0; joint = joint->mpNextJointOfBody1) {
            scoreJoint(joint, &entry);
        }
        entries.pushBack(entry);
    }

    NxQuickSort<BodyRank, BodyRankHigher>(entries.mBegin, entries.mEnd - 1);

    Articulation* articulation = 0;
    for (BodyRank* entry = entries.mBegin; entry != entries.mEnd; entry++) {
        if (entry->mBody->mInternalFlags & 8) {
            continue;
        }
        ArticulationNode* root = buildArticulationTree(entry->mBody, entry->mRootJoint);
        if (root != 0) {
            if (articulation == 0) {
                articulation = new (2) Articulation();
            }
            articulation->mRoots.pushBack(root);
        }
    }
    return articulation;
}

ArticulationNode* buildArticulationTree(Body* root, Joint* rootJoint)
{
    bool unused = false;
    return buildArticulationTree(0, root, rootJoint, unused);
}

// the body's node, then a child for every joint to a dynamic body not yet in a tree
ArticulationNode* buildArticulationTree(ArticulationNode* parent, Body* body, Joint* parentJoint, bool& unused)
{
    body->mInternalFlags |= 8;
    ArticulationNode* node = createArticulationNode(parent, body, parentJoint);
    Joint* lists[2];
    lists[0] = body->mpJointListHead0;
    lists[1] = body->mpJointListHead1;
    for (u32 i = 0; i < 2; i++) {
        for (Joint* joint = lists[i]; joint != 0; joint = i != 0 ? joint->mpNextJointOfBody1 : joint->mpNextJointOfBody0) {
            if (joint == parentJoint) {
                continue;
            }
            Body* other = otherBody(joint, body);
            if (!isStaticOrKinematic(other) && !(other->mInternalFlags & 8)) {
                buildArticulationTree(node, other, joint, unused);
            }
        }
    }
    return node;
}

Articulation::Articulation()
{
}

Articulation::~Articulation()
{
    for (u32 i = 0; i < (u32)(mRoots.mEnd - mRoots.mBegin); i++) {
        delete mRoots.mBegin[i];
    }
    for (u32 i = 0; i < (u32)(mNodes.mEnd - mNodes.mBegin); i++) {
        delete mNodes.mBegin[i];
    }
}

void Articulation::projectPose()
{
    for (u32 i = 0; i < (u32)(mRoots.mEnd - mRoots.mBegin); i++) {
        mRoots.mBegin[i]->projectPose();
    }
}
