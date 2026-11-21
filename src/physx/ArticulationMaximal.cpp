// ArticulationMaximal.cpp: the maximal-coordinates articulation node.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// Joint::processToAxisConstraints's test of both bodies being fixed
static inline bool jointBodiesFixed(Joint* joint)
{
    return bodiesFixed(joint);
}

ArticulationMaximal::ArticulationMaximal(ArticulationNode* parent, Body* body, Joint* joint)
    : ArticulationNode(parent, body, joint)
{
}

ArticulationMaximal::~ArticulationMaximal()
{
}

void ArticulationMaximal::processToAxisConstraintsInProjectionOrder(f32 dt)
{
    for (ArticulationNode* child = mFirstChild; child != 0; child = child->mNextSibling) {
        child->processToAxisConstraintsInProjectionOrder(dt);
    }
}

void ArticulationMaximal::projectPose()
{
    Joint* joint = mJoint;
    if (joint != 0) {
        if (!jointBodiesFixed(joint) && mJoint->getProjectionMode()) {
            mJoint->projectPose(mBody);
        }
    }
    for (ArticulationNode* child = mFirstChild; child != 0; child = child->mNextSibling) {
        child->projectPose();
    }
}
