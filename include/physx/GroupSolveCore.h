// GroupSolveCore: the scene's island solver driver (made by the Scene constructor): it runs the constraint
// solver over the scene's body groups and adds to the scene's statistics.
#ifndef PHYSX_GROUPSOLVECORE_H
#define PHYSX_GROUPSOLVECORE_H

#include "physx/px_types.h"
#include "physx/NxArray.h"

class Scene;          // Scene.h
class SolverCore;  // SolverCore.h
class Body;  // Body.h

class GroupSolveCore {
public:
    virtual void setDt(f32, f32);  // stores the step and its inverse
    virtual void processGroups(NxArray<Body*>*);  // solves the groups of the array (the scene's), adding to the scene's statistics
    virtual ~GroupSolveCore();

  SolverCore* mSolver; // the constraint solver
  void* mNearPhase;  // the scene's near phase
  void* mContext;  // the group solve context, built by the Scene constructor
  Scene* mScene; // its statistics are updated
  f32 mDt;
  f32 mInvDt;
};

#endif
