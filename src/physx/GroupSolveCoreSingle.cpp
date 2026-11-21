// GroupSolveCoreSingle.cpp: the single-threaded group solver.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

class SolverBody;
class Body;

// The group solver's constraint solver
class GroupConstraintSolver {
public:
    virtual ~GroupConstraintSolver() = 0; // the deleting destructor
    virtual void generalSolver(f32 dt, unsigned int iterations, AxisConstraint* rows, unsigned int rowCount,
                               SolverBody* bodies, unsigned int bodyCount) = 0;
    virtual void allocAxisConstraints() = 0;
    virtual void freeAxisConstraints(void* rows) = 0;
    virtual void allocSolverBodies() = 0;
    virtual void freeSolverBodies(void* bodies) = 0;
    virtual void resetVectorCW() = 0; // before the groups
    virtual void restoreVectorCW() = 0; // after them
};

// A group's solver body record: its body
struct sPxGroupSolverBody {
  u8 pad_00[0x3C];
  Body* body;
  u8 pad_40[0x28];
};

// The group solver's context (the near phase's AxisConstraintPool): its solver bodies, its rows and the static
// body (each freed through their solver) and an array; the group solver's destructor runs the three inline
// destructors, the array's first
class GroupSolveBodies {
public:
    ~GroupSolveBodies()
    {
        if (mBodies) {
            mBodySolver->freeSolverBodies(mBodies);
            mBodies = 0;
        }
    }

  sPxGroupSolverBody* mBodies;
  u8 pad_04[4];
  u32 mBodyCount;
  u32 mIterations;
  GroupConstraintSolver* mBodySolver;
};

class GroupSolveRows {
public:
    ~GroupSolveRows()
    {
        if (mStaticBody) {
            mRowSolver->freeSolverBodies(mStaticBody);
            mStaticBody = 0;
        }
        if (mRows) {
            mRowSolver->freeAxisConstraints(mRows);
            mRows = 0;
        }
    }

  void* mStaticBody;
  GroupConstraintSolver* mRowSolver;
  AxisConstraint* mRows;
  u8 pad_20[4];
  u32 mRowCount;
};

class GroupSolveContext : public GroupSolveBodies, public GroupSolveRows {
public:
    static void operator delete(void* block) { gPxAllocator->free(block); }

  NxArray<void*> mArray;
};

extern "C" void addGroupSolverBodies__14SolverBodyPoolFP4Body(GroupSolveContext* context, Body* group); // the group's solver bodies

// The group solver.
class GroupSolveCoreSingle {
public:
    virtual void setDt(f32 dt, f32 invDt);
    virtual void processGroups(NxFoundation::NxArraySDK<Body*>& groups);
    virtual ~GroupSolveCoreSingle();
    static void operator delete(void* block) { gPxAllocator->free(block); }
    void processGroup(GroupSolveContext& context, Body* group, unsigned int& bodies, unsigned int& groupBodies,
                      unsigned int& rows);
    void computeUnconstrainedVels(Body* group);

  GroupConstraintSolver* mSolver;
  NPhaseCore* mNearPhase;
  GroupSolveContext* mContext;
  Scene* mScene;
  f32 mDt;
  f32 mInvDt;
};

// the solver bodies' velocities back to their bodies
static inline void copyVelocitiesBack(GroupSolveContext& context)
{
    for (u32 i = 0; i < context.mBodyCount; i++) {
        context.mBodies[i].body->copySolverVelocities();
    }
}

extern "C" void groupSolveOnRowsBuilt(void*, void*);

// a group's unconstrained velocities, its size counted; for a group with joints or contacts its solver
// bodies and rows (from the near phase core), the rows solved and the velocities copied back to the bodies
void GroupSolveCoreSingle::processGroup(GroupSolveContext& context, Body* group, unsigned int& bodies,
                                        unsigned int& groupBodies, unsigned int& rows)
{
    computeUnconstrainedVels(group);
    Body* body = (Body*)group;
    bodies += body->mConstraintGroup.mBodyCount;
    if (body->mConstraintGroup.mConstraintCount) {
        addGroupSolverBodies__14SolverBodyPoolFP4Body(&context, group);
        context.mRowCount = 0;
        mNearPhase->processGroupToAxisConstraints(*(AxisConstraintPool*)&context, (Body*)group, mDt, mInvDt);
        groupSolveOnRowsBuilt(this, &context);
        groupBodies += context.mBodyCount;
        rows += context.mRowCount;
        if (context.mRowCount) {
            mSolver->generalSolver(mDt, context.mIterations, context.mRows, context.mRowCount,
                                   (SolverBody*)context.mBodies, context.mBodyCount);
            copyVelocitiesBack(context);
        }
    }
}

// each body of the group's chain moved by its forces alone
void GroupSolveCoreSingle::computeUnconstrainedVels(Body* group)
{
    for (Body* body = (Body*)group; body; body = body->mConstraintGroup.mNext) {
        body->computeUnconstrainedVels(mDt, mInvDt);
    }
}

// every group processed between the solver's start and end calls, the counts added to the scene's statistics
void GroupSolveCoreSingle::processGroups(NxFoundation::NxArraySDK<Body*>& groups)
{
    mSolver->resetVectorCW();
    unsigned int bodies = 0;
    unsigned int groupBodies = 0;
    unsigned int rows = 0;
    for (Body** group = groups.mBegin; group != groups.mEnd; group++) {
        processGroup(*mContext, *group, bodies, groupBodies, rows);
    }
    statAdd(mScene->mStats, 4, bodies);
    statAdd(mScene->mStats, 8, groupBodies);
    statAdd(mScene->mStats, 6, rows);
    mSolver->restoreVectorCW();
}
extern "C" void groupSolveOnRowsBuilt(void*, void*) {}

void GroupSolveCoreSingle::setDt(f32 dt, f32 invDt)
{
    mDt = dt;
    mInvDt = invDt;
}

// the group solver's deleting destructor: its table back, the context and the solver deleted
// (the solver through its virtual destructor), then the SDK allocator's free under the flag
GroupSolveCoreSingle::~GroupSolveCoreSingle()
{
    if (mContext) {
        delete mContext;
        mContext = 0;
    }
    if (mSolver) {
        delete mSolver;
        mSolver = 0;
    }
}
