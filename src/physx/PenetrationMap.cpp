// PenetrationMap.cpp: none of the penetration map's own functions are used; only the IceCore::Container copies
// remain (ICE's units call them).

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

// IceCore::Container's inlines out of line (called by name)
extern "C" udword GetNbEntries__Q27IceCore9ContainerCFv(const IceCore::Container* self)
{
    return self->mCurNbEntries;
}

extern "C" udword* GetEntries__Q27IceCore9ContainerCFv(const IceCore::Container* self)
{
    return self->GetEntries();
}

extern "C" IceCore::Container* Add__Q27IceCore9ContainerFUi(IceCore::Container* self, udword entry)
{
    if (self->mCurNbEntries == self->mMaxNbEntries) {
        self->Resize(1);
    }
    self->mEntries[self->mCurNbEntries++] = entry;
    return self;
}

extern "C" udword GetEntry__Q27IceCore9ContainerCFUi(const IceCore::Container* self, udword i)
{
    return self->mEntries[i];
}
