// OPCODE's box pruning.
#ifndef PHYSX_OPCODEBOXPRUNING_H
#define PHYSX_OPCODEBOXPRUNING_H

#include "physx/IceCore.h"
#include "physx/IceMaths.h"

namespace Opcode {

// The sort axis and the two pruning axes.
struct Axes {
    udword mAxis0;
    udword mAxis1;
    udword mAxis2;
};

// The pairs of the nb boxes that overlap, two indices each into pairs.
bool CompleteBoxPruning(udword nb, const IceMaths::AABB** array, IceCore::Container& pairs, const Axes& axes);

} // namespace Opcode

#endif
