// FPUGuard.cpp: the FPU guard (NxFPUGuard: constructor, destructor, ResetFPU).

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" void setFPUPrecision64();
extern "C" void setFPURoundingChop();

// an FPU guard (NpInternalThread's execute): its word cleared
extern "C" void __ct__10NxFPUGuardFv(u32* guard)
{
    *guard = 0;
}

// the guard's deleting destructor
extern "C" u32* __dt__10NxFPUGuardFv(u32* guard, int flag)
{
    if (guard && flag > 0) {
        operator delete(guard);
    }
    return guard;
}

// the FPU reset when 1.9 does not truncate to 1 (setFPURoundingChop), then setFPUPrecision64 (both empty here)
extern "C" void ResetFPU(u32*)
{
    volatile f32 value = 1.9f;
    volatile int truncated = (int)value;
    if (truncated != 1) {
        setFPURoundingChop();
    }
    setFPUPrecision64();
}
