// IceOctreeQueries: the octree's plane culling (TestAgainstPlanes).

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

// Every object of the cell index and its children.
void octreeCollectSubtree(udword index, udword nbCells, OctreeCell* cells, IceCore::ContainerSizeT& objects)
{
    if (index >= nbCells) {
        return;
    }
    OctreeCell* cell = &cells[index];
    if (!cell->mNbObjects) {
        return;
    }
    cell->Dump(objects);
    for (udword i = 1; i <= 8; i++) {
        octreeCollectSubtree(index * 8 + i, nbCells, cells, objects);
    }
}

// What TestAgainstPlanes carries down the cells.
struct sPxOctreeCullQuery {
  udword mNbCells;
  OctreeCell* mCells;
  IceCore::ContainerSizeT* mCut;
  IceCore::ContainerSizeT* mInside;
  const Plane* mPlanes;
};

// Cells outside a plane are skipped, cells inside every plane of clipMask give all their objects to mInside, the
// others give theirs to mCut and test their children against the planes they cross.
// The crossed planes go to their own local (OPCODE's OutClipMask).
void octreeCullCell(udword index, udword clipMask, sPxOctreeCullQuery& cull)
{
    if (index >= cull.mNbCells) {
        return;
    }
    OctreeCell* cell = &cull.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    udword outClipMask;
    if (!planesAABBOverlap(cell->mBox, outClipMask, clipMask, cull.mPlanes)) {
        return;
    }
    if (!outClipMask) {
        octreeCollectSubtree(index, cull.mNbCells, cull.mCells, *cull.mInside);
        return;
    }
    cell->Dump(*cull.mCut);
    for (udword i = 1; i <= 8; i++) {
        octreeCullCell(index * 8 + i, outClipMask, cull);
    }
}

void LinearLooseOctree::TestAgainstPlanes(const Plane* planes, udword nbPlanes, IceCore::ContainerSizeT& cut,
                                          IceCore::ContainerSizeT& inside)
{
    sPxOctreeCullQuery cull;
    cull.mNbCells = mNbCells;
    cull.mCells = mCells;
    cull.mCut = &cut;
    cull.mInside = &inside;
    cull.mPlanes = planes;
    octreeCullCell(0, (1 << nbPlanes) - 1, cull);
}
