// IceDynamicPruner2: OPCODE's DynamicPruner2, the static pruner refitted before every query.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// ---- DynamicPruner2 ----

DynamicPruner2::DynamicPruner2() {}

DynamicPruner2::~DynamicPruner2() {}

void DynamicPruner2::Commit()
{
    StaticPruner::Commit();
    Refit();
}

bool DynamicPruner2::UpdateObject(Prunable& object)
{
    GetWorldAABB(object);
    mSignature.mUpdateCount++;
    return true;
}

bool DynamicPruner2::Cull(sPxPruningTemps& temps, CulledObjects& objects, const Plane* planes, udword nbPlanes,
                          udword flags, udword groups)
{
    Refit();
    return StaticPruner::Cull(temps, objects, planes, nbPlanes, flags, groups);
}

bool DynamicPruner2::Stab(sPxPruningTemps& temps, PrunedObjects& objects, const Ray& ray, f32 maxDist, bool firstContact,
                          udword groups)
{
    Refit();
    return StaticPruner::Stab(temps, objects, ray, maxDist, firstContact, groups);
}

bool DynamicPruner2::Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const Ray& ray, f32 maxDist,
                          udword groups)
{
    Refit();
    return StaticPruner::Stab(temps, callback, userData, ray, maxDist, groups);
}

bool DynamicPruner2::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const Sphere& sphere, bool firstContact,
                             udword groups)
{
    Refit();
    return StaticPruner::Overlap(temps, objects, sphere, firstContact, groups);
}

bool DynamicPruner2::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const AABB& box, bool firstContact, udword groups)
{
    Refit();
    return StaticPruner::Overlap(temps, objects, box, firstContact, groups);
}

bool DynamicPruner2::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const OBB& box, bool firstContact, udword groups)
{
    Refit();
    return StaticPruner::Overlap(temps, objects, box, firstContact, groups);
}

bool DynamicPruner2::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const LSS& capsule, bool firstContact,
                             udword groups)
{
    Refit();
    return StaticPruner::Overlap(temps, objects, capsule, firstContact, groups);
}

void DynamicPruner2::Refit()
{
    udword nb = mNbObjects + mNbSingleObjects;
    if (!nb) {
        return;
    }

    AABBTreeOfAABBsBuilder builder;
    builder.mNbPrimitives = nb;
    builder.mAABBArray = mWorldBoxes;
    builder.mRules = 2;
    builder.mLimit = 1;

    if (!mAABBTree) {
        BuildAABBTree();
    }
    mAABBTree->Refit(&builder);
}
