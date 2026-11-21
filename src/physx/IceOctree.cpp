// IceOctree: OPCODE's loose octree and the octree's two Prunable callbacks.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// ---- LinearLooseOctree ----

OctreeObject::OctreeObject()
    : mOwner(0), mPrev(0), mNext(0), mCell(0)
{
}

OctreeObject::~OctreeObject() {}

LinearLooseOctree::LinearLooseOctree()
{
    mDepth = 0;
    mGridOffset.Zero();
    mCellSizes[0] = 0.0f;
    mNbCells = 0;
    mCells = 0;
}

LinearLooseOctree::~LinearLooseOctree()
{
    Release();
}

bool LinearLooseOctree::Release()
{
    if (mCells) {
        delete[] mCells;
        mCells = 0;
    }
    mNbCells = 0;
    return true;
}

// The cell's box, then its eight children's: each one octant of it.
void LinearLooseOctree::_InitCell(udword index, const AABB& box)
{
    if (index >= mNbCells) {
        return;
    }
    mCells[index].mBox = box;

    PointValue center;
    center = __ml__Q28IceMaths5PointCFf(pointOf(__pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(&box.mMax, box.mMin)), 0.5f);
    PointValue unused; // the center is computed twice
    unused = __ml__Q28IceMaths5PointCFf(pointOf(__pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(&box.mMax, box.mMin)), 0.5f);

    for (udword i = 1; i <= 8; i++) {
        Point min = box.mMin;
        Point max = box.mMax;
        switch (i) {
        case 1:
            max.x = center.x;
            max.y = center.y;
            max.z = center.z;
            break;
        case 2:
            max.x = center.x;
            max.y = center.y;
            min.z = center.z;
            break;
        case 3:
            max.x = center.x;
            min.y = center.y;
            max.z = center.z;
            break;
        case 4:
            max.x = center.x;
            min.y = center.y;
            min.z = center.z;
            break;
        case 5:
            min.x = center.x;
            max.y = center.y;
            max.z = center.z;
            break;
        case 6:
            min.x = center.x;
            max.y = center.y;
            min.z = center.z;
            break;
        case 7:
            min.x = center.x;
            min.y = center.y;
            max.z = center.z;
            break;
        case 8:
            min.x = center.x;
            min.y = center.y;
            min.z = center.z;
            break;
        }
        AABB child;
        child.SetMinMax(min, max);
        _InitCell(index * 8 + i, child);
    }
}

bool LinearLooseOctree::Walk(OctreeWalkCallback callback, void* userData) const
{
    if (!callback) {
        return false;
    }
    _Walk(0, 0, callback, userData);
    return true;
}

void LinearLooseOctree::_Walk(udword index, OctreeCell* parent, OctreeWalkCallback callback, void* userData) const
{
    if (index >= mNbCells) {
        return;
    }
    OctreeCell* cell = &mCells[index];
    if (!callback(parent, cell, userData)) {
        return;
    }
    for (udword i = 1; i <= 8; i++) {
        _Walk(index * 8 + i, cell, callback, userData);
    }
}

static bool LoosenCell(OctreeCell* parent, OctreeCell* current, void* userData);

bool LinearLooseOctree::Init(udword depth, const AABB& box)
{
    Release();

    udword width = 2 << depth;
    mDepth = depth;
    mBox = box;
    mNbCells = (width * width * width - 1) / 7; // a full octree of depth + 1 levels
    mCells = new (IceCore::MEMORY_UNK_13) OctreeCell[mNbCells];
    if (!mCells) {
        return false;
    }

    AABB cube;
    f32 size = 2.0f * box.MakeCube(cube);
    mCellSizes[0] = size;
    mCellSizes[1] = size / 2.0f;
    mCellSizes[2] = size / 4.0f;
    mCellSizes[3] = size / 8.0f;
    mCellSizes[4] = size / 16.0f;
    mCellSizes[5] = size / 32.0f;
    mCellSizes[6] = size / 64.0f;
    mCellSizes[7] = size / 128.0f;
    mGridOffset = cube.mMin;
    mGridOffset.x = -mGridOffset.x;
    mGridOffset.y = -mGridOffset.y;
    mGridOffset.z = -mGridOffset.z;

    _InitCell(0, cube);
    Walk(LoosenCell, 0);
    return true;
}

// Walk callback of Init: doubles every cell's extents (the loose bounds).
static bool LoosenCell(OctreeCell* parent, OctreeCell* current, void* userData)
{
    if (current) {
        Point center, extents;
        current->mBox.GetCenter(center);
        current->mBox.GetExtents(extents);
        current->mBox.SetCenterExtents(center, extents * 2.0f);
    }
    return true;
}

// The cell box holds the whole box (ICE's box.IsInside(cell), through GetMin / GetMax).
inline BOOL octreeCellHolds(const AABB& cell, const AABB& box)
{
    if (cell.GetMin(0) > box.GetMin(0)) {
        return FALSE;
    }
    if (cell.GetMin(1) > box.GetMin(1)) {
        return FALSE;
    }
    if (cell.GetMin(2) > box.GetMin(2)) {
        return FALSE;
    }
    if (cell.GetMax(0) < box.GetMax(0)) {
        return FALSE;
    }
    if (cell.GetMax(1) < box.GetMax(1)) {
        return FALSE;
    }
    if (cell.GetMax(2) < box.GetMax(2)) {
        return FALSE;
    }
    return TRUE;
}

// The point lies in the box.

inline BOOL octreeBoxHoldsPoint(const AABB& box, const Point& p)
{
    if (p.x > box.GetMax(0) || p.x < box.GetMin(0)) {
        return FALSE;
    }
    if (p.y > box.GetMax(1) || p.y < box.GetMin(1)) {
        return FALSE;
    }
    if (p.z > box.GetMax(2) || p.z < box.GetMin(2)) {
        return FALSE;
    }
    return TRUE;
}

extern "C" double log(double x);

// Set by every Prunable's constructor (IcePrunable)
PrunableMatrixCallback gOctreeMatrixCallback;
PrunableSphereCallback gOctreeSphereCallback;

// Links the object into the smallest cell whose loose box holds it: the level from its radius, the cell of that
// level from its center (the three cell coordinates bit-interleaved), then one of the eight children if it fits.
// the octree level whose cells are the size of a sphere of this radius: log2(size / diameter)
static inline udword octreeLevel(f32 size, f32 radius) { return (udword)(1.442695f * (f32)log(size / (2.0f * radius))); }

// the three cell coordinates bit-interleaved: x the high bit of each triple, z the low one
static inline udword octreeInterleave(udword x, udword y, udword z, udword level)
{
    udword index = 0;
    for (udword i = 0; i < level; i++) {
        udword mask = 1 << i;
        index |= ((z & mask) >> i) << (i * 3) | ((y & mask) >> i) << (i * 3 + 1) | ((x & mask) >> i) << (i * 3 + 2);
    }
    return index;
}

bool LinearLooseOctree::AddObject(OctreeObject& object, const AABB* box)
{
    Sphere sphere;
    AABB tmp;
    if (box) {
        sphere.mRadius = 0.5f * (box->mMax.x - box->mMin.x);
        box->GetCenter(sphere.mCenter);
    } else {
        if (gOctreeSphereCallback) {
            gOctreeSphereCallback(object.mOwner, sphere);
        }
        Point extents(sphere.mRadius, sphere.mRadius, sphere.mRadius);
        tmp.SetCenterExtents(sphere.mCenter, extents);
        box = &tmp;
    }

    if (sphere.mRadius > mCellSizes[1]) {
        object.mCell = 0;
        object.mPrev = 0;
        object.mNext = 0;
        return false;
    }
    if (!octreeBoxHoldsPoint(mBox, sphere.mCenter)) {
        object.mCell = 0;
        object.mPrev = 0;
        object.mNext = 0;
        return false;
    }

    udword offset;
    udword level = octreeLevel(mCellSizes[0], sphere.mRadius);
    if (level > mDepth) {
        level = mDepth;
    }
    if (!level) {
        offset = 0;
    } else {
        udword width = 2 << (level - 1);
        offset = (width * width * width - 1) / 7;
    }

    f32 scale = (f32)(udword)(1 << level) / mCellSizes[0];
    udword x = (udword)(scale * (mGridOffset.x + sphere.mCenter.x));
    udword y = (udword)(scale * (mGridOffset.y + sphere.mCenter.y));
    udword z = (udword)(scale * (mGridOffset.z + sphere.mCenter.z));
    udword index = octreeInterleave(x, y, z, level);
    index += offset;
    udword child = index * 8 + 1;
    udword cellIndex = index;
    for (udword i = 0; i < 8; i++, child++) {
        if (child < mNbCells && octreeCellHolds(mCells[(int)child].mBox, *box)) {
            cellIndex = child;
            break;
        }
    }

    udword c = cellIndex;
    while (c) {
        mCells[c].mNbObjects++;
        c--;
        c >>= 3;
    }
    mCells[0].mNbObjects++;

    OctreeCell* cell = &mCells[cellIndex];
    if (!cell->mFirst) {
        cell->mFirst = &object;
        object.mCell = cell;
        object.mPrev = 0;
        object.mNext = 0;
    } else {
        object.mCell = cell;
        object.mPrev = 0;
        object.mNext = cell->mFirst;
        cell->mFirst->mPrev = &object;
        cell->mFirst = &object;
    }
    return true;
}

bool LinearLooseOctree::RemoveObject(OctreeObject& object)
{
    if (!object.mCell) {
        return false;
    }
    udword c = ((udword)object.mCell - (udword)mCells) / sizeof(OctreeCell);
    while (c) {
        mCells[c].mNbObjects--;
        c--;
        c >>= 3;
    }
    mCells[0].mNbObjects--;

    if (object.mPrev) {
        object.mPrev->mNext = object.mNext;
    }
    if (object.mNext) {
        object.mNext->mPrev = object.mPrev;
    }
    if (object.mCell->mFirst == &object) {
        object.mCell->mFirst = object.mPrev ? object.mPrev : object.mNext;
    }
    return true;
}

// Moves the object only when its box left its cell.
bool LinearLooseOctree::UpdateObject(OctreeObject& object)
{
    const AABB* newBox = 0;
    if (object.mCell) {
        Sphere sphere;
        if (gOctreeSphereCallback) {
            gOctreeSphereCallback(object.mOwner, sphere);
        }
        AABB box;
        Point extents(sphere.mRadius, sphere.mRadius, sphere.mRadius);
        box.SetCenterExtents(sphere.mCenter, extents);
        if (octreeCellHolds(object.mCell->mBox, box)) {
            return false;
        }
        RemoveObject(object);
        newBox = &box;
    }
    return AddObject(object, newBox);
}
