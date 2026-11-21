// Articulation.cpp's classes: the articulation of a joint group and its node tree (ArticulationNode,
// ArticulationMaximal, and the Articulation the group holds its node trees in).
#ifndef PHYSX_ARTICULATION_H
#define PHYSX_ARTICULATION_H

#include "physx/px_types.h"
#include "physx/NxArray.h"
#include "physx/NxUserAllocator.h"

class Body; // Body.h
class Joint;         // Joint.h

// A tree of the group's bodies: each node holds a body and the joint to its parent.
class ArticulationNode {
public:
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); }

    ArticulationNode(ArticulationNode* parent, Body* body, Joint* joint);
    virtual ~ArticulationNode();
    virtual void initializeTree();                                                          // empty in the base
    virtual void computeUnconstrainedVels();
    virtual void integratePose();
    virtual void projectPose();
    virtual void processToAxisConstraintsInProjectionOrder(f32);
    virtual void visualize();
    virtual void sleepVelCheck();

  u8 mNodeFlags[4];              // not written by the constructor
  ArticulationNode* mParent;
  ArticulationNode* mFirstChild;
  ArticulationNode* mNextSibling; // the parent's first child before this one
  Body* mBody;
  Joint* mJoint;             // to the parent; projectPose uses its projection
  ArticulationNode* mNewestChild;  // set on the parent to its newest child
  int mChildCount;
  int mDepth;
};

// The maximal-coordinates articulation node; no members of its own.
class ArticulationMaximal : public ArticulationNode {
public:
    ArticulationMaximal(ArticulationNode* parent, Body* body, Joint* joint);
    virtual ~ArticulationMaximal();
    virtual void projectPose();
    virtual void processToAxisConstraintsInProjectionOrder(f32);
};

// The articulation of a joint group, kept by its root body.
class Articulation {
public:
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); }

    Articulation();
    ~Articulation();
    void projectPose();

  NxArray<ArticulationNode*> mNodes; // elements deleted through their destructor; never filled here
  NxArray<ArticulationNode*> mRoots;  // the trees' root nodes
};

#endif
