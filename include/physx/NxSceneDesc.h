// The scene description (the argument of the SDK's createScene and of the scene's saveToDesc): the scene keeps
// a copy, which its loader copies in member by member and saveToDesc copies out.
#ifndef PHYSX_NXSCENEDESC_H
#define PHYSX_NXSCENEDESC_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"

class NxBounds3;

// The limits record: five words, the first the actor count the scene's actor list is reserved for
class NxSceneLimits {
public:
    NxSceneLimits()
        : maxNbActors(0), maxNbBodies(0), maxNbStaticShapes(0), maxNbDynamicShapes(0), maxNbJoints(0)
    {
    }
  u32 maxNbActors;
  u32 maxNbBodies;
  u32 maxNbStaticShapes;
  u32 maxNbDynamicShapes;
  u32 maxNbJoints;
};

class NxSceneDesc {
public:
    NxSceneDesc()
    {
        gravity.x = gravity.y = gravity.z = 0.0f;
        userNotify = 0;
        *(volatile u8*)&boundsPlanes = 0; // stored twice
        userTriggerReport = 0;
        userContactReport = 0;
        maxBounds = 0;
        limits = 0;
        simType = 0;
        hwSceneType = 0;
        pipelineSpec = 1;
        groundPlane = 0;
        boundsPlanes = 0;
        userData = 0;
        flags = 4;
        internalThreadCount = 0;
        backgroundThreadCount = 0;
        customScheduler = 0;
        threadMask = 0x55555554;
        backgroundThreadMask = 0x55555554;
    }

  NxVec3 gravity;             // the gravity
  void* userNotify;              // the joint-break notify object
  void* userTriggerReport;              // the user trigger report
  void* userContactReport;              // the user contact report
  f32 maxTimestep;                // the step (0.1 in the scene constructor)
  u32 maxIter;                // the step count limit (10)
  int timeStepMethod;                // the step method; executeScene compares it with 1
  NxBounds3* maxBounds;         // the bounds whose six face planes makes into actors
  NxSceneLimits* limits;    // the limits record; null: none
  u32 simType;
  u32 hwSceneType;
  u32 pipelineSpec;
  u8 groundPlane;                 // the loader adds a plane actor (ground plane)
  u8 boundsPlanes;                 // the loader adds the bounds' six plane actors
  u32 flags;                // flags
  u32 internalThreadCount;                // the workers of the first group
  u32 backgroundThreadCount;                // the second group's
  u32 customScheduler;                // zero: pollForWork / pollForBackgroundWork / shutdownWorkerThreads work
  u32 threadMask;                // a bit mask
  u32 backgroundThreadMask;                // the second mask
  u32 userData;                // user data of the scene interface
};

#endif
