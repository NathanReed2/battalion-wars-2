// PhysicsSDK.cpp: the core SDK object, the function that creates it with the foundation's allocator, the ICE
// allocator over that allocator and the unit's globals: the axes, the object, the identity matrix and the
// parameter tables.

#include "physx/PhysicsSDK.h"
#include "physx/FoundationSDK.h"
#include "physx/HeightField.h"
#include "physx/IceCore.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxMatInline.h"
#include "physx/NxVec3.h"
#include "physx/NxFoundationSDK.h"
#include "physx/CollisionMap.h"
#include "physx/Scene.h"
#include "physx/px_types.h"

extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp
extern "C" void initParameters(f32* values, f32* minimums, f32* maximums, f32* second); // Joint.cpp: the tables' defaults
extern "C" void update__12CollisionMapFb(CollisionMap* object, bool on); // empty
extern "C" void SetAllocator(IceAllocator* allocator); // IceContainer.cpp: installs the ICE allocator
extern "C" void ReleasePruningSorters__Fv();                         // empty
void ReleaseSignatureManager();                        // IceContainer.cpp

NxVec3 gNxVec3Zero(0.0f, 0.0f, 0.0f);
NxVec3 gNxVec3AxisX(1.0f, 0.0f, 0.0f);
NxVec3 gNxVec3AxisY(0.0f, 1.0f, 0.0f);
NxVec3 gNxVec3AxisZ(0.0f, 0.0f, 1.0f);
CollisionMap gCollisionMap;
NxMat33 gNxMat33Identity(NX_IDENTITY_MATRIX);    // the identity
f32 gPhysicsParameterValues[0x3C];
f32 sPhysicsParameterDefaults[0x3C];
f32 gPhysicsParameterMinimums[0x3C];
f32 gPhysicsParameterMaximums[0x3C];

void* gPhysicsSDK;
NxFoundationSDK* gFoundationSDK;
IceAllocator gPhysicsSDKAllocator;

PhysicsSDK::PhysicsSDK(NxFoundationSDK* foundation)
{
    gPhysicsSDK = this;
    gFoundationSDK = foundation;
    initParameters(gPhysicsParameterValues, gPhysicsParameterMinimums, gPhysicsParameterMaximums, sPhysicsParameterDefaults);
    mNpPhysicsSDK = 0;
}

PhysicsSDK::~PhysicsSDK()
{
    mNpPhysicsSDK = 0;
    ReleaseSignatureManager();
    ReleasePruningSorters__Fv();
    gPhysicsSDK = 0;
}

// 0x3D sets entry 1 to -0.5 times the value; out of the table, or outside a range the bounds give, reports
// the value and keeps the old one
bool PhysicsSDK::setParameter(NxParameter parameter, f32 value)
{
    if (parameter == NX_PARAM_3D) {
        parameter = (NxParameter)1;
        value = -0.5f * value;
    }
    if (parameter >= NX_PARAMS_NUM_VALUES) {
        PxReportError(1, "PhysicsSDK.cpp", 0x15B, 0, "setParameter: parameter value out of range.");
        return false;
    }
    if (gPhysicsParameterMinimums[parameter] == 0.0f && gPhysicsParameterMaximums[parameter] == 0.0f) {
        gPhysicsParameterValues[parameter] = value;
        return true;
    }
    if (gPhysicsParameterMinimums[parameter] <= value && value <= gPhysicsParameterMaximums[parameter]) {
        gPhysicsParameterValues[parameter] = value;
        if (parameter == NX_PARAM_37) {
            update__12CollisionMapFb(&gCollisionMap, 1.0f == gPhysicsParameterValues[parameter]);
        }
    } else {
        PxReportError(1, "PhysicsSDK.cpp", 0x176, 0, "setParameter: parameter value out of range.");
        return false;
    }
    return true;
}

f32 PhysicsSDK::getParameter(NxParameter parameter) const
{
    if (parameter == NX_PARAM_3D) {
        return -2.0f * gPhysicsParameterValues[1];
    }
    if (parameter < NX_PARAMS_NUM_VALUES) {
        return gPhysicsParameterValues[parameter];
    }
    PxReportError(1, "PhysicsSDK.cpp", 0x188, 0, "getParameter: param is not an enum.");
    return 0.0f;
}

void PhysicsSDK::release()
{
    delete this;
}

void PhysicsSDK::setNpPhysicsSDK(u32 value)
{
    mNpPhysicsSDK = value;
}

// the SDK object over the foundation: the foundation object, the allocator it hands out, the ICE allocator
// over it, then the object (8 bytes, type 0x22)
extern "C" PhysicsSDK* NxCreateCoreSDK(NxFoundationSDK* foundation)
{
    gFoundationSDK = (NxFoundationSDK*)foundation;
    gPxFoundationSDK = static_cast<NxFoundation::FoundationSDK*>(foundation);
    gPxAllocator = foundation->getAllocator();
    gPhysicsSDKAllocator.mpUserAllocator = gPxAllocator;
    SetAllocator(&gPhysicsSDKAllocator);
    return new (0x22) PhysicsSDK((NxFoundationSDK*)foundation);
}

// a new scene (type 0x24) from the description
void* PhysicsSDK::createScene(const NvSceneDesc* desc, u32, u32, u32)
{
    void* memory = gPxAllocator->malloc(0x3DC, 0x24);
    return new (memory) Scene(desc);
}

// a new height field (type 0x2D)
void* PhysicsSDK::createHeightField()
{
    return new (0x2D) HeightField;
}

void PhysicsSDK::memoryReport()
{
}

bool PhysicsSDK::getHWVersion()
{
    return false;
}

// The ICE allocator's members
// the ICE memory types 0 .. 0x49 are the allocator's types 0xFE .. 0x147 (13 has none: 0)
inline void* IceAllocator::malloc(unsigned long size, IceCore::MemoryType type)
{
    int id = 0;
    switch (type) {
    case 0: id = 0xFE; break;
    case 1: id = 0xFF; break;
    case 2: id = 0x100; break;
    case 3: id = 0x101; break;
    case 4: id = 0x102; break;
    case 5: id = 0x103; break;
    case 6: id = 0x104; break;
    case 7: id = 0x105; break;
    case 8: id = 0x106; break;
    case 9: id = 0x107; break;
    case 10: id = 0x108; break;
    case 11: id = 0x109; break;
    case 12: id = 0x10A; break;
    case 14: id = 0x10B; break;
    case 15: id = 0x10C; break;
    case 16: id = 0x10D; break;
    case 17: id = 0x10E; break;
    case 18: id = 0x10F; break;
    case 19: id = 0x110; break;
    case 20: id = 0x111; break;
    case 21: id = 0x112; break;
    case 22: id = 0x113; break;
    case 23: id = 0x114; break;
    case 24: id = 0x115; break;
    case 25: id = 0x116; break;
    case 26: id = 0x117; break;
    case 27: id = 0x118; break;
    case 28: id = 0x119; break;
    case 29: id = 0x11A; break;
    case 30: id = 0x11B; break;
    case 31: id = 0x11C; break;
    case 32: id = 0x11D; break;
    case 33: id = 0x11E; break;
    case 34: id = 0x11F; break;
    case 35: id = 0x120; break;
    case 36: id = 0x121; break;
    case 37: id = 0x122; break;
    case 38: id = 0x123; break;
    case 39: id = 0x124; break;
    case 40: id = 0x125; break;
    case 41: id = 0x126; break;
    case 42: id = 0x127; break;
    case 43: id = 0x128; break;
    case 44: id = 0x129; break;
    case 45: id = 0x12A; break;
    case 46: id = 0x12B; break;
    case 47: id = 0x12C; break;
    case 48: id = 0x12D; break;
    case 49: id = 0x12E; break;
    case 50: id = 0x12F; break;
    case 51: id = 0x130; break;
    case 52: id = 0x131; break;
    case 53: id = 0x132; break;
    case 54: id = 0x133; break;
    case 55: id = 0x134; break;
    case 56: id = 0x135; break;
    case 57: id = 0x136; break;
    case 58: id = 0x137; break;
    case 59: id = 0x138; break;
    case 60: id = 0x139; break;
    case 61: id = 0x13A; break;
    case 62: id = 0x13B; break;
    case 63: id = 0x13C; break;
    case 64: id = 0x13D; break;
    case 65: id = 0x13E; break;
    case 66: id = 0x13F; break;
    case 67: id = 0x140; break;
    case 68: id = 0x141; break;
    case 69: id = 0x142; break;
    case 70: id = 0x143; break;
    case 71: id = 0x144; break;
    case 72: id = 0x145; break;
    case 73: id = 0x146; break;
    }
    return gPxAllocator->malloc(size, id);
}

inline void* IceAllocator::realloc(void* memory, unsigned long size)
{
    return gPxAllocator->realloc(memory, size);
}

inline void IceAllocator::free(void* memory)
{
    gPxAllocator->free(memory);
}
