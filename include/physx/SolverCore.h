// SolverCore: the solver bodies' array allocator: arrays of 0x68-byte elements through the SDK allocator, with a
// 0x10-byte header.
#ifndef PHYSX_SOLVERCORE_H
#define PHYSX_SOLVERCORE_H

#include "physx/px_types.h"

class SolverCore {
public:
    virtual ~SolverCore();
    virtual void solve(u32, void*, int, void*, void*, f32); // the second pointer is indexed with stride 0x68
    virtual void* allocAxisConstraints(int); // allocates a count of 0x68-byte elements
    virtual void freeAxisConstraints(void*); // frees an array from allocAxisConstraints / allocSolverBodies
    virtual void* allocSolverBodies(int); // allocates a count of 0x68-byte elements
    virtual void* freeSolverBodies(void*); // destroys an array
    virtual void resetVectorCW(); // empty
    virtual void restoreVectorCW(); // empty
};

#endif
