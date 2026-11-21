// ArticulationNode.cpp: the articulation tree node.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

ArticulationNode* createArticulationNode(ArticulationNode* parent, Body* body, Joint* joint);

ArticulationNode* createArticulationNode(ArticulationNode* parent, Body* body, Joint* joint);

ArticulationNode* createArticulationNode(ArticulationNode* parent, Body* body, Joint* joint)
{
    return new (3) ArticulationMaximal(parent, body, joint);
}

ArticulationNode::ArticulationNode(ArticulationNode* parent, Body* body, Joint* joint)
    : mBody(body)
    , mJoint(joint)
    , mNewestChild(0)
    , mChildCount(0)
    , mDepth(0)
{
    if (parent != 0) {
        mNextSibling = parent->mFirstChild;
        parent->mNewestChild = this;
        parent->mFirstChild = this;
        mParent = parent;
        parent->mChildCount++;
    } else {
        mParent = 0;
        mNextSibling = 0;
    }
    mFirstChild = 0;
}

ArticulationNode::~ArticulationNode()
{
    ArticulationNode* child = mFirstChild;
    while (child != 0) {
        ArticulationNode* next = child->mNextSibling;
        delete child;
        child = next;
    }
    mParent = 0;
    mFirstChild = 0;
    mNextSibling = 0;
    mBody = 0;
    mJoint = 0;
    mChildCount = 0;
}

void ArticulationNode::initializeTree()
{
}

void ArticulationNode::computeUnconstrainedVels()
{
}

void ArticulationNode::integratePose()
{
}

void ArticulationNode::sleepVelCheck()
{
}

void ArticulationNode::projectPose()
{
}

void ArticulationNode::processToAxisConstraintsInProjectionOrder(f32)
{
}

void ArticulationNode::visualize()
{
}
