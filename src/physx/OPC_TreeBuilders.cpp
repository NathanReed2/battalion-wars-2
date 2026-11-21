// OPC_TreeBuilders: AABBTreeOfAABBsBuilder.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

bool AABBTreeOfAABBsBuilder::ComputeGlobalBox(const udword* primitives, udword nbPrims, AABB& globalBox) const
{
    if (!primitives || !nbPrims) {
        return false;
    }
    globalBox = mAABBArray[primitives[0]];
    for (udword i = 1; i < nbPrims; i++) {
        globalBox.Add(mAABBArray[primitives[i]]);
    }
    return true;
}

f32 AABBTreeOfAABBsBuilder::GetSplittingValue(udword index, udword axis) const
{
    return mAABBArray[index].GetCenter(axis);
}
