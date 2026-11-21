// PhysicsSDK.cpp: the core SDK object class PhysicsSDK and the ICE allocator IceAllocator (IceCore.h), which
// forwards to gPxAllocator.
#ifndef PHYSX_PHYSICSSDK_H
#define PHYSX_PHYSICSSDK_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/IceCore.h"
#include "physx/NxUserAllocator.h"

// The SDK parameters (NxParameter): 0x3C table entries; 0x3D is handled before the table
// test (set: entry 1 = -0.5 * value; get: -2 * entry 1).
enum NxParameter {
    NX_CONTINUOUS_CD = 8,        // the bodies' CCD tests
    NX_PARAM_35 = 0x35,          // when nonzero, two shapes whose actors a joint attaches do not collide
    NX_PARAM_36 = 0x36,          // when zero, two shapes that both have flags & 7 get no near-phase test
    NX_PARAM_37 = 0x37,          // setParameter tells the object whether the new value is 1
    NX_PARAMS_NUM_VALUES = 0x3C, // the table size: setParameter / getParameter report anything above
    NX_PARAM_3D = 0x3D           // the alias of entry 1 (scaled by -0.5 / -2)
};

class NxFoundationSDK; // the foundation interface the constructor takes

extern NxVec3 gNxVec3Zero;
extern NxVec3 gNxVec3AxisX;
extern NxVec3 gNxVec3AxisY;
extern NxVec3 gNxVec3AxisZ;
extern f32 gPhysicsParameterValues[0x3C];  // the parameter values (getParameter / setParameter)
extern f32 sPhysicsParameterDefaults[0x3C];  // the defaults
extern f32 gPhysicsParameterMinimums[0x3C];  // the lower bounds setParameter tests (both 0: no range)
extern f32 gPhysicsParameterMaximums[0x3C];  // the upper bounds
extern void* gPhysicsSDK;      // the SDK object
extern NxFoundationSDK* gFoundationSDK; // the foundation
extern IceAllocator gPhysicsSDKAllocator;     // the allocator ICE uses; its vptr is stored by the static initialiser

class NvSceneDesc;   // the core scene description (NvSceneDesc.h)

// PhysicsSDK: size 0x8.
class PhysicsSDK {
public:
    PhysicsSDK(NxFoundationSDK* foundation);
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* p) { gPxAllocator->free(p); }

    virtual void release();
    virtual void setNpPhysicsSDK(u32);
    virtual bool setParameter(NxParameter, f32);
    virtual f32 getParameter(NxParameter) const;
    virtual void* createScene(const NvSceneDesc*, u32, u32, u32);  // the new Scene or null
    virtual void* createHeightField();  // the new HeightField or null
    virtual void memoryReport();  // empty
    virtual bool getHWVersion();
    virtual ~PhysicsSDK();

  u32 mNpPhysicsSDK;  // 0 in the constructor and the destructor
};

typedef PhysicsSDK NvPhysicsSDK; // the name the Np side uses

#endif
