// IcePruner: OPCODE's Pruner base.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

// ---- Pruner ----

Pruner::Pruner()
{
    mWorldBox.SetEmpty();
}

Pruner::~Pruner() {}

bool Pruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const Sphere& sphere, bool firstContact, udword groups)
{
    return false;
}

bool Pruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const AABB& box, bool firstContact, udword groups)
{
    return false;
}

bool Pruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const OBB& box, bool firstContact, udword groups)
{
    return false;
}

bool Pruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const LSS& capsule, bool firstContact, udword groups)
{
    return false;
}

bool Pruner::Stab(sPxPruningTemps& temps, PrunedObjects& objects, const Ray& ray, f32 maxDist, bool firstContact,
                  udword groups)
{
    return false;
}

bool Pruner::Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const Ray& ray, f32 maxDist,
                  udword groups)
{
    return false;
}

bool Pruner::Cull(sPxPruningTemps& temps, CulledObjects& objects, const Plane* planes, udword nbPlanes, udword flags,
                  udword groups)
{
    return false;
}
