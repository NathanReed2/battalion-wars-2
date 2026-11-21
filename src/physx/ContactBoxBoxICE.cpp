// ContactBoxBoxICE.cpp: box-box contacts.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

extern "C" bool PxBoxBoxOverlap(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);

#ifndef SIGN_BITMASK
#define SIGN_BITMASK 0x80000000 // ICE's IceTypes.h
#endif

// The box-box contact routine's 3x3, row major
class ROT {
public:
    ROT() {}
    // member by member
    ROT& operator=(const ROT& o)
    {
        m[0][0] = o.m[0][0];
        m[0][1] = o.m[0][1];
        m[0][2] = o.m[0][2];
        m[1][0] = o.m[1][0];
        m[1][1] = o.m[1][1];
        m[1][2] = o.m[1][2];
        m[2][0] = o.m[2][0];
        m[2][1] = o.m[2][1];
        m[2][2] = o.m[2][2];
        return *this;
    }
    ROT(f32 m00, f32 m01, f32 m02, f32 m10, f32 m11, f32 m12, f32 m20, f32 m21, f32 m22)
    {
        m[0][0] = m00;
        m[0][1] = m01;
        m[0][2] = m02;
        m[1][0] = m10;
        m[1][1] = m11;
        m[1][2] = m12;
        m[2][0] = m20;
        m[2][1] = m21;
        m[2][2] = m22;
    }

    // the rows
    ROT(const IceMaths::Point& r0, const IceMaths::Point& r1, const IceMaths::Point& r2)
    {
        m[0][0] = r0.x;
        m[0][1] = r0.y;
        m[0][2] = r0.z;
        m[1][0] = r1.x;
        m[1][1] = r1.y;
        m[1][2] = r1.z;
        m[2][0] = r2.x;
        m[2][1] = r2.y;
        m[2][2] = r2.z;
    }

  f32 m[3][3];
};

// A box's pose as the box-box contact routine takes it: the rotation column by column, then the translation
struct MAT {
    MAT() {}
    MAT(const NxMat34& pose)
    {
        R.m[0][0] = pose.rotation.m[0][0];
        R.m[0][1] = pose.rotation.m[1][0];
        R.m[0][2] = pose.rotation.m[2][0];
        R.m[1][0] = pose.rotation.m[0][1];
        R.m[1][1] = pose.rotation.m[1][1];
        R.m[1][2] = pose.rotation.m[2][1];
        R.m[2][0] = pose.rotation.m[0][2];
        R.m[2][1] = pose.rotation.m[1][2];
        R.m[2][2] = pose.rotation.m[2][2];
        t.x = pose.translation.x;
        t.y = pose.translation.y;
        t.z = pose.translation.z;
    }

  ROT R;
  IceMaths::Point t;
};

// A vertex of the second box in the first's face frame: in front of the face plane (x >= 0), and over the face
struct sPxBoxFaceVertex {
  IceMaths::Point p;
  int front;
  int inside;
};

extern "C" f32 IsInYZ__FffPPC10VertexInfo(const IceMaths::Point** quad, f32 y, f32 z);

// The box-box helpers' sums by value as PointValue (Point has a destructor, so a function returning Point is
// never inlined)
template <class A, class B>
static inline IceMaths::PointValue bbAdd(const A& a, const B& b)
{
    return IceMaths::PointValue(a.x + b.x, a.y + b.y, a.z + b.z);
}

template <class A, class B>
static inline IceMaths::PointValue bbSub(const A& a, const B& b)
{
    return IceMaths::PointValue(a.x - b.x, a.y - b.y, a.z - b.z);
}

// R times v (each row of R against v; ROT's operator family, operator/ above)
static inline IceMaths::PointValue operator*(const ROT& R, const IceMaths::PointValue& v)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[0][1] + v.z * R.m[0][2],
                                v.x * R.m[1][0] + v.y * R.m[1][1] + v.z * R.m[1][2],
                                v.x * R.m[2][0] + v.y * R.m[2][1] + v.z * R.m[2][2]);
}

template <class B>
static inline void bbAddIn(IceMaths::Point& a, const B& b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
}

// v times R (each column of R against v)
static inline IceMaths::PointValue operator*(const IceMaths::Point& v, const ROT& R)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[1][0] + v.z * R.m[2][0],
                                v.x * R.m[0][1] + v.y * R.m[1][1] + v.z * R.m[2][1],
                                v.x * R.m[0][2] + v.y * R.m[1][2] + v.z * R.m[2][2]);
}

// A row of R scaled
static inline IceMaths::PointValue bbScale(const f32* row, f32 s)
{
    return IceMaths::PointValue(row[0] * s, row[1] * s, row[2] * s);
}

template <class B>
static inline void bbSubIn(IceMaths::Point& a, const B& b)
{
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
}

#define AIR(x) (IR(x) & 0x7FFFFFFF)     // ICE's (physx/OpcodeHelpers.h)

static inline IceMaths::PointValue bbScale(f32 s, const IceMaths::Point& a)
{
    return IceMaths::PointValue(s * a.x, s * a.y, s * a.z);
}

static inline IceMaths::PointValue bbNeg(const IceMaths::Point& a)
{
    return IceMaths::PointValue(-a.x, -a.y, -a.z);
}

static inline void bbNegate(f32* to, const f32* from)
{
    to[0] = -from[0];
    to[1] = -from[1];
    to[2] = -from[2];
}

static inline f32 bbDot(const f32* a, const IceMaths::Point& b)
{
    return a[0] * b.x + a[1] * b.y + a[2] * b.z;
}

static inline f32 bbDot(const f32* a, const f32* b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// a pair record, in the pair's actor order, and its one patch with the normal (reversed when the shapes are
// swapped)
static inline void boxBeginPairPatch(NearPhasePairCache* cache, Shape* a, Shape* b, const NxVec3& normal)
{
    udword flags;
    Shape* second;
    bool swapped;
    ContactStream& contacts = cache->mContacts;
    Shape* first = a;
    second = b;
    swapped = false;
    if (a->mBody != cache->mActor[0]) {
        first = b;
        second = a;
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
        assign(reversed, -normal.x, -normal.y, -normal.z);
        n = &reversed;
    } else {
        n = &normal;
    }
    contacts.mLastNormal = *n;
    contacts.mStream.Add((const udword*)n, 3);
    udword pointCountIndex = contacts.mStream.mCurNbEntries;
    contacts.mStream.Add((udword)0);
    contacts.mPointCountIndex = pointCountIndex;
    contacts.mStream.mEntries[contacts.mPatchCountIndex]++;
}

ROT operator/(const ROT& a, const ROT& b);
extern "C" int generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3(IceMaths::Point* points, f32* depths, const MAT* a, const MAT* b, const IceMaths::Point* extents, f32 hy, f32 hz);
extern "C" int PxBoxBoxSatContacts(NxVec3* points, f32* depths, NxVec3* normal, const MAT* poseA, const NxVec3* extentsA, const MAT* poseB, const NxVec3* extentsB, u8* code);
extern "C" int ICEtoNX__FP6NxVec3PfP6NxVec3RC6NxVec3RC7NxMat34RC6NxVec3RC7NxMat34RUc(NxVec3* points, f32* depths, NxVec3* normal, const NxVec3* extentsA, const NxMat34* poseA, const NxVec3* extentsB, const NxMat34* poseB, u8* code);
extern "C" void contactBoxBoxICE(BoxShape* a, BoxShape* b, NearPhasePairCache* cache);
extern "C" bool triggerBoxBox(BoxShape* a, BoxShape* b);
extern "C" f32 IsInYZ__FffPPC10VertexInfo(const IceMaths::Point** quad, f32 y, f32 z);

extern const udword sBoxEdgeVertexPairs[24] = { // the box's 12 edges (vertex pairs)
    0, 1, 1, 3, 3, 2, 2, 0, 4, 5, 5, 7, 7, 6, 6, 4, 0, 4, 1, 5, 2, 6, 3, 7,
};
extern const udword sBoxFaceVertexQuads[24] = { // the box's 6 faces (vertex quads)
    0, 1, 3, 2, 1, 5, 7, 3, 5, 4, 6, 7, 4, 0, 2, 6, 2, 3, 7, 6, 0, 4, 5, 1,
};

// two box shapes overlap (as boxes, PxBoxBoxOverlap)
extern "C" bool triggerBoxBox(BoxShape* a, BoxShape* b)
{
    NxBox boxA;
    boxA.center = a->mAbsPose.translation;
    boxA.rotation = a->mAbsPose.rotation;
    boxA.extents = a->mDimensions;
    NxBox boxB;
    boxB.center = b->mAbsPose.translation;
    boxB.rotation = b->mAbsPose.rotation;
    boxB.extents = b->mDimensions;
    return PxBoxBoxOverlap(&boxA.extents, &boxA.center, &boxA.rotation, &boxB.extents, &boxB.center, &boxB.rotation, 1);
}

// a quad's x over (y, z) in the y-z plane: -1 when (y, z) is not strictly inside it (its corners turning
// clockwise), else the corner's x moved along the two edges from corner 0 by the point's projections on them.
// (ICE's IsInYZ)
extern "C" f32 IsInYZ__FffPPC10VertexInfo(const IceMaths::Point** quad, f32 y, f32 z)
{
    f32 y0 = quad[3]->y;
    f32 z0 = quad[3]->z;
    for (int i = 0; i < 4; i++) {
        f32 y1 = quad[i]->y;
        f32 z1 = quad[i]->z;
        if ((y1 - y0) * (z - z0) - (z1 - z0) * (y - y0) >= 0.0f) {
            return -1.0f;
        }
        y0 = y1;
        z0 = z1;
    }
    const NxVec3& p0 = (const NxVec3&)*quad[0];
    f32 dy = y - p0.y;
    f32 dz = z - p0.z;
    f32 x = p0.x;
    NxVec3 e = nxVecMinus((const NxVec3&)*quad[1], p0);
    x += e.x * (dy * e.y + dz * e.z) / nxMagSq(e);
    e = nxVecMinus((const NxVec3&)*quad[3], p0);
    x += e.x * (dy * e.y + dz * e.z) / nxMagSq(e);
    return x;
}

// the contacts of the second box (extents) with the first box's face x = 0 (half sizes hy, hz in y and z),
// both poses given: the second box's vertices in front of the face and over it, its edges where they cross the face's
// sides or its plane over it, the face's corners inside the second box's faces; the points back in the world,
// the depths along the face's normal; the count
extern "C" int generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3(IceMaths::Point* points, f32* depths, const MAT* a, const MAT* b,
                           const IceMaths::Point* extents, f32 hy, f32 hz)
{
    sPxBoxFaceVertex v[8];
    const udword* face;
    int i;
    int n = 0;
    int corners;
    MAT rel;
    rel.R = b->R / a->R;
    rel.t = a->R * bbSub(b->t, a->t);
    const f32* row0 = rel.R.m[0];
    IceMaths::PointValue ax = bbScale(row0, extents->x);
    const f32* row1 = rel.R.m[1];
    IceMaths::PointValue ay = bbScale(row1, extents->y);
    const f32* row2 = rel.R.m[2];
    IceMaths::PointValue az = bbScale(row2, extents->z);
    v[0].p = v[2].p = v[4].p = v[6].p = bbSub(rel.t, ax);
    v[1].p = v[3].p = v[5].p = v[7].p = bbAdd(rel.t, ax);
    IceMaths::PointValue s = bbAdd(ay, az);
    bbSubIn(v[0].p, s);
    bbSubIn(v[1].p, s);
    bbAddIn(v[6].p, s);
    bbAddIn(v[7].p, s);
    s = bbSub(ay, az);
    bbAddIn(v[2].p, s);
    bbAddIn(v[3].p, s);
    bbSubIn(v[4].p, s);
    bbSubIn(v[5].p, s);
    for (int i = 0; i < 8; i++) {
        if (IR(v[i].p.x) & SIGN_BITMASK) {
            v[i].inside = 0;
            v[i].front = 0;
        } else {
            v[i].front = 1;
            if ((IR(v[i].p.y) & 0x7FFFFFFF) <= IR(hy) && (IR(v[i].p.z) & 0x7FFFFFFF) <= IR(hz)) {
                v[i].inside = 1;
                depths[n] = v[i].p.x;
                points[n++] = v[i].p;
            } else {
                v[i].inside = 0;
            }
        }
    }
    const udword* edge = sBoxEdgeVertexPairs;
    const udword* end = edge + 24;
    while (edge != end) {
        const sPxBoxFaceVertex* e0 = &v[*edge++];
        const sPxBoxFaceVertex* e1 = &v[*edge++];
        if (!e0->front && !e1->front) {
            continue;
        }
        if (!e0->inside || !e1->inside) {
            if (e0->p.y > e1->p.y) {
                const sPxBoxFaceVertex* tmp = e0;
                e0 = e1;
                e1 = tmp;
            }
            f32 side = hy;
            if (e0->p.y < side && e1->p.y >= side) {
                f32 k = (side - e0->p.y) / (e1->p.y - e0->p.y);
                f32 z = e0->p.z + k * (e1->p.z - e0->p.z);
                if (fabsf(z) <= hz) {
                    f32 x = e0->p.x + k * (e1->p.x - e0->p.x);
                    if (x >= 0.0f) {
                        depths[n] = x;
                        points[n] = IceMaths::Point(x, side, z);
                        n++;
                    }
                }
            }
            side = -hy;
            if (e0->p.y < side && e1->p.y >= side) {
                f32 k = (side - e0->p.y) / (e1->p.y - e0->p.y);
                f32 z = e0->p.z + k * (e1->p.z - e0->p.z);
                if (fabsf(z) <= hz) {
                    f32 x = e0->p.x + k * (e1->p.x - e0->p.x);
                    if (x >= 0.0f) {
                        depths[n] = x;
                        points[n] = IceMaths::Point(x, side, z);
                        n++;
                    }
                }
            }
            if (e0->p.z > e1->p.z) {
                const sPxBoxFaceVertex* tmp = e0;
                e0 = e1;
                e1 = tmp;
            }
            side = hz;
            if (e0->p.z < side && e1->p.z >= side) {
                f32 k = (side - e0->p.z) / (e1->p.z - e0->p.z);
                f32 y = e0->p.y + k * (e1->p.y - e0->p.y);
                if (fabsf(y) <= hy) {
                    f32 x = e0->p.x + k * (e1->p.x - e0->p.x);
                    if (x >= 0.0f) {
                        depths[n] = x;
                        points[n] = IceMaths::Point(x, y, side);
                        n++;
                    }
                }
            }
            side = -hz;
            if (e0->p.z < side && e1->p.z >= side) {
                f32 k = (side - e0->p.z) / (e1->p.z - e0->p.z);
                f32 y = e0->p.y + k * (e1->p.y - e0->p.y);
                if (fabsf(y) <= hy) {
                    f32 x = e0->p.x + k * (e1->p.x - e0->p.x);
                    if (x >= 0.0f) {
                        depths[n] = x;
                        points[n] = IceMaths::Point(x, y, side);
                        n++;
                    }
                }
            }
        }
        if ((!e0->front && !e1->inside) || (!e1->front && !e0->inside)) {
            f32 k = -e0->p.x / (e1->p.x - e0->p.x);
            f32 y = e0->p.y + k * (e1->p.y - e0->p.y);
            if (fabsf(y) <= hy) {
                f32 z = e0->p.z + k * (e1->p.z - e0->p.z);
                if (fabsf(z) <= hz) {
                    depths[n] = 0.0f;
                    points[n] = IceMaths::Point(0.0f, y, z);
                    n++;
                }
            }
        }
    }
    const sPxBoxFaceVertex* quad[4];
    face = sBoxFaceVertexQuads;
    corners = 0;
    for (i = 0; i < 6 && corners != 15; face += 4, i++) {
        if (!(quad[0] = &v[face[0]])->front) {
            continue;
        }
        if (!(quad[1] = &v[face[1]])->front) {
            continue;
        }
        if (!(quad[2] = &v[face[2]])->front) {
            continue;
        }
        if (!(quad[3] = &v[face[3]])->front) {
            continue;
        }
        if (quad[0]->inside && quad[1]->inside && quad[2]->inside && quad[3]->inside) {
            continue;
        }
        if (!(corners & 1)) {
            f32 x = IsInYZ__FffPPC10VertexInfo((const IceMaths::Point**)quad, -hy, -hz);
            if (x >= 0.0f) {
                depths[n] = x;
                points[n] = IceMaths::Point(x, -hy, -hz);
                corners |= 1;
                n++;
            }
        }
        if (!(corners & 2)) {
            f32 x = IsInYZ__FffPPC10VertexInfo((const IceMaths::Point**)quad, hy, -hz);
            if (x >= 0.0f) {
                depths[n] = x;
                points[n] = IceMaths::Point(x, hy, -hz);
                corners |= 2;
                n++;
            }
        }
        if (!(corners & 4)) {
            f32 x = IsInYZ__FffPPC10VertexInfo((const IceMaths::Point**)quad, -hy, hz);
            if (x >= 0.0f) {
                depths[n] = x;
                points[n] = IceMaths::Point(x, -hy, hz);
                corners |= 4;
                n++;
            }
        }
        if (!(corners & 8)) {
            f32 x = IsInYZ__FffPPC10VertexInfo((const IceMaths::Point**)quad, hy, hz);
            if (x >= 0.0f) {
                depths[n] = x;
                points[n] = IceMaths::Point(x, hy, hz);
                corners |= 8;
                n++;
            }
        }
    }
    for (int i = 0; i < n; i++) {
        IceMaths::Point& q = points[i];
        q = bbAdd(q * a->R, a->t);
    }
    return n;
}

// a times b's transpose (each row of a against each row of b)
ROT operator/(const ROT& a, const ROT& b)
{
    return ROT(a.m[0][0] * b.m[0][0] + a.m[0][1] * b.m[0][1] + a.m[0][2] * b.m[0][2],
               a.m[0][0] * b.m[1][0] + a.m[0][1] * b.m[1][1] + a.m[0][2] * b.m[1][2],
               a.m[0][0] * b.m[2][0] + a.m[0][1] * b.m[2][1] + a.m[0][2] * b.m[2][2],
               a.m[1][0] * b.m[0][0] + a.m[1][1] * b.m[0][1] + a.m[1][2] * b.m[0][2],
               a.m[1][0] * b.m[1][0] + a.m[1][1] * b.m[1][1] + a.m[1][2] * b.m[1][2],
               a.m[1][0] * b.m[2][0] + a.m[1][1] * b.m[2][1] + a.m[1][2] * b.m[2][2],
               a.m[2][0] * b.m[0][0] + a.m[2][1] * b.m[0][1] + a.m[2][2] * b.m[0][2],
               a.m[2][0] * b.m[1][0] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[1][2],
               a.m[2][0] * b.m[2][0] + a.m[2][1] * b.m[2][1] + a.m[2][2] * b.m[2][2]);
}

// two boxes' contacts (the points, their depths, the normal; at most 16): the separating axis test over the
// 15 axes (A's and B's faces with 1e-6 added to every |R| entry, the 9 edge crosses only when no face was cached in code),
// the cached face's overlap made 0.999 smaller; the face of the least overlap, its code into code, then the contacts of
// the other box with that face in a frame whose x axis points from it into the other box. None: 0
extern "C" int PxBoxBoxSatContacts(NxVec3* points, f32* depths, NxVec3* normal, const MAT* poseA,
                           const NxVec3* extentsA, const MAT* poseB, const NxVec3* extentsB, u8* code)
{
    ROT R;
    ROT AR;
    MAT frame;
    f32 sep[6];
    f32 d[6];
    IceMaths::Point T;
    IceMaths::Point D;
    f32 rsum;
    f32 s;

    const f32* ea = &extentsA->x;
    const f32* eb = &extentsB->x;
    D.x = poseB->t.x - poseA->t.x;
    D.y = poseB->t.y - poseA->t.y;
    D.z = poseB->t.z - poseA->t.z;

    R.m[0][0] = bbDot(poseA->R.m[0], poseB->R.m[0]);
    R.m[0][1] = bbDot(poseA->R.m[0], poseB->R.m[1]);
    R.m[0][2] = bbDot(poseA->R.m[0], poseB->R.m[2]);
    T.x = bbDot(poseA->R.m[0], D);
    AR.m[0][0] = 1e-6f + fabsf(R.m[0][0]);
    AR.m[0][1] = 1e-6f + fabsf(R.m[0][1]);
    AR.m[0][2] = 1e-6f + fabsf(R.m[0][2]);
    sep[0] = T.x;
    d[0] = ea[0] + eb[0] * AR.m[0][0] + eb[1] * AR.m[0][1] + eb[2] * AR.m[0][2] - fabsf(T.x);
    if (IR(d[0]) & SIGN_BITMASK) {
        return 0;
    }

    R.m[1][0] = bbDot(poseA->R.m[1], poseB->R.m[0]);
    R.m[1][1] = bbDot(poseA->R.m[1], poseB->R.m[1]);
    R.m[1][2] = bbDot(poseA->R.m[1], poseB->R.m[2]);
    T.y = bbDot(poseA->R.m[1], D);
    AR.m[1][0] = 1e-6f + fabsf(R.m[1][0]);
    AR.m[1][1] = 1e-6f + fabsf(R.m[1][1]);
    AR.m[1][2] = 1e-6f + fabsf(R.m[1][2]);
    sep[1] = T.y;
    d[1] = ea[1] + eb[0] * AR.m[1][0] + eb[1] * AR.m[1][1] + eb[2] * AR.m[1][2] - fabsf(T.y);
    if (IR(d[1]) & SIGN_BITMASK) {
        return 0;
    }

    R.m[2][0] = bbDot(poseA->R.m[2], poseB->R.m[0]);
    R.m[2][1] = bbDot(poseA->R.m[2], poseB->R.m[1]);
    R.m[2][2] = bbDot(poseA->R.m[2], poseB->R.m[2]);
    T.z = bbDot(poseA->R.m[2], D);
    AR.m[2][0] = 1e-6f + fabsf(R.m[2][0]);
    AR.m[2][1] = 1e-6f + fabsf(R.m[2][1]);
    AR.m[2][2] = 1e-6f + fabsf(R.m[2][2]);
    sep[2] = T.z;
    d[2] = ea[2] + eb[0] * AR.m[2][0] + eb[1] * AR.m[2][1] + eb[2] * AR.m[2][2] - fabsf(T.z);
    if (IR(d[2]) & SIGN_BITMASK) {
        return 0;
    }

    sep[3] = bbDot(poseB->R.m[0], D);
    d[3] = eb[0] + ea[0] * AR.m[0][0] + ea[1] * AR.m[1][0] + ea[2] * AR.m[2][0] - fabsf(sep[3]);
    if (IR(d[3]) & SIGN_BITMASK) {
        return 0;
    }
    sep[4] = bbDot(poseB->R.m[1], D);
    d[4] = eb[1] + ea[0] * AR.m[0][1] + ea[1] * AR.m[1][1] + ea[2] * AR.m[2][1] - fabsf(sep[4]);
    if (IR(d[4]) & SIGN_BITMASK) {
        return 0;
    }
    sep[5] = bbDot(poseB->R.m[2], D);
    d[5] = eb[2] + ea[0] * AR.m[0][2] + ea[1] * AR.m[1][2] + ea[2] * AR.m[2][2] - fabsf(sep[5]);
    if (IR(d[5]) & SIGN_BITMASK) {
        return 0;
    }

    if (*code == 0 || *code == 0xFF) {
        s = T.z * R.m[1][0] - T.y * R.m[2][0];
        rsum = ea[1] * AR.m[2][0] + ea[2] * AR.m[1][0] + eb[1] * AR.m[0][2] + eb[2] * AR.m[0][1];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.z * R.m[1][1] - T.y * R.m[2][1];
        rsum = ea[1] * AR.m[2][1] + ea[2] * AR.m[1][1] + eb[0] * AR.m[0][2] + eb[2] * AR.m[0][0];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.z * R.m[1][2] - T.y * R.m[2][2];
        rsum = ea[1] * AR.m[2][2] + ea[2] * AR.m[1][2] + eb[0] * AR.m[0][1] + eb[1] * AR.m[0][0];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.x * R.m[2][0] - T.z * R.m[0][0];
        rsum = ea[0] * AR.m[2][0] + ea[2] * AR.m[0][0] + eb[1] * AR.m[1][2] + eb[2] * AR.m[1][1];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.x * R.m[2][1] - T.z * R.m[0][1];
        rsum = ea[0] * AR.m[2][1] + ea[2] * AR.m[0][1] + eb[0] * AR.m[1][2] + eb[2] * AR.m[1][0];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.x * R.m[2][2] - T.z * R.m[0][2];
        rsum = ea[0] * AR.m[2][2] + ea[2] * AR.m[0][2] + eb[0] * AR.m[1][1] + eb[1] * AR.m[1][0];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.y * R.m[0][0] - T.x * R.m[1][0];
        rsum = ea[0] * AR.m[1][0] + ea[1] * AR.m[0][0] + eb[1] * AR.m[2][2] + eb[2] * AR.m[2][1];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.y * R.m[0][1] - T.x * R.m[1][1];
        rsum = ea[0] * AR.m[1][1] + ea[1] * AR.m[0][1] + eb[0] * AR.m[2][2] + eb[2] * AR.m[2][0];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
        s = T.y * R.m[0][2] - T.x * R.m[1][2];
        rsum = ea[0] * AR.m[1][2] + ea[1] * AR.m[0][2] + eb[0] * AR.m[2][1] + eb[1] * AR.m[2][0];
        if (IR(rsum) < AIR(s)) {
            return 0;
        }
    }

    if (*code <= 16 && *code != 0) {
        d[*code - 1] *= 0.999f;
    }
    f32 best = 3.402823466e+38f;
    u32 axis = 0;
    for (u32 i = 0; i < 6; i++) {
        f32 v = d[i];
        if (v >= 0.0f && v < best) {
            best = v;
            axis = i;
        }
    }
    *code = axis + 1;
    udword sign = IR(sep[axis]) & SIGN_BITMASK;
    const IceMaths::Point* A = (const IceMaths::Point*)poseA->R.m;
    const IceMaths::Point* B = (const IceMaths::Point*)poseB->R.m;
    IceMaths::Point* F = (IceMaths::Point*)frame.R.m;
    switch (axis) {
    default:
        return 0;
    case 0:
        *normal = (const NxVec3&)A[0];
        if (sign) {
            frame.t = bbSub(poseA->t, bbScale(ea[0], A[0]));
            F[0] = A[0];
            F[1] = A[1];
            F[2] = A[2];
        } else {
            bbNegate(&normal->x, &normal->x);
            frame.t = bbAdd(poseA->t, bbScale(ea[0], A[0]));
            F[0] = bbNeg(A[0]);
            F[1] = bbNeg(A[1]);
            F[2] = A[2];
        }
        return generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3((IceMaths::Point*)points, depths, &frame, poseB, (const IceMaths::Point*)extentsB, ea[1],
                           ea[2]);
    case 1:
        *normal = (const NxVec3&)A[1];
        F[2] = A[0];
        if (sign) {
            frame.t = bbSub(poseA->t, bbScale(ea[1], A[1]));
            F[0] = A[1];
            F[1] = A[2];
        } else {
            bbNegate(&normal->x, &normal->x);
            frame.t = bbAdd(poseA->t, bbScale(ea[1], A[1]));
            F[0] = bbNeg(A[1]);
            F[1] = bbNeg(A[2]);
        }
        return generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3((IceMaths::Point*)points, depths, &frame, poseB, (const IceMaths::Point*)extentsB, ea[2],
                           ea[0]);
    case 2:
        *normal = (const NxVec3&)A[2];
        F[2] = A[1];
        if (sign) {
            frame.t = bbSub(poseA->t, bbScale(ea[2], A[2]));
            F[0] = A[2];
            F[1] = A[0];
        } else {
            bbNegate(&normal->x, &normal->x);
            frame.t = bbAdd(poseA->t, bbScale(ea[2], A[2]));
            F[0] = bbNeg(A[2]);
            F[1] = bbNeg(A[0]);
        }
        return generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3((IceMaths::Point*)points, depths, &frame, poseB, (const IceMaths::Point*)extentsB, ea[0],
                           ea[1]);
    case 3:
        *normal = (const NxVec3&)B[0];
        if (sign) {
            frame.t = bbAdd(poseB->t, bbScale(eb[0], B[0]));
            F[0] = bbNeg(B[0]);
            F[1] = bbNeg(B[1]);
            F[2] = B[2];
        } else {
            bbNegate(&normal->x, &normal->x);
            frame.t = bbSub(poseB->t, bbScale(eb[0], B[0]));
            F[0] = B[0];
            F[1] = B[1];
            F[2] = B[2];
        }
        return generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3((IceMaths::Point*)points, depths, &frame, poseA, (const IceMaths::Point*)extentsA, eb[1],
                           eb[2]);
    case 4:
        *normal = (const NxVec3&)B[1];
        F[2] = B[0];
        if (sign) {
            frame.t = bbAdd(poseB->t, bbScale(eb[1], B[1]));
            F[0] = bbNeg(B[1]);
            F[1] = bbNeg(B[2]);
        } else {
            bbNegate(&normal->x, &normal->x);
            frame.t = bbSub(poseB->t, bbScale(eb[1], B[1]));
            F[0] = B[1];
            F[1] = B[2];
        }
        return generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3((IceMaths::Point*)points, depths, &frame, poseA, (const IceMaths::Point*)extentsA, eb[2],
                           eb[0]);
    case 5:
        *normal = (const NxVec3&)B[2];
        F[2] = B[1];
        if (sign) {
            frame.t = bbAdd(poseB->t, bbScale(eb[2], B[2]));
            F[0] = bbNeg(B[2]);
            F[1] = bbNeg(B[0]);
        } else {
            bbNegate(&normal->x, &normal->x);
            frame.t = bbSub(poseB->t, bbScale(eb[2], B[2]));
            F[0] = B[2];
            F[1] = B[0];
        }
        return generateContacts__FP6NxVec3PfRC3MATffRC3MATRC6NxVec3((IceMaths::Point*)points, depths, &frame, poseA, (const IceMaths::Point*)extentsA, eb[0],
                           eb[1]);
    }
}

// on two boxes given by extents and pose
extern "C" int ICEtoNX__FP6NxVec3PfP6NxVec3RC6NxVec3RC7NxMat34RC6NxVec3RC7NxMat34RUc(NxVec3* points, f32* depths, NxVec3* normal, const NxVec3* extentsA, const NxMat34* poseA,
                           const NxVec3* extentsB, const NxMat34* poseB, u8* code)
{
    MAT a(*poseA);
    MAT b(*poseB);
    return PxBoxBoxSatContacts(points, depths, normal, &a, extentsA, &b, extentsB, code);
}

// two box shapes' contacts written to the pair's stream as one pair and one patch; none clears the pair's
// contact flag
extern "C" void contactBoxBoxICE(BoxShape* a, BoxShape* b, NearPhasePairCache* cache)
{
    NxVec3 points[92];
    f32 depths[92];
    NxVec3 normal;
    int nb = ICEtoNX__FP6NxVec3PfP6NxVec3RC6NxVec3RC7NxMat34RC6NxVec3RC7NxMat34RUc(points, depths, &normal, &a->mDimensions, &a->mAbsPose, &b->mDimensions, &b->mAbsPose, &cache->mBoxBoxSatCode);
    if (nb == 0) {
        cache->mBoxBoxSatCode = 0;
        return;
    }
    if (nb > 16) {
        nb = 16;
    }
    boxBeginPairPatch(cache, a, b, normal);
    ContactStream& contacts = cache->mContacts;
    for (int i = 0; i < nb; i++) {
        f32 separation = -depths[i];
        contacts.mNumPoints++;
        contacts.mStream.Add((const udword*)&points[i], 3);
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
}
