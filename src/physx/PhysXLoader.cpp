// The two entry points the game calls to reach the SDK (creation and the utility library).
#include "physx/NxUserAllocator.h"
#include "physx/NxUserOutputStream.h"

extern "C" void* PxCreatePhysicsSdk(u32, NxUserAllocator*, NxUserOutputStream*, void*); // NpPhysicsSDK.cpp
extern "C" void* PxGetUtilityLibrary(); // NpPhysicsSDK.cpp

void* sPhysXLoaderSdk;
void* sPhysXLoaderUtilLib;

extern "C" void* NxCreatePhysicsSDK(u32 version, NxUserAllocator* allocator, NxUserOutputStream* output, void* desc)
{
    sPhysXLoaderSdk = PxCreatePhysicsSdk(version, allocator, output, desc);
    return sPhysXLoaderSdk;
}

extern "C" void* NxGetUtilLib()
{
    if (sPhysXLoaderUtilLib == 0) {
        sPhysXLoaderUtilLib = PxGetUtilityLibrary();
    }
    return sPhysXLoaderUtilLib;
}
