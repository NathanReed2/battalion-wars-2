// Parameters.cpp: the SDK parameters' defaults and limits (initParameters).

#include "physx/NxQuatOps.h"
#include "physx/AxisConstraint.h"
#include "physx/Joint.h"
#include "physx/Material.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxContactStreamIterator.h"
#include "physx/NxShapeInterface.h"
#include "physx/Body.h"
#include "physx/CapsuleShape.h"
#include "physx/NPhaseContext.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/SIP.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "game/net/placement_new.h"
#include "physx/JointRows.h"
#include "physx/JointBodies.h" // isFixed, bodiesFixed
#include "physx/NxVecInline.h"
#include "physx/NxMatInline.h"

// One parameter's default and range
static inline void setParameter(f32* values, f32* minimums, f32* maximums, int i, f32 value, f32 minimum, f32 maximum)
{
    values[i] = value;
    minimums[i] = minimum;
    maximums[i] = maximum;
}

// the SDK's 0x3C parameters' defaults (into second) and ranges, the defaults then copied to the values
extern "C" void initParameters(f32* values, f32* minimums, f32* maximums, f32* second)
{
    setParameter(second, minimums, maximums, 0x00, 0.8f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x01, 0.025f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x02, 0.0225f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x03, 0.0196f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x3B, 0.001f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x3A, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x04, -2.0f, NX_MIN_REAL, 0.0f);
    setParameter(second, minimums, maximums, 0x05, 1.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x06, 1.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x07, 7.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x09, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x0A, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x0B, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x0C, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x0D, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x0E, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x0F, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x10, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x11, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x12, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x13, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x14, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x15, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x16, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x17, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x18, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x19, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x1A, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x1B, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x1C, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x1D, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x1E, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x1F, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x20, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x21, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x22, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x23, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x24, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x25, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x08, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x26, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x27, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x28, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x29, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x2A, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x2B, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x2C, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x2D, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x2E, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x2F, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x30, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x31, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x32, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x33, 0.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x34, 1.0f, 0.0f, 3.402823466e+38f);
    setParameter(second, minimums, maximums, 0x35, 1.0f, 0.0f, 1.0f);
    setParameter(second, minimums, maximums, 0x36, 1.0f, 0.0f, 1.0f);
    setParameter(second, minimums, maximums, 0x37, 0.0f, 0.0f, 1.0f);
    setParameter(second, minimums, maximums, 0x38, 0.0f, 0.0f, 1.0f);
    setParameter(second, minimums, maximums, 0x39, 0.01f, 0.0f, 3.402823466e+38f);
    memcpy(values, second, 0x3C * sizeof(f32));
}
