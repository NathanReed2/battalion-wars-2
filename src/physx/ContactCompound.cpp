// ContactCompound.cpp: a shape against a compound's children, and two compounds.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" void findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(CompoundShapeCore* group, Shape* shape, void* c, void* d);
extern CollisionMap gCollisionMap; // PhysicsSDK.cpp

// The SDK's NxBounds3 inlines (getCenter / getExtents) writing through the reference: the sums stay stored
static inline void boundsCenterOf(const NxBounds3& b, NxVec3& center)
{
    center.x = b.min.x + b.max.x;
    center.y = b.min.y + b.max.y;
    center.z = b.min.z + b.max.z;
    center.x *= 0.5f;
    center.y *= 0.5f;
    center.z *= 0.5f;
}

static inline void boundsExtentsOf(const NxBounds3& b, NxVec3& extents)
{
    extents.x = b.max.x - b.min.x;
    extents.y = b.max.y - b.min.y;
    extents.z = b.max.z - b.min.z;
    extents.x *= 0.5f;
    extents.y *= 0.5f;
    extents.z *= 0.5f;
}

// A shape's world bounds as an axis-aligned box
static inline void worldBoundsBox(Shape* shape, NxBox& box)
{
    const NxBounds3& bounds = *(const NxBounds3*)&shape->mBoundsMin;
    boundsCenterOf(bounds, box.center);
    boundsExtentsOf(bounds, box.extents);
    box.rotation.id();
}

// The world bounds of two shapes overlap
static inline bool worldBoundsOverlap(const Shape* a, const Shape* b)
{
    if (b->mBoundsMin.x > a->mBoundsMax.x || a->mBoundsMin.x > b->mBoundsMax.x) {
        return false;
    }
    if (b->mBoundsMin.y > a->mBoundsMax.y || a->mBoundsMin.y > b->mBoundsMax.y) {
        return false;
    }
    if (b->mBoundsMin.z > a->mBoundsMax.z || a->mBoundsMin.z > b->mBoundsMax.z) {
        return false;
    }
    return true;
}

extern "C" bool PxBoxBoxOverlap(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

extern "C" f32 segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3(const NxSegment* segment, const NxVec3* center, const NxVec3* extents, const NxMat33* rotation, f32* segmentParam, NxVec3* boxPoint);
extern "C" bool contactSphereBox__FRC8NxSphereRC5NxBox(const NxSphere* sphere, const NxBox* box);

// a shape against every other child of a group: the overlapping pairs whose filter passes go to the pair
// cache
extern "C" void findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(CompoundShapeCore* group, Shape* shape, void* c, void* d)
{
    updateWorldBounds(shape);
    int count = group->getNbShapes();
    Shape** children = group->mChildren.mBegin;
    while (count--) {
        Shape* child = *children++;
        if (shape == child) {
            continue;
        }
        updateWorldBounds(child);
        if (worldBoundsOverlap(shape, child) && needContacts__13NPhaseContextFRC5ShapeRC5Shape(d, child, shape)) {
            shapePairCollide(&gCollisionMap, child, shape, c, d);
        }
    }
}

// the pair the other way round
extern "C" void contactPlaneCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d)
{
    findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(a, shape, c, d);
}

extern "C" void contactSphereCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d)
{
    findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(a, shape, c, d);
}

extern "C" void contactBoxCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d)
{
    findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(a, shape, c, d);
}

extern "C" void contactCapsuleCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d)
{
    findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(a, shape, c, d);
}

extern "C" void contactHeightFieldCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d)
{
    findContactsWithShape__FRC13CompoundShapeRC5ShapeR18NearPhasePairCacheR13NPhaseContext(a, shape, c, d);
}

// two groups: every pair of children of one group with itself, else every child of the first against every child
// of the second; the overlapping pairs whose filter passes go to the pair cache
extern "C" void contactCompoundCompound(Shape* shapeA, Shape* shapeB, void* c, void* d)
{
    CompoundShapeCore* a = static_cast<CompoundShapeCore*>(shapeA);
    CompoundShapeCore* b = static_cast<CompoundShapeCore*>(shapeB);
    u32 countA = a->getNbShapes();
    Shape** childrenA = a->mChildren.mBegin;
    if (a == b) {
        for (u32 i = 0; i < countA; i++) {
            Shape* first = childrenA[i];
            updateWorldBounds(first);
            for (u32 j = i + 1; j < countA; j++) {
                Shape* second = childrenA[j];
                updateWorldBounds(second);
                if (worldBoundsOverlap(first, second) && needContacts__13NPhaseContextFRC5ShapeRC5Shape(d, first, second)) {
                    shapePairCollide(&gCollisionMap, first, second, c, d);
                }
            }
        }
    } else {
        u32 countB = b->getNbShapes();
        Shape** childrenB = b->mChildren.mBegin;
        for (u32 i = 0; i < countA; i++) {
            Shape* first = childrenA[i];
            updateWorldBounds(first);
            for (u32 j = 0; j < countB; j++) {
                Shape* second = childrenB[j];
                updateWorldBounds(second);
                if (worldBoundsOverlap(first, second) && needContacts__13NPhaseContextFRC5ShapeRC5Shape(d, first, second)) {
                    shapePairCollide(&gCollisionMap, first, second, c, d);
                }
            }
        }
    }
}

// a shape whose world bounds are marked stale recomputes them; no contact
extern "C" int triggerPlaneCompound(void* a, Shape* shape)
{
    updateWorldBounds(shape);
    return 0;
}

// a capsule against another shape's world bounds box
extern "C" bool triggerCapsuleCompound(CapsuleShapeCore* capsule, Shape* shape)
{
    f32 radius = capsule->mRadius;
    NxBox box;
    NxSegment segment;
    capsuleWorldSegment(capsule, &segment);
    updateWorldBounds(shape);
    worldBoundsBox(shape, box);
    return segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3(&segment, &box.center, &box.extents, &box.rotation, 0, 0) < radius * radius;
}

extern "C" int triggerMeshCompound(void* a, Shape* shape)
{
    updateWorldBounds(shape);
    return 0;
}

extern "C" int triggerHeightFieldCompound(void* a, Shape* shape)
{
    updateWorldBounds(shape);
    return 0;
}

// a sphere against another shape's world bounds box
extern "C" bool triggerSphereCompound(SphereShape* sphereShape, Shape* shape)
{
    updateWorldBounds(shape);
    NxBox box;
    worldBoundsBox(shape, box);
    NxSphere sphere;
    f32 radius = sphereShape->mRadius;
    sphere.center = sphereShape->mAbsPose.translation;
    sphere.radius = radius;
    return contactSphereBox__FRC8NxSphereRC5NxBox(&sphere, &box);
}

// a box shape against another shape's world bounds box; false for a box with none of the shape flags 0-2
extern "C" bool triggerBoxCompound(BoxShape* self, Shape* shape)
{
    if (self->mShapeFlags & 7) {
        updateWorldBounds(shape);
        NxBox bounds;
        worldBoundsBox(shape, bounds);
        NxBox box;
        box.center = self->mAbsPose.translation;
        box.rotation = self->mAbsPose.rotation;
        box.extents = self->mDimensions;
        return PxBoxBoxOverlap(&bounds.extents, &bounds.center, &bounds.rotation, &box.extents, &box.center, &box.rotation,
                               1);
    }
    return false;
}
