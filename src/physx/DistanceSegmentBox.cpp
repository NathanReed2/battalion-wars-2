// DistanceSegmentBox.cpp: a segment's squared distance to a box (Magic Software's line-box cases).

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

inline void NxMat33::getColumn(int col, NxVec3& v) const
{
    v.x = m[0][col];
    v.y = m[1][col];
    v.z = m[2][col];
}

// The segment / box distances (Magic Software's DistLin3Box3: the line in the box's frame, reflected to a direction
// of non-negative components, then by its zero components; the box is its extents here)

// A line (origin, direction)
struct sPxLine {
    NxVec3 origin;
    NxVec3 direction;
};

// The component i2 clamped to the box
static inline void clampComponent(int i2, NxVec3& pnt, const NxVec3& extents, f32& sqrDistance)
{
    f32 delta;
    if (pnt[i2] < -extents[i2]) {
        delta = pnt[i2] + extents[i2];
        sqrDistance += delta * delta;
        pnt[i2] = -extents[i2];
    } else if (pnt[i2] > extents[i2]) {
        delta = pnt[i2] - extents[i2];
        sqrDistance += delta * delta;
        pnt[i2] = extents[i2];
    }
}

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

extern "C" f32 pointBoxSqrDist__FRC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33P6NxVec3(const NxVec3* point, const NxVec3* center, const NxVec3* extents, const NxMat33* rotation, NxVec3* closest);

// the line crosses the face pnt[i0] = e[i0]: the closest points on that face, its edges or its corner
void face(int i0, int i1, int i2, NxVec3& pnt, const NxVec3& dir, const NxVec3& extents, const NxVec3& pmE, f32* lineParam,
          f32& sqrDistance)
{
    NxVec3 ppE;
    f32 lengthSq, inv, tmp, param, t, delta;

    ppE[i1] = pnt[i1] + extents[i1];
    ppE[i2] = pnt[i2] + extents[i2];
    if (dir[i0] * ppE[i1] >= dir[i1] * pmE[i0]) {
        if (dir[i0] * ppE[i2] >= dir[i2] * pmE[i0]) {
            // v[i1] >= -e[i1], v[i2] >= -e[i2]: distance 0
            if (lineParam) {
                pnt[i0] = extents[i0];
                inv = 1.0f / dir[i0];
                pnt[i1] -= dir[i1] * pmE[i0] * inv;
                pnt[i2] -= dir[i2] * pmE[i0] * inv;
                *lineParam = -pmE[i0] * inv;
            }
        } else {
            lengthSq = dir[i0] * dir[i0] + dir[i2] * dir[i2];
            tmp = lengthSq * ppE[i1] -
                  dir[i1] * (dir[i0] * pmE[i0] + dir[i2] * ppE[i2]);
            if (tmp <= 2.0f * lengthSq * extents[i1]) {
                t = tmp / lengthSq;
                lengthSq = lengthSq + dir[i1] * dir[i1];
                tmp = ppE[i1] - t;
                delta = dir[i0] * pmE[i0] + dir[i1] * tmp + dir[i2] * ppE[i2];
                param = -delta / lengthSq;
                sqrDistance += pmE[i0] * pmE[i0] + tmp * tmp + ppE[i2] * ppE[i2] + delta * param;
                if (lineParam) {
                    *lineParam = param;
                    pnt[i0] = extents[i0];
                    pnt[i1] = t - extents[i1];
                    pnt[i2] = -extents[i2];
                }
            } else {
                lengthSq += dir[i1] * dir[i1];
                delta = dir[i0] * pmE[i0] + dir[i1] * pmE[i1] + dir[i2] * ppE[i2];
                param = -delta / lengthSq;
                sqrDistance += pmE[i0] * pmE[i0] + pmE[i1] * pmE[i1] +
                               ppE[i2] * ppE[i2] + delta * param;
                if (lineParam) {
                    *lineParam = param;
                    pnt[i0] = extents[i0];
                    pnt[i1] = extents[i1];
                    pnt[i2] = -extents[i2];
                }
            }
        }
    } else {
        if (dir[i0] * ppE[i2] >= dir[i2] * pmE[i0]) {
            lengthSq = dir[i0] * dir[i0] + dir[i1] * dir[i1];
            tmp = lengthSq * ppE[i2] -
                  dir[i2] * (dir[i0] * pmE[i0] + dir[i1] * ppE[i1]);
            if (tmp <= 2.0f * lengthSq * extents[i2]) {
                t = tmp / lengthSq;
                lengthSq += dir[i2] * dir[i2];
                tmp = ppE[i2] - t;
                delta = dir[i0] * pmE[i0] + dir[i1] * ppE[i1] + dir[i2] * tmp;
                param = -delta / lengthSq;
                sqrDistance += pmE[i0] * pmE[i0] + ppE[i1] * ppE[i1] + tmp * tmp + delta * param;
                if (lineParam) {
                    *lineParam = param;
                    pnt[i0] = extents[i0];
                    pnt[i1] = -extents[i1];
                    pnt[i2] = t - extents[i2];
                }
            } else {
                lengthSq += dir[i2] * dir[i2];
                delta = dir[i0] * pmE[i0] + dir[i1] * ppE[i1] + dir[i2] * pmE[i2];
                param = -delta / lengthSq;
                sqrDistance += pmE[i0] * pmE[i0] + ppE[i1] * ppE[i1] +
                               pmE[i2] * pmE[i2] + delta * param;
                if (lineParam) {
                    *lineParam = param;
                    pnt[i0] = extents[i0];
                    pnt[i1] = -extents[i1];
                    pnt[i2] = extents[i2];
                }
            }
        } else {
            lengthSq = dir[i0] * dir[i0] + dir[i2] * dir[i2];
            tmp = lengthSq * ppE[i1] -
                  dir[i1] * (dir[i0] * pmE[i0] + dir[i2] * ppE[i2]);
            if (tmp >= 0.0f) {
                // the v[i1] edge is closest
                if (tmp <= 2.0f * lengthSq * extents[i1]) {
                    t = tmp / lengthSq;
                    lengthSq += dir[i1] * dir[i1];
                    tmp = ppE[i1] - t;
                    delta = dir[i0] * pmE[i0] + dir[i1] * tmp + dir[i2] * ppE[i2];
                    param = -delta / lengthSq;
                    sqrDistance +=
                        pmE[i0] * pmE[i0] + tmp * tmp + ppE[i2] * ppE[i2] + delta * param;
                    if (lineParam) {
                        *lineParam = param;
                        pnt[i0] = extents[i0];
                        pnt[i1] = t - extents[i1];
                        pnt[i2] = -extents[i2];
                    }
                } else {
                    lengthSq += dir[i1] * dir[i1];
                    delta =
                        dir[i0] * pmE[i0] + dir[i1] * pmE[i1] + dir[i2] * ppE[i2];
                    param = -delta / lengthSq;
                    sqrDistance += pmE[i0] * pmE[i0] + pmE[i1] * pmE[i1] +
                                   ppE[i2] * ppE[i2] + delta * param;
                    if (lineParam) {
                        *lineParam = param;
                        pnt[i0] = extents[i0];
                        pnt[i1] = extents[i1];
                        pnt[i2] = -extents[i2];
                    }
                }
                return;
            }

            lengthSq = dir[i0] * dir[i0] + dir[i1] * dir[i1];
            tmp = lengthSq * ppE[i2] -
                  dir[i2] * (dir[i0] * pmE[i0] + dir[i1] * ppE[i1]);
            if (tmp >= 0.0f) {
                // the v[i2] edge is closest
                if (tmp <= 2.0f * lengthSq * extents[i2]) {
                    t = tmp / lengthSq;
                    lengthSq += dir[i2] * dir[i2];
                    tmp = ppE[i2] - t;
                    delta = dir[i0] * pmE[i0] + dir[i1] * ppE[i1] + dir[i2] * tmp;
                    param = -delta / lengthSq;
                    sqrDistance +=
                        pmE[i0] * pmE[i0] + ppE[i1] * ppE[i1] + tmp * tmp + delta * param;
                    if (lineParam) {
                        *lineParam = param;
                        pnt[i0] = extents[i0];
                        pnt[i1] = -extents[i1];
                        pnt[i2] = t - extents[i2];
                    }
                } else {
                    lengthSq += dir[i2] * dir[i2];
                    delta =
                        dir[i0] * pmE[i0] + dir[i1] * ppE[i1] + dir[i2] * pmE[i2];
                    param = -delta / lengthSq;
                    sqrDistance += pmE[i0] * pmE[i0] + ppE[i1] * ppE[i1] +
                                   pmE[i2] * pmE[i2] + delta * param;
                    if (lineParam) {
                        *lineParam = param;
                        pnt[i0] = extents[i0];
                        pnt[i1] = -extents[i1];
                        pnt[i2] = extents[i2];
                    }
                }
                return;
            }

            // the (v[i1], v[i2]) corner is closest
            lengthSq += dir[i2] * dir[i2];
            delta = dir[i0] * pmE[i0] + dir[i1] * ppE[i1] + dir[i2] * ppE[i2];
            param = -delta / lengthSq;
            sqrDistance += pmE[i0] * pmE[i0] + ppE[i1] * ppE[i1] +
                           ppE[i2] * ppE[i2] + delta * param;
            if (lineParam) {
                *lineParam = param;
                pnt[i0] = extents[i0];
                pnt[i1] = -extents[i1];
                pnt[i2] = -extents[i2];
            }
        }
    }
}

// no zero direction component: the face the line crosses first
extern "C" void caseNoZeros__FR6NxVec3RC6NxVec3RC6NxVec3PfRf(NxVec3& pnt, const NxVec3& dir, const NxVec3& extents, f32* lineParam, f32& sqrDistance)
{
    NxVec3 pmE(pnt.x - extents.x, pnt.y - extents.y, pnt.z - extents.z);
    f32 prodDxPy = dir.x * pmE.y;
    f32 prodDyPx = dir.y * pmE.x;
    f32 prodDzPx, prodDxPz, prodDzPy, prodDyPz;
    if (prodDyPx >= prodDxPy) {
        prodDzPx = dir.z * pmE.x;
        prodDxPz = dir.x * pmE.z;
        if (prodDzPx >= prodDxPz) {
            face(0, 1, 2, pnt, dir, extents, pmE, lineParam, sqrDistance);
        } else {
            face(2, 0, 1, pnt, dir, extents, pmE, lineParam, sqrDistance);
        }
    } else {
        prodDzPy = dir.z * pmE.y;
        prodDyPz = dir.y * pmE.z;
        if (prodDzPy >= prodDyPz) {
            face(1, 2, 0, pnt, dir, extents, pmE, lineParam, sqrDistance);
        } else {
            face(2, 0, 1, pnt, dir, extents, pmE, lineParam, sqrDistance);
        }
    }
}

// one zero direction component (i2)
void case0(int i0, int i1, int i2, NxVec3& pnt, const NxVec3& dir, const NxVec3& extents, f32* lineParam, f32& sqrDistance)
{
    f32 pmE0 = pnt[i0] - extents[i0];
    f32 pmE1 = pnt[i1] - extents[i1];
    f32 prod0 = dir[i1] * pmE0;
    f32 prod1 = dir[i0] * pmE1;
    f32 delta, invLengthSq, inv;

    if (prod0 >= prod1) {
        // the line crosses pnt[i0] = e[i0]
        pnt[i0] = extents[i0];
        f32 ppE1 = pnt[i1] + extents[i1];
        delta = prod0 - dir[i0] * ppE1;
        if (delta >= 0.0f) {
            invLengthSq = 1.0f / (dir[i0] * dir[i0] + dir[i1] * dir[i1]);
            sqrDistance += delta * delta * invLengthSq;
            if (lineParam) {
                pnt[i1] = -extents[i1];
                *lineParam = -(dir[i0] * pmE0 + dir[i1] * ppE1) * invLengthSq;
            }
        } else {
            if (lineParam) {
                inv = 1.0f / dir[i0];
                pnt[i1] -= prod0 * inv;
                *lineParam = -pmE0 * inv;
            }
        }
    } else {
        // the line crosses pnt[i1] = e[i1]
        pnt[i1] = extents[i1];
        f32 ppE0 = pnt[i0] + extents[i0];
        delta = prod1 - dir[i1] * ppE0;
        if (delta >= 0.0f) {
            invLengthSq = 1.0f / (dir[i0] * dir[i0] + dir[i1] * dir[i1]);
            sqrDistance += delta * delta * invLengthSq;
            if (lineParam) {
                pnt[i0] = -extents[i0];
                *lineParam = -(dir[i0] * ppE0 + dir[i1] * pmE1) * invLengthSq;
            }
        } else {
            if (lineParam) {
                inv = 1.0f / dir[i1];
                pnt[i0] -= prod1 * inv;
                *lineParam = -pmE1 * inv;
            }
        }
    }
    clampComponent(i2, pnt, extents, sqrDistance);
}

// two zero direction components (i1, i2)
void case00(int i0, int i1, int i2, NxVec3& pnt, const NxVec3& dir, const NxVec3& extents, f32* lineParam, f32& sqrDistance)
{
    if (lineParam) {
        *lineParam = (extents[i0] - pnt[i0]) / dir[i0];
    }
    pnt[i0] = extents[i0];
    clampComponent(i1, pnt, extents, sqrDistance);
    clampComponent(i2, pnt, extents, sqrDistance);
}

// a zero direction: the point clamped to the box
extern "C" void case000__FR6NxVec3RC6NxVec3Rf(NxVec3& pnt, const NxVec3& extents, f32& sqrDistance)
{
    f32 delta;
    if (pnt.x < -extents.x) {
        delta = pnt.x + extents.x;
        sqrDistance += delta * delta;
        pnt.x = -extents.x;
    } else if (pnt.x > extents.x) {
        delta = pnt.x - extents.x;
        sqrDistance += delta * delta;
        pnt.x = extents.x;
    }
    if (pnt.y < -extents.y) {
        delta = pnt.y + extents.y;
        sqrDistance += delta * delta;
        pnt.y = -extents.y;
    } else if (pnt.y > extents.y) {
        delta = pnt.y - extents.y;
        sqrDistance += delta * delta;
        pnt.y = extents.y;
    }
    if (pnt.z < -extents.z) {
        delta = pnt.z + extents.z;
        sqrDistance += delta * delta;
        pnt.z = -extents.z;
    } else if (pnt.z > extents.z) {
        delta = pnt.z - extents.z;
        sqrDistance += delta * delta;
        pnt.z = extents.z;
    }
}

// the squared distance of a line to a box, the line's parameter and the closest point in the box's frame.
// The reflections give the line a direction of non-negative components.
extern "C" f32 sqrDistance__FRC5NxRayRC5NxBoxPfPfPfPf(const sPxLine* line, const NxBox* box, f32* lineParam, f32* boxParam0, f32* boxParam1,
                           f32* boxParam2)
{
    NxVec3 axis0, axis1, axis2;
    box->rotation.getColumn(0, axis0);
    box->rotation.getColumn(1, axis1);
    box->rotation.getColumn(2, axis2);
    NxVec3 diff = line->origin - box->center;
    NxVec3 pnt(diff.dot(axis0), diff.dot(axis1), diff.dot(axis2));
    NxVec3 dir(line->direction.dot(axis0), line->direction.dot(axis1), line->direction.dot(axis2));

    // reflections: a direction of non-negative components
    bool reflect[3];
    for (NxU32 i = 0; i < 3; i++) {
        if (dir[i] < 0.0f) {
            pnt[i] = -pnt[i];
            dir[i] = -dir[i];
            reflect[i] = true;
        } else {
            reflect[i] = false;
        }
    }

    f32 sqrDistance = 0.0f;
    if (dir.x > 0.0f) {
        if (dir.y > 0.0f) {
            if (dir.z > 0.0f) {
                caseNoZeros__FR6NxVec3RC6NxVec3RC6NxVec3PfRf(pnt, dir, box->extents, lineParam, sqrDistance);
            } else {
                case0(0, 1, 2, pnt, dir, box->extents, lineParam, sqrDistance);
            }
        } else {
            if (dir.z > 0.0f) {
                case0(0, 2, 1, pnt, dir, box->extents, lineParam, sqrDistance);
            } else {
                case00(0, 1, 2, pnt, dir, box->extents, lineParam, sqrDistance);
            }
        }
    } else {
        if (dir.y > 0.0f) {
            if (dir.z > 0.0f) {
                case0(1, 2, 0, pnt, dir, box->extents, lineParam, sqrDistance);
            } else {
                case00(1, 0, 2, pnt, dir, box->extents, lineParam, sqrDistance);
            }
        } else {
            if (dir.z > 0.0f) {
                case00(2, 0, 1, pnt, dir, box->extents, lineParam, sqrDistance);
            } else {
                case000__FR6NxVec3RC6NxVec3Rf(pnt, box->extents, sqrDistance);
                if (lineParam) {
                    *lineParam = 0.0f;
                }
            }
        }
    }

    if (lineParam) {
        // the reflections undone
        if (reflect[0]) {
            pnt.x = -pnt.x;
        }
        if (reflect[1]) {
            pnt.y = -pnt.y;
        }
        if (reflect[2]) {
            pnt.z = -pnt.z;
        }
        *boxParam0 = pnt.x;
        *boxParam1 = pnt.y;
        *boxParam2 = pnt.z;
    }
    return sqrDistance;
}

// the squared distance of a segment to a box (the line's, clamped to the segment's ends), the segment's
// parameter and the closest point in the box's frame
extern "C" f32 segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3(const NxSegment* segment, const NxVec3* center, const NxVec3* extents, const NxMat33* rotation,
                           f32* segmentParam, NxVec3* boxPoint)
{
    NxVec3 direction(segment->end.x - segment->start.x, segment->end.y - segment->start.y,
                     segment->end.z - segment->start.z);
    sPxLine line;
    line.origin = segment->start;
    line.direction = direction;
    NxBox box;
    box.center = *center;
    box.extents = *extents;
    box.rotation = *rotation;
    f32 lineParam;
    f32 x, y, z;
    f32 sqrDistance = sqrDistance__FRC5NxRayRC5NxBoxPfPfPfPf(&line, &box, &lineParam, &x, &y, &z);
    if (lineParam >= 0.0f) {
        if (lineParam <= 1.0f) {
            if (segmentParam) {
                *segmentParam = lineParam;
            }
            if (boxPoint) {
                boxPoint->x = x;
                boxPoint->y = y;
                boxPoint->z = z;
            }
        } else {
            if (segmentParam) {
                *segmentParam = 1.0f;
            }
            sqrDistance = pointBoxSqrDist__FRC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33P6NxVec3(&segment->end, center, extents, rotation, boxPoint);
        }
    } else {
        if (segmentParam) {
            *segmentParam = 0.0f;
        }
        sqrDistance = pointBoxSqrDist__FRC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33P6NxVec3(&segment->start, center, extents, rotation, boxPoint);
    }
    return sqrDistance;
}
