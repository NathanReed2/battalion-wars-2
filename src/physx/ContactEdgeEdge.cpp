// ContactEdgeEdge.cpp: EdgeEdgeContact, a moving edge against another (the box-capsule contacts call it twice).

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" IceMaths::Point __ml__8IceMathsFfRCQ28IceMaths5Point(const IceMaths::Point& p, f32 s); // s * p

// ICE's Plane::Distance
static inline f32 planeDistance(const IceMaths::Plane& plane, const IceMaths::Point& p)
{
    return plane.d + (p | plane.n);
}

// ICE's ClosestAxis: the axis of p's largest magnitude (the float bits compared)
static inline udword iceClosestAxis(const IceMaths::Point& p)
{
    const f32* v = &p.x;
    udword m = 0;
    if ((IR(v[1]) & 0x7FFFFFFF) > (IR(v[0]) & 0x7FFFFFFF)) {
        m = 1;
    }
    if ((IR(v[2]) & 0x7FFFFFFF) > (IR(v[m]) & 0x7FFFFFFF)) {
        m = 2;
    }
    return m;
}

// intersectEdgeEdge: the edge (p1, p2) swept along dir against the edge (p3, p4): the plane of the edge and
// dir, the point where (p3, p4) crosses it, its distance along dir back to the edge's line (into *dist), true when that
// point (into *ip) lies between p1 and p2
extern "C" bool EdgeEdgeContact__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRfRQ28IceMaths5Point(const IceMaths::Point* p1, const IceMaths::Point* p2, const IceMaths::Point* dir,
                            const IceMaths::Point* p3, const IceMaths::Point* p4, f32* dist, IceMaths::Point* ip)
{
    IceMaths::Point v1 = *p2 - *p1;
    IceMaths::Plane PL;
    PL.n = __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(v1, *dir);
    iceNormalize(PL.n);
    PL.d = -(PL.n | *p1);
    f32 temp = planeDistance(PL, *p3) * planeDistance(PL, *p4);
    if (temp > 0.0f) {
        return false;
    }
    IceMaths::Point v2 = *p4 - *p3;
    iceNormalize(v2);
    temp = PL.n | v2;
    if (temp == 0.0f) {
        return false;
    }
    *ip = *p3 - v2 * (planeDistance(PL, *p3) / temp);
    udword i, j;
    int axis = iceClosestAxis(PL.n);
    if (axis == 0) {
        i = 1;
        j = 2;
    } else if (axis == 1) {
        i = 0;
        j = 2;
    } else {
        i = 0;
        j = 1;
    }
    *dist = (v1[i] * ((*ip)[j] - (*p1)[j]) - v1[j] * ((*ip)[i] - (*p1)[i])) / (v1[i] * (*dir)[j] - v1[j] * (*dir)[i]);
    if (*dist < 0.0f) {
        return false;
    }
    *ip -= __ml__8IceMathsFfRCQ28IceMaths5Point(*dir, *dist);
    temp = (p1->x - ip->x) * (p2->x - ip->x) + (p1->y - ip->y) * (p2->y - ip->y) + (p1->z - ip->z) * (p2->z - ip->z);
    return temp < 0.0f;
}
