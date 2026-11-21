// OPC_PlanesCollider: OPCODE's planes collider.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

PlanesCollider::PlanesCollider()
    : mNbPlanes(0), mPlanes(0)
{
}

extern "C" void __dt__Q28IceMaths5PlaneFv(); // IceMaths::Plane's out-of-line destructor
typedef void* ctor_dtor_ptr;                                   // runtime/NMWException.h
extern "C" void __destroy_new_array(void*, ctor_dtor_ptr);

// The planes are a new[] array of a Plane with an out-of-line destructor (IceMaths.h's Plane has none): the
// array delete is written out.
PlanesCollider::~PlanesCollider()
{
    if (mPlanes) {
        __destroy_new_array(mPlanes, (ctor_dtor_ptr)__dt__Q28IceMaths5PlaneFv);
        mPlanes = 0;
    }
}

const char* PlanesCollider::ValidateSettings()
{
    if ((mFlags & 2) && !(mFlags & 1)) {
        return "Temporal coherence only works with First contact mode!";
    }
    return VolumeCollider::ValidateSettings();
}

HybridPlanesCollider::HybridPlanesCollider() {}

HybridPlanesCollider::~HybridPlanesCollider() {}
