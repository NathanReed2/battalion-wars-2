// ContactPlaneBox.cpp: a plane against a box.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" bool PxBoxCorners(const NxBox* box, NxVec3* out); // the box's eight corners

// NxPlane::distance(p): p.dot(normal) + d
static inline f32 planeDistanceTo(const NxPlane& plane, const NxVec3& p)
{
    return nxDot(p, plane.normal) + plane.distance;
}

// A contact point record: the point and its separation's magnitude, then by the pair flags an empty material word
// and force slot
static inline void planeAddPoint(ContactStream& contacts, const NxVec3& point, f32 d)
{
    f32 separation = d;
    contacts.mNumPoints++;
    contacts.mStream.Add((const udword*)&point, 3);
    udword bits = IR(separation);
    contacts.mStream.Add(bits & 0x7FFFFFFF);
    contacts.mStream.mEntries[contacts.mPointCountIndex]++;
    if (contacts.mPairFlags & 1) {
        contacts.mStream.Add((udword)0);
    }
    if (contacts.mPairFlags & 0x80) {
        contacts.mStream.Add(0.0f);
    }
}

// A contact: the first one (nb 0) starts the pair record, in the pair's actor order, and one patch with the
// plane's normal (reversed when the shapes are swapped); then the point
static inline void planeAddContact(PlaneShape* plane, Shape* shape, NearPhasePairCache* cache, NxVec3& corner, f32 d,
                                   u32 nb)
{
    udword flags;
    Shape* second;
    bool swapped;
    ContactStream& contacts = cache->mContacts;
    if (nb == 0) {
        Shape* first = shape;
        second = plane;
        swapped = false;
        if (shape->mBody != cache->mActor[0]) {
            first = plane;
            second = shape;
            swapped = true;
        }
        flags = 0;
        flags = flags | (second->mShapeFlags & 0x80) | (first->mShapeFlags & 0x80);
        contacts.mShape0 = first;
        contacts.mPairFlags = flags;
        contacts.mShape1 = second;
        contacts.mStream.Add((udword)first->mNxShape);
        contacts.mStream.Add((udword)second->mNxShape);
        udword patchCountIndex = contacts.mStream.mCurNbEntries;
        contacts.mStream.Add(flags << 16);
        contacts.mPatchCountIndex = patchCountIndex;
        contacts.mStream.mEntries[contacts.mPairCountIndex]++;
        IR(contacts.mLastNormal.x) = 0xFFFFFFFF;
        IR(contacts.mLastNormal.y) = 0xFFFFFFFF;
        IR(contacts.mLastNormal.z) = 0xFFFFFFFF;
        const NxVec3* n;
        NxVec3 reversed;
        if (swapped) {
            assign(reversed, -plane->mPlane.normal.x, -plane->mPlane.normal.y,
                   -plane->mPlane.normal.z);
            n = &reversed;
        } else {
            n = &plane->mPlane.normal;
        }
        contacts.mLastNormal = *n;
        contacts.mStream.Add((const udword*)n, 3);
        udword pointCountIndex = contacts.mStream.mCurNbEntries;
        contacts.mStream.Add((udword)0);
        contacts.mPointCountIndex = pointCountIndex;
        contacts.mStream.mEntries[contacts.mPatchCountIndex]++;
    }
    planeAddPoint(contacts, corner, d);
}

// a box touching or below a plane: one of its corners on or under it
extern "C" bool intersectPlaneBox__FRC7NxPlaneRC5NxBox(const NxPlane* plane, const NxBox* box)
{
    NxVec3 corners[8];
    PxBoxCorners(box, corners);
    for (u32 i = 0; i < 8; i++) {
        if (planeDistanceTo(*plane, corners[i]) <= 0.0f) {
            return true;
        }
    }
    return false;
}

// a plane shape against a box shape: one of the box's corners on or under the plane
extern "C" bool triggerPlaneBox(PlaneShape* plane, Shape* shape)
{
    BoxShape* box = static_cast<BoxShape*>(shape);
    for (int x = -1; x <= 1; x += 2) {
        for (int y = -1; y <= 1; y += 2) {
            for (int z = -1; z <= 1; z += 2) {
                NxVec3 corner;
                vertex2World__8BoxShapeCFiiiR6NxVec3(box, x, y, z, &corner);
                if (planeDistanceTo(plane->mPlane, corner) <= 0.0f) {
                    return true;
                }
            }
        }
    }
    return false;
}

// a plane shape's contacts with a box shape: the box's corners on or under the plane, at most 6,
// written to the pair's stream as one pair and one patch, each corner's separation as its magnitude
extern "C" void contactPlaneBox(PlaneShape* plane, Shape* shape, NearPhasePairCache* cache)
{
    BoxShape* box = static_cast<BoxShape*>(shape);
    int x;
    int y;
    int z;
    u32 nb = 0;
    for (x = -1; x <= 1; x += 2) {
        for (y = -1; y <= 1; y += 2) {
            for (z = -1; z <= 1; z += 2) {
                NxVec3 corner;
                vertex2World__8BoxShapeCFiiiR6NxVec3(box, x, y, z, &corner);
                f32 d = planeDistanceTo(plane->mPlane, corner);
                if (d <= 0.0f) {
                    planeAddContact(plane, shape, cache, corner, d, nb);
                    if (++nb >= 6) {
                        return;
                    }
                }
            }
        }
    }
}
