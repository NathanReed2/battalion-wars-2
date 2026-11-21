// IcePruningEngine: the pruning engine.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

// ---- PruningEngine ----

PruningEngine::PruningEngine()
{
    mbCullPrecise = 0;
    for (udword i = 0; i < 4; i++) {
        mPruners[i] = 0;
    }
    mWorldBox.SetEmpty();
}

PruningEngine::~PruningEngine()
{
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i]) {
            delete mPruners[i];
            mPruners[i] = 0;
        }
    }
}

Pruner* PruningEngine::CreatePruner(int type)
{
    switch (type) {
    case 2:
        return new ((IceCore::MemoryType)0x14) FreePruner;
    case 1:
        return new ((IceCore::MemoryType)0x15) DynamicPruner;
    case 0:
        return new ((IceCore::MemoryType)0x16) StaticPruner;
    case 3:
        return new ((IceCore::MemoryType)0x17) DynamicPruner2;
    }
    return 0;
}

extern "C" bool Init__Q26Opcode13PruningEngineFUiUiQ26Opcode11PruningType(PruningEngine* engine, udword nbFirst, udword nb, udword index)
{
    if (nbFirst && engine->mPruners[0]) {
        engine->mPruners[0]->Init(nbFirst);
    }
    if (nb && engine->mPruners[index]) {
        engine->mPruners[index]->Init(nb);
    }
    return true;
}

bool PruningEngine::AddObject(Prunable& object)
{
    if (object.mHandle != 0xFFFF) {
        return false;
    }
    if (object.mPrunerIndex >= 4) {
        return false;
    }
    if (!mPruners[object.mPrunerIndex]) {
        mPruners[object.mPrunerIndex] = CreatePruner(object.mPrunerIndex);
    }
    if (mWorldBox.IsValid()) {
        mPruners[object.mPrunerIndex]->mWorldBox = mWorldBox;
    }
    mPruners[object.mPrunerIndex]->AddObject(object);
    object.mPruner = mPruners[object.mPrunerIndex];
    return UpdateObject(object);
}

bool PruningEngine::RemoveObject(Prunable& object)
{
    if (object.mHandle == 0xFFFF) {
        return false;
    }
    if (object.mPrunerIndex >= 4) {
        return false;
    }
    Pruner* pruner = mPruners[object.mPrunerIndex];
    if (pruner) {
        return pruner->RemoveObject(object);
    }
    return false;
}

extern "C" void InitSharedArrays__Q26Opcode13PruningEngineFUiPUi(PruningEngine* engine, udword a, udword b)
{
    for (udword i = 0; i < 4; i++) {
        if (engine->mPruners[i]) {
            engine->mPruners[i]->InitSharedArrays(a, b);
        }
    }
}

extern "C" void BuildPruners__Q26Opcode13PruningEngineFv(PruningEngine* engine)
{
    for (udword i = 0; i < 4; i++) {
        if (engine->mPruners[i]) {
            engine->mPruners[i]->Commit();
        }
    }
}

bool PruningEngine::Cull(sPxPruningTemps& temps, CulledObjects& objects, const Plane* planes, udword nbPlanes,
                         int cullFlagged, bool markCrossing, udword prunerMask, udword groups)
{
    if (!planes) {
        return false;
    }
    objects.Reset();

    udword flags = 0;
    if (mbCullPrecise) {
        flags |= 4;
    }
    if (cullFlagged) {
        flags |= 1;
    }
    if (markCrossing) {
        flags |= 2;
    }
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i] && (prunerMask & (1 << i))) {
            mPruners[i]->Cull(temps, objects, planes, nbPlanes, flags, groups);
        }
    }
    return true;
}

bool PruningEngine::Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const Ray& ray,
                         udword prunerMask, f32 maxDist, udword groups)
{
    if (!callback) {
        return false;
    }
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i] && (prunerMask & (1 << i))) {
            mPruners[i]->Stab(temps, callback, userData, ray, maxDist, groups);
        }
    }
    return true;
}

bool PruningEngine::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const Sphere& sphere, udword prunerMask,
                            bool firstContact, udword groups)
{
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i] && (prunerMask & (1 << i))) {
            mPruners[i]->Overlap(temps, objects, sphere, firstContact, groups);
        }
    }
    return true;
}

bool PruningEngine::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const AABB& box, udword prunerMask,
                            bool firstContact, udword groups)
{
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i] && (prunerMask & (1 << i))) {
            mPruners[i]->Overlap(temps, objects, box, firstContact, groups);
        }
    }
    return true;
}

bool PruningEngine::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const OBB& box, udword prunerMask,
                            bool firstContact, udword groups)
{
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i] && (prunerMask & (1 << i))) {
            mPruners[i]->Overlap(temps, objects, box, firstContact, groups);
        }
    }
    return true;
}

bool PruningEngine::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const LSS& capsule, udword prunerMask,
                            bool firstContact, udword groups)
{
    for (udword i = 0; i < 4; i++) {
        if (mPruners[i] && (prunerMask & (1 << i))) {
            mPruners[i]->Overlap(temps, objects, capsule, firstContact, groups);
        }
    }
    return true;
}
