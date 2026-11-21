// DistanceSegmentSegment.cpp: two segments' squared distance.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" f32 segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(const NxSegment* a, const NxSegment* b, f32* s, f32* t); // segment-segment squared distance

// the squared distance of two segments and the closest points' parameters (Magic Software's
// SqrDistance(Segment3, Segment3), the segments as start and end): regions by the signs of s and t, the parallel case
// by the directions' angle
extern "C" f32 segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(const NxSegment* seg0, const NxSegment* seg1, f32* pS, f32* pT)
{
    NxVec3 dir0 = seg0->computeDirection();
    NxVec3 dir1 = seg1->computeDirection();
    NxVec3 diff = seg0->start - seg1->start;
    f32 a00 = dir0.magnitudeSquared();
    f32 a01 = nxVecNeg(dir0).dot(dir1);
    f32 a11 = dir1.magnitudeSquared();
    f32 b0 = diff.dot(dir0);
    f32 c = diff.magnitudeSquared();
    f32 det = fabsf(a00 * a11 - a01 * a01);
    f32 b1, s, t, sqrDist, tmp;

    if (det >= 1e-5f) {
        // not parallel
        b1 = nxVecNeg(diff).dot(dir1);
        s = a01 * b1 - a11 * b0;
        t = a01 * b0 - a00 * b1;

        if (s >= 0.0f) {
            if (s <= det) {
                if (t >= 0.0f) {
                    if (t <= det) {
                        // region 0 (interior)
                        f32 invDet = 1.0f / det;
                        s *= invDet;
                        t *= invDet;
                        sqrDist = s * (a00 * s + a01 * t + 2.0f * b0) + t * (a01 * s + a11 * t + 2.0f * b1) + c;
                    } else {
                        // region 3 (side)
                        t = 1.0f;
                        tmp = a01 + b0;
                        if (tmp >= 0.0f) {
                            s = 0.0f;
                            sqrDist = a11 + 2.0f * b1 + c;
                        } else if (-tmp >= a00) {
                            s = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b1 + tmp);
                        } else {
                            s = -tmp / a00;
                            sqrDist = tmp * s + a11 + 2.0f * b1 + c;
                        }
                    }
                } else {
                    // region 7 (side)
                    t = 0.0f;
                    if (b0 >= 0.0f) {
                        s = 0.0f;
                        sqrDist = c;
                    } else if (-b0 >= a00) {
                        s = 1.0f;
                        sqrDist = a00 + 2.0f * b0 + c;
                    } else {
                        s = -b0 / a00;
                        sqrDist = b0 * s + c;
                    }
                }
            } else {
                if (t >= 0.0) {
                    if (t <= det) {
                        // region 1 (side)
                        s = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            t = 0.0f;
                            sqrDist = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            t = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b0 + tmp);
                        } else {
                            t = -tmp / a11;
                            sqrDist = tmp * t + a00 + 2.0f * b0 + c;
                        }
                    } else {
                        // region 2 (corner)
                        tmp = a01 + b0;
                        if (-tmp <= a00) {
                            t = 1.0f;
                            if (tmp >= 0.0f) {
                                s = 0.0f;
                                sqrDist = a11 + 2.0f * b1 + c;
                            } else {
                                s = -tmp / a00;
                                sqrDist = tmp * s + a11 + 2.0f * b1 + c;
                            }
                        } else {
                            s = 1.0f;
                            tmp = a01 + b1;
                            if (tmp >= 0.0f) {
                                t = 0.0f;
                                sqrDist = a00 + 2.0f * b0 + c;
                            } else if (-tmp >= a11) {
                                t = 1.0f;
                                sqrDist = a00 + a11 + c + 2.0f * (b0 + tmp);
                            } else {
                                t = -tmp / a11;
                                sqrDist = tmp * t + a00 + 2.0f * b0 + c;
                            }
                        }
                    }
                } else {
                    // region 8 (corner)
                    if (-b0 < a00) {
                        t = 0.0f;
                        if (b0 >= 0.0f) {
                            s = 0.0f;
                            sqrDist = c;
                        } else {
                            s = -b0 / a00;
                            sqrDist = b0 * s + c;
                        }
                    } else {
                        s = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            t = 0.0f;
                            sqrDist = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            t = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b0 + tmp);
                        } else {
                            t = -tmp / a11;
                            sqrDist = tmp * t + a00 + 2.0f * b0 + c;
                        }
                    }
                }
            }
        } else {
            if (t >= 0.0f) {
                if (t <= det) {
                    // region 5 (side)
                    s = 0.0f;
                    if (b1 >= 0.0f) {
                        t = 0.0f;
                        sqrDist = c;
                    } else if (-b1 >= a11) {
                        t = 1.0f;
                        sqrDist = a11 + 2.0f * b1 + c;
                    } else {
                        t = -b1 / a11;
                        sqrDist = b1 * t + c;
                    }
                } else {
                    // region 4 (corner)
                    tmp = a01 + b0;
                    if (tmp < 0.0f) {
                        t = 1.0f;
                        if (-tmp >= a00) {
                            s = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b1 + tmp);
                        } else {
                            s = -tmp / a00;
                            sqrDist = tmp * s + a11 + 2.0f * b1 + c;
                        }
                    } else {
                        s = 0.0f;
                        if (b1 >= 0.0f) {
                            t = 0.0f;
                            sqrDist = c;
                        } else if (-b1 >= a11) {
                            t = 1.0f;
                            sqrDist = a11 + 2.0f * b1 + c;
                        } else {
                            t = -b1 / a11;
                            sqrDist = b1 * t + c;
                        }
                    }
                }
            } else {
                // region 6 (corner)
                if (b0 < 0.0f) {
                    t = 0.0f;
                    if (-b0 >= a00) {
                        s = 1.0f;
                        sqrDist = a00 + 2.0f * b0 + c;
                    } else {
                        s = -b0 / a00;
                        sqrDist = b0 * s + c;
                    }
                } else {
                    s = 0.0f;
                    if (b1 >= 0.0f) {
                        t = 0.0f;
                        sqrDist = c;
                    } else if (-b1 >= a11) {
                        t = 1.0f;
                        sqrDist = a11 + 2.0f * b1 + c;
                    } else {
                        t = -b1 / a11;
                        sqrDist = b1 * t + c;
                    }
                }
            }
        }
    } else {
        // parallel
        if (a01 > 0.0f) {
            // the directions at an obtuse angle
            if (b0 >= 0.0f) {
                s = 0.0f;
                t = 0.0f;
                sqrDist = c;
            } else if (-b0 <= a00) {
                s = -b0 / a00;
                t = 0.0f;
                sqrDist = b0 * s + c;
            } else {
                b1 = nxVecNeg(diff).dot(dir1);
                s = 1.0f;
                tmp = a00 + b0;
                if (-tmp >= a01) {
                    t = 1.0f;
                    sqrDist = a00 + a11 + c + 2.0f * (a01 + b0 + b1);
                } else {
                    t = -tmp / a01;
                    sqrDist = a00 + 2.0f * b0 + c + t * (a11 * t + 2.0f * (a01 + b1));
                }
            }
        } else {
            // at an acute angle
            if (-b0 >= a00) {
                s = 1.0f;
                t = 0.0f;
                sqrDist = a00 + 2.0f * b0 + c;
            } else if (b0 <= 0.0f) {
                s = -b0 / a00;
                t = 0.0f;
                sqrDist = b0 * s + c;
            } else {
                b1 = nxVecNeg(diff).dot(dir1);
                s = 0.0f;
                if (b0 >= -a01) {
                    t = 1.0f;
                    sqrDist = a11 + 2.0f * b1 + c;
                } else {
                    t = -b0 / a01;
                    sqrDist = c + t * (2.0f * b1 + a11 * t);
                }
            }
        }
    }

    if (pS) {
        *pS = s;
    }
    if (pT) {
        *pT = t;
    }
    return fabsf(sqrDist);
}

// a dot product
extern "C" f32 __or__6NxVec3CFRC6NxVec3(const NxVec3* a, const NxVec3* b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

extern "C" void __ct__5NxRayFv() {}

extern "C" void __ct__Q28IceMaths5PointFv() {} // IceMaths' inline Point() {} out of line
