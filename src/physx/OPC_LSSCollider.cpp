// OPC_LSSCollider: OPCODE's LSS collider with its triangle distances.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"
#include "physx/OpcodeTriBoxOverlap.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

// ---- OPCODE's LSS-triangle distances ----

// The squared distance of a point to a triangle (PointTriangleSqrDist).
extern "C" f32 OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(const Point& point, const Point& p0, const Point& p1, const Point& p2)
{
    Point TriEdge0 = p1 - p0;
    Point TriEdge1 = p2 - p0;

    Point kDiff = p0 - point;
    f32 fA00 = TriEdge0 | TriEdge0;
    f32 fA01 = TriEdge0 | TriEdge1;
    f32 fA11 = TriEdge1 | TriEdge1;
    f32 fB0 = kDiff | TriEdge0;
    f32 fB1 = kDiff | TriEdge1;
    f32 fC = kDiff | kDiff;
    f32 fDet = fabsf(fA00 * fA11 - fA01 * fA01);
    f32 fS = fA01 * fB1 - fA11 * fB0;
    f32 fT = fA01 * fB0 - fA00 * fB1;
    f32 fSqrDist;

    if (fS + fT <= fDet) {
        if (fS < 0.0f) {
            if (fT < 0.0f) { // region 4
                if (fB0 < 0.0f) {
                    if (-fB0 >= fA00) {
                        fSqrDist = fA00 + 2.0f * fB0 + fC;
                    } else {
                        fSqrDist = fB0 * (-fB0 / fA00) + fC;
                    }
                } else {
                    if (fB1 >= 0.0f) {
                        fSqrDist = fC;
                    } else if (-fB1 >= fA11) {
                        fSqrDist = fA11 + 2.0f * fB1 + fC;
                    } else {
                        fSqrDist = fB1 * (-fB1 / fA11) + fC;
                    }
                }
            } else { // region 3
                if (fB1 >= 0.0f) {
                    fSqrDist = fC;
                } else if (-fB1 >= fA11) {
                    fSqrDist = fA11 + 2.0f * fB1 + fC;
                } else {
                    fSqrDist = fB1 * (-fB1 / fA11) + fC;
                }
            }
        } else if (fT < 0.0f) { // region 5
            if (fB0 >= 0.0f) {
                fSqrDist = fC;
            } else if (-fB0 >= fA00) {
                fSqrDist = fA00 + 2.0f * fB0 + fC;
            } else {
                fSqrDist = fB0 * (-fB0 / fA00) + fC;
            }
        } else { // region 0
            if (fDet == 0.0f) {
                fSqrDist = 3.402823466e+38f;
            } else {
                f32 fInvDet = 1.0f / fDet;
                fS *= fInvDet;
                fT *= fInvDet;
                fSqrDist = fS * (fA00 * fS + fA01 * fT + 2.0f * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0f * fB1) + fC;
            }
        }
    } else {
        f32 fTmp0, fTmp1, fNumer, fDenom;

        if (fS < 0.0f) { // region 2
            fTmp0 = fA01 + fB0;
            fTmp1 = fA11 + fB1;
            if (fTmp1 > fTmp0) {
                fNumer = fTmp1 - fTmp0;
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    fSqrDist = fA00 + 2.0f * fB0 + fC;
                } else {
                    fS = fNumer / fDenom;
                    fT = 1.0f - fS;
                    fSqrDist =
                        fS * (fA00 * fS + fA01 * fT + 2.0f * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0f * fB1) + fC;
                }
            } else {
                if (fTmp1 <= 0.0f) {
                    fSqrDist = fA11 + 2.0f * fB1 + fC;
                } else if (fB1 >= 0.0f) {
                    fSqrDist = fC;
                } else {
                    fSqrDist = fB1 * (-fB1 / fA11) + fC;
                }
            }
        } else if (fT < 0.0f) { // region 6
            fTmp0 = fA01 + fB1;
            fTmp1 = fA00 + fB0;
            if (fTmp1 > fTmp0) {
                fNumer = fTmp1 - fTmp0;
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    fSqrDist = fA11 + 2.0f * fB1 + fC;
                } else {
                    fT = fNumer / fDenom;
                    fS = 1.0f - fT;
                    fSqrDist =
                        fS * (fA00 * fS + fA01 * fT + 2.0f * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0f * fB1) + fC;
                }
            } else {
                if (fTmp1 <= 0.0f) {
                    fSqrDist = fA00 + 2.0f * fB0 + fC;
                } else if (fB0 >= 0.0f) {
                    fSqrDist = fC;
                } else {
                    fSqrDist = fB0 * (-fB0 / fA00) + fC;
                }
            }
        } else { // region 1
            fNumer = fA11 + fB1 - fA01 - fB0;
            if (fNumer <= 0.0f) {
                fSqrDist = fA11 + 2.0f * fB1 + fC;
            } else {
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    fSqrDist = fA00 + 2.0f * fB0 + fC;
                } else {
                    fS = fNumer / fDenom;
                    fT = 1.0f - fS;
                    fSqrDist =
                        fS * (fA00 * fS + fA01 * fT + 2.0f * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0f * fB1) + fC;
                }
            }
        }
    }
    return fabsf(fSqrDist);
}

// The squared distance between two segments (SegmentSegmentSqrDist).
extern "C" f32 OPC_SegmentSegmentSqrDist__FRCQ28IceMaths7SegmentRCQ28IceMaths7Segment(const Segment& rkSeg0, const Segment& rkSeg1)
{
    Point rkSeg0Direction = rkSeg0.ComputeDirection();
    Point rkSeg1Direction = rkSeg1.ComputeDirection();

    Point kDiff = rkSeg0.mP0 - rkSeg1.mP0;
    f32 fA00 = rkSeg0Direction | rkSeg0Direction;
    f32 fA01 = -(rkSeg1Direction | rkSeg0Direction);
    f32 fA11 = rkSeg1Direction | rkSeg1Direction;
    f32 fB0 = rkSeg0Direction | kDiff;
    f32 fC = kDiff | kDiff;
    f32 fDet = fabsf(fA00 * fA11 - fA01 * fA01);
    f32 fB1, fS, fT, fSqrDist, fTmp;

    if (fDet >= 1e-5f) {
        // line segments are not parallel
        fB1 = -(rkSeg1Direction | kDiff);
        fS = fA01 * fB1 - fA11 * fB0;
        fT = fA01 * fB0 - fA00 * fB1;

        if (fS >= 0.0f) {
            if (fS <= fDet) {
                if (fT >= 0.0f) {
                    if (fT <= fDet) { // region 0 (interior)
                        f32 fInvDet = 1.0f / fDet;
                        fS *= fInvDet;
                        fT *= fInvDet;
                        fSqrDist =
                            fS * (fA00 * fS + fA01 * fT + 2.0f * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0f * fB1) + fC;
                    } else { // region 3 (side)
                        fTmp = fA01 + fB0;
                        if (fTmp >= 0.0f) {
                            fSqrDist = fA11 + 2.0f * fB1 + fC;
                        } else if (-fTmp >= fA00) {
                            fSqrDist = fA00 + fA11 + fC + 2.0f * (fB1 + fTmp);
                        } else {
                            fSqrDist = fTmp * (-fTmp / fA00) + fA11 + 2.0f * fB1 + fC;
                        }
                    }
                } else { // region 7 (side)
                    if (fB0 >= 0.0f) {
                        fSqrDist = fC;
                    } else if (-fB0 >= fA00) {
                        fSqrDist = fA00 + 2.0f * fB0 + fC;
                    } else {
                        fSqrDist = fB0 * (-fB0 / fA00) + fC;
                    }
                }
            } else {
                if (fT >= 0.0) {
                    if (fT <= fDet) { // region 1 (side)
                        fTmp = fA01 + fB1;
                        if (fTmp >= 0.0f) {
                            fSqrDist = fA00 + 2.0f * fB0 + fC;
                        } else if (-fTmp >= fA11) {
                            fSqrDist = fA00 + fA11 + fC + 2.0f * (fB0 + fTmp);
                        } else {
                            fSqrDist = fTmp * (-fTmp / fA11) + fA00 + 2.0f * fB0 + fC;
                        }
                    } else { // region 2 (corner)
                        fTmp = fA01 + fB0;
                        if (-fTmp <= fA00) {
                            if (fTmp >= 0.0f) {
                                fSqrDist = fA11 + 2.0f * fB1 + fC;
                            } else {
                                fSqrDist = fTmp * (-fTmp / fA00) + fA11 + 2.0f * fB1 + fC;
                            }
                        } else {
                            fTmp = fA01 + fB1;
                            if (fTmp >= 0.0f) {
                                fSqrDist = fA00 + 2.0f * fB0 + fC;
                            } else if (-fTmp >= fA11) {
                                fSqrDist = fA00 + fA11 + fC + 2.0f * (fB0 + fTmp);
                            } else {
                                fSqrDist = fTmp * (-fTmp / fA11) + fA00 + 2.0f * fB0 + fC;
                            }
                        }
                    }
                } else { // region 8 (corner)
                    if (-fB0 < fA00) {
                        if (fB0 >= 0.0f) {
                            fSqrDist = fC;
                        } else {
                            fSqrDist = fB0 * (-fB0 / fA00) + fC;
                        }
                    } else {
                        fTmp = fA01 + fB1;
                        if (fTmp >= 0.0f) {
                            fSqrDist = fA00 + 2.0f * fB0 + fC;
                        } else if (-fTmp >= fA11) {
                            fSqrDist = fA00 + fA11 + fC + 2.0f * (fB0 + fTmp);
                        } else {
                            fSqrDist = fTmp * (-fTmp / fA11) + fA00 + 2.0f * fB0 + fC;
                        }
                    }
                }
            }
        } else {
            if (fT >= 0.0f) {
                if (fT <= fDet) { // region 5 (side)
                    if (fB1 >= 0.0f) {
                        fSqrDist = fC;
                    } else if (-fB1 >= fA11) {
                        fSqrDist = fA11 + 2.0f * fB1 + fC;
                    } else {
                        fSqrDist = fB1 * (-fB1 / fA11) + fC;
                    }
                } else { // region 4 (corner)
                    fTmp = fA01 + fB0;
                    if (fTmp < 0.0f) {
                        if (-fTmp >= fA00) {
                            fSqrDist = fA00 + fA11 + fC + 2.0f * (fB1 + fTmp);
                        } else {
                            fSqrDist = fTmp * (-fTmp / fA00) + fA11 + 2.0f * fB1 + fC;
                        }
                    } else {
                        if (fB1 >= 0.0f) {
                            fSqrDist = fC;
                        } else if (-fB1 >= fA11) {
                            fSqrDist = fA11 + 2.0f * fB1 + fC;
                        } else {
                            fSqrDist = fB1 * (-fB1 / fA11) + fC;
                        }
                    }
                }
            } else { // region 6 (corner)
                if (fB0 < 0.0f) {
                    if (-fB0 >= fA00) {
                        fSqrDist = fA00 + 2.0f * fB0 + fC;
                    } else {
                        fSqrDist = fB0 * (-fB0 / fA00) + fC;
                    }
                } else {
                    if (fB1 >= 0.0f) {
                        fSqrDist = fC;
                    } else if (-fB1 >= fA11) {
                        fSqrDist = fA11 + 2.0f * fB1 + fC;
                    } else {
                        fSqrDist = fB1 * (-fB1 / fA11) + fC;
                    }
                }
            }
        }
    } else {
        // lines are parallel, select any closest pair of points
        if (fA01 > 0.0f) {
            // direction vectors form an obtuse angle
            if (fB0 >= 0.0f) {
                fSqrDist = fC;
            } else if (-fB0 <= fA00) {
                fSqrDist = fB0 * (-fB0 / fA00) + fC;
            } else {
                fB1 = -(rkSeg1Direction | kDiff);
                fTmp = fA00 + fB0;
                if (-fTmp >= fA01) {
                    fSqrDist = fA00 + fA11 + fC + 2.0f * (fA01 + fB0 + fB1);
                } else {
                    fT = -fTmp / fA01;
                    fSqrDist = fA00 + 2.0f * fB0 + fC + fT * (fA11 * fT + 2.0f * (fA01 + fB1));
                }
            }
        } else {
            // direction vectors form an acute angle
            if (-fB0 >= fA00) {
                fSqrDist = fA00 + 2.0f * fB0 + fC;
            } else if (fB0 <= 0.0f) {
                fSqrDist = fB0 * (-fB0 / fA00) + fC;
            } else {
                fB1 = -(rkSeg1Direction | kDiff);
                if (fB0 >= -fA01) {
                    fSqrDist = fA11 + 2.0f * fB1 + fC;
                } else {
                    fT = -fB0 / fA01;
                    fSqrDist = fC + fT * (2.0f * fB1 + fA11 * fT);
                }
            }
        }
    }
    return fabsf(fSqrDist);
}

Point Segment::ComputeDirection() const
{
    return mP1 - mP0;
}

// The segment's squared distance to a ray taken as the segment from its origin to origin + direction
static inline f32 segmentRaySqrDist(const Segment& segment, const Ray& ray)
{
    return OPC_SegmentSegmentSqrDist__FRCQ28IceMaths7SegmentRCQ28IceMaths7Segment(segment, Segment(ray.mOrig, ray.mOrig + ray.mDir));
}

// The squared distance of a segment to a triangle (SegmentTriangleSqrDist).
extern "C" f32 OPC_SegmentTriangleSqrDist__FRCQ28IceMaths7SegmentRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(const Segment& segment, const Point& p0, const Point& p1, const Point& p2)
{
    const Point TriEdge0 = p1 - p0;
    const Point TriEdge1 = p2 - p0;

    const Point& rkSegOrigin = segment.mP0;
    Point rkSegDirection = segment.ComputeDirection();

    Point kDiff = p0 - rkSegOrigin;
    f32 fA00 = rkSegDirection | rkSegDirection;
    f32 fA01 = -(TriEdge0 | rkSegDirection);
    f32 fA02 = -(TriEdge1 | rkSegDirection);
    f32 fA11 = TriEdge0 | TriEdge0;
    f32 fA12 = TriEdge1 | TriEdge0;
    f32 fA22 = TriEdge1 | TriEdge1;
    f32 fB0 = -(rkSegDirection | kDiff);
    f32 fB1 = TriEdge0 | kDiff;
    f32 fB2 = TriEdge1 | kDiff;
    f32 fCof00 = fA11 * fA22 - fA12 * fA12;
    f32 fCof01 = fA02 * fA12 - fA01 * fA22;
    f32 fCof02 = fA01 * fA12 - fA02 * fA11;
    f32 fDet = fA00 * fCof00 + fA01 * fCof01 + fA02 * fCof02;

    Ray kTriSeg;
    Point kPt;
    f32 fSqrDist, fSqrDist0;

    if (fabsf(fDet) >= 1e-5f) {
        f32 fCof11 = fA00 * fA22 - fA02 * fA02;
        f32 fCof12 = fA02 * fA01 - fA00 * fA12;
        f32 fCof22 = fA00 * fA11 - fA01 * fA01;
        f32 fInvDet = 1.0f / fDet;
        f32 fRhs0 = -fB0 * fInvDet;
        f32 fRhs1 = -fB1 * fInvDet;
        f32 fRhs2 = -fB2 * fInvDet;

        f32 fR = fCof00 * fRhs0 + fCof01 * fRhs1 + fCof02 * fRhs2;
        f32 fS = fCof01 * fRhs0 + fCof11 * fRhs1 + fCof12 * fRhs2;
        f32 fT = fCof02 * fRhs0 + fCof12 * fRhs1 + fCof22 * fRhs2;

        if (fR < 0.0f) {
            if (fS + fT <= 1.0f) {
                if (fS < 0.0f) {
                    if (fT < 0.0f) { // region 4m
                        // min on face s=0 or t=0 or r=0
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge1;
                        fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge0;
                        fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                        fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                    } else { // region 3m
                        // min on face s=0 or r=0
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge1;
                        fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                        fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                    }
                } else if (fT < 0.0f) { // region 5m
                    // min on face t=0 or r=0
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else { // region 0m
                    // min on face r=0
                    fSqrDist = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                }
            } else {
                if (fS < 0.0f) { // region 2m
                    // min on face s=0 or s+t=1 or r=0
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge1;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kTriSeg.mOrig = p1;
                    {
                        IceMaths::Point edgeDir = TriEdge1 - TriEdge0;
                        kTriSeg.mDir = edgeDir;
                    }
                    fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else if (fT < 0.0f) { // region 6m
                    // min on face t=0 or s+t=1 or r=0
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else { // region 1m
                    // min on face s+t=1 or r=0
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                }
            }
        } else if (fR <= 1.0f) {
            if (fS + fT <= 1.0f) {
                if (fS < 0.0f) {
                    if (fT < 0.0f) { // region 4
                        // min on face s=0 or t=0
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge1;
                        fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge0;
                        fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                    } else { // region 3
                        // min on face s=0
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge1;
                        fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    }
                } else if (fT < 0.0f) { // region 5
                    // min on face t=0
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                } else { // region 0
                    // global minimum is interior, done
                    fSqrDist = fR * (fA00 * fR + fA01 * fS + fA02 * fT + 2.0f * fB0) +
                               fS * (fA01 * fR + fA11 * fS + fA12 * fT + 2.0f * fB1) +
                               fT * (fA02 * fR + fA12 * fS + fA22 * fT + 2.0f * fB2) + (kDiff | kDiff);
                }
            } else {
                if (fS < 0.0f) { // region 2
                    // min on face s=0 or s+t=1
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge1;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else if (fT < 0.0f) { // region 6
                    // min on face t=0 or s+t=1
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else { // region 1
                    // min on face s+t=1
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                }
            }
        } else {
            if (fS + fT <= 1.0f) {
                if (fS < 0.0f) {
                    if (fT < 0.0f) { // region 4p
                        // min on face s=0 or t=0 or r=1
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge1;
                        fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge0;
                        fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                        kPt = rkSegOrigin + rkSegDirection;
                        fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                    } else { // region 3p
                        // min on face s=0 or r=1
                        kTriSeg.mOrig = p0;
                        kTriSeg.mDir = TriEdge1;
                        fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                        kPt = rkSegOrigin + rkSegDirection;
                        fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                        if (fSqrDist0 < fSqrDist) {
                            fSqrDist = fSqrDist0;
                        }
                    }
                } else if (fT < 0.0f) { // region 5p
                    // min on face t=0 or r=1
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kPt = rkSegOrigin + rkSegDirection;
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else { // region 0p
                    // min face on r=1
                    kPt = rkSegOrigin + rkSegDirection;
                    fSqrDist = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                }
            } else {
                if (fS < 0.0f) { // region 2p
                    // min on face s=0 or s+t=1 or r=1
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge1;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                    kPt = rkSegOrigin + rkSegDirection;
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else if (fT < 0.0f) { // region 6p
                    // min on face t=0 or s+t=1 or r=1
                    kTriSeg.mOrig = p0;
                    kTriSeg.mDir = TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                    kPt = rkSegOrigin + rkSegDirection;
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                } else { // region 1p
                    // min on face s+t=1 or r=1
                    kTriSeg.mOrig = p1;
                    kTriSeg.mDir = TriEdge1 - TriEdge0;
                    fSqrDist = segmentRaySqrDist(segment, kTriSeg);
                    kPt = rkSegOrigin + rkSegDirection;
                    fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
                    if (fSqrDist0 < fSqrDist) {
                        fSqrDist = fSqrDist0;
                    }
                }
            }
        }
    } else {
        // segment and triangle are parallel
        kTriSeg.mOrig = p0;
        kTriSeg.mDir = TriEdge0;
        fSqrDist = segmentRaySqrDist(segment, kTriSeg);

        kTriSeg.mDir = TriEdge1;
        fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
        if (fSqrDist0 < fSqrDist) {
            fSqrDist = fSqrDist0;
        }

        kTriSeg.mOrig = p1;
        kTriSeg.mDir = TriEdge1 - TriEdge0;
        fSqrDist0 = segmentRaySqrDist(segment, kTriSeg);
        if (fSqrDist0 < fSqrDist) {
            fSqrDist = fSqrDist0;
        }

        fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(rkSegOrigin, p0, p1, p2);
        if (fSqrDist0 < fSqrDist) {
            fSqrDist = fSqrDist0;
        }

        kPt = rkSegOrigin + rkSegDirection;
        fSqrDist0 = OPC_PointTriangleSqrDist__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(kPt, p0, p1, p2);
        if (fSqrDist0 < fSqrDist) {
            fSqrDist = fSqrDist0;
        }
    }
    return fabsf(fSqrDist);
}

// ---- LSSCollider ----

LSSCollider::LSSCollider() {}

LSSCollider::~LSSCollider() {}

// The sphere (center, radius) inside the capsule.
static inline bool lssContains(const LSS& lss, const Sphere& sphere)
{
    f32 d = lss.mRadius - sphere.mRadius;
    if (d >= 0.0f) {
        return lss.SquareDistance(sphere.mCenter) <= d * d;
    }
    return false;
}

// The capsule inside the capsule (both end spheres).
static inline BOOL lssContains(const LSS& lss, const LSS& other)
{
    return lssContains(lss, Sphere(other.mP0, other.mRadius)) && lssContains(lss, Sphere(other.mP1, other.mRadius));
}

#define LSS_PRIM(prim_index, flag)                                                                         \
    {                                                                                                      \
        const MeshInterface* mesh = (const MeshInterface*)mIMesh;                                          \
        const IndexedTriangle* tri = &mesh->mTris[prim_index];                                             \
        VertexPointers VP;                                                                                 \
        VP.Vertex[0] = &mesh->mVerts[tri->mVRef[0]];                                                       \
        VP.Vertex[1] = &mesh->mVerts[tri->mVRef[1]];                                                       \
        VP.Vertex[2] = &mesh->mVerts[tri->mVRef[2]];                                                       \
        mNbVolumePrimTests++;                                                                              \
        if (OPC_SegmentTriangleSqrDist__FRCQ28IceMaths7SegmentRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5Point(mSeg, *VP.Vertex[0], *VP.Vertex[1], *VP.Vertex[2]) < mRadius2) {                   \
            mFlags |= flag;                                                                                \
            mTouchedPrimitives->Add((udword)prim_index);                                                          \
        }                                                                                                  \
    }

BOOL LSSCollider::InitQuery(LSSCache& cache, const LSS& lss, const Matrix4x4* worldl, const Matrix4x4* worldm)
{
    mNbVolumeBVTests = 0;
    mNbVolumePrimTests = 0;
    mFlags &= ~0xC;

    mRadius = lss.mRadius;
    mRadius2 = lss.mRadius * lss.mRadius;
    mSeg.mP0 = lss.mP0;
    mSeg.mP1 = lss.mP1;
    if (worldl) {
        transformPoint(mSeg.mP0, *worldl);
        transformPoint(mSeg.mP1, *worldl);
    }
    if (worldm) {
        Matrix4x4 invWorldM;
        InvertPRMatrix(invWorldM, *worldm);
        transformPoint(mSeg.mP0, invWorldM);
        transformPoint(mSeg.mP1, invWorldM);
    }

    mTouchedPrimitives = cache.TouchedPrimitives;

    const BaseModel* model = (const BaseModel*)mCurrentModel;
    if (model && (model->mModelCode & 4)) {
        if (!(mFlags & 0x10)) {
            if (mTouchedPrimitives->mCurNbEntries) {
                mTouchedPrimitives->mCurNbEntries = 0;
            }
            LSS_PRIM((udword)0, 4)
            return TRUE;
        }
    }

    if (mFlags & 2) {
        if (mFlags & 1) {
            if (mTouchedPrimitives->mCurNbEntries) {
                udword previouslyTouchedFace = mTouchedPrimitives->GetEntries()[0];
                if (mTouchedPrimitives->GetNbEntries()) {
                    mTouchedPrimitives->mCurNbEntries = 0;
                }
                LSS_PRIM(previouslyTouchedFace, 0xC)
                if (mFlags & 4) {
                    return TRUE;
                }
            }
        } else {
            f32 testRadius = lss.mRadius;
            LSS test;
            test.mP0 = mSeg.mP0;
            test.mP1 = mSeg.mP1;
            test.mRadius = testRadius;
            f32 previousRadius2 = cache.Previous.mRadius;
            f32 radius = sqrt(previousRadius2);
            LSS previous;
            previous.mP0 = cache.Previous.mP0;
            previous.mP1 = cache.Previous.mP1;
            previous.mRadius = radius;

            if (IsCacheValid(cache) && lssContains(previous, test)) {
                if (mTouchedPrimitives->mCurNbEntries) {
                    mFlags |= 0xC;
                }
                return TRUE;
            }
            if (mTouchedPrimitives->mCurNbEntries) {
                mTouchedPrimitives->mCurNbEntries = 0;
            }
            mRadius2 *= cache.FatCoeff;
            cache.Previous.mP0 = mSeg.mP0;
            cache.Previous.mP1 = mSeg.mP1;
            cache.Previous.mRadius = mRadius2;
        }
    } else {
        if (mTouchedPrimitives->mCurNbEntries) {
            mTouchedPrimitives->mCurNbEntries = 0;
        }
    }

    mSDir = __ml__8IceMathsFfRCQ28IceMaths5Point(mSeg.mP1 - mSeg.mP0, 0.5f);
    mFDir.x = fabsf(mSDir.x);
    mFDir.y = fabsf(mSDir.y);
    mFDir.z = fabsf(mSDir.z);
    mSCen = __ml__8IceMathsFfRCQ28IceMaths5Point(mSeg.mP1 + mSeg.mP0, 0.5f);
    return FALSE;
}

bool LSSCollider::Collide(LSSCache& cache, const LSS& lss, const AABBTree* tree)
{
    if (!tree) {
        return false;
    }
    if (InitQuery(cache, lss, 0, 0)) {
        return true;
    }
    _Collide(tree);
    return true;
}

// OPCODE's segment-AABB test on the box inflated by the radius
inline BOOL LSSCollider::LSSAABBOverlap(const Point& center, const Point& extents)
{
    mNbVolumeBVTests++;

    f32 Dx = mSCen.x - center.x;
    f32 ex = extents.x + mRadius;
    if (fabsf(Dx) > ex + mFDir.x) {
        return FALSE;
    }
    f32 Dy = mSCen.y - center.y;
    f32 ey = extents.y + mRadius;
    if (fabsf(Dy) > ey + mFDir.y) {
        return FALSE;
    }
    f32 Dz = mSCen.z - center.z;
    f32 ez = extents.z + mRadius;
    if (fabsf(Dz) > ez + mFDir.z) {
        return FALSE;
    }

    if (fabsf(mSDir.y * Dz - mSDir.z * Dy) > ey * mFDir.z + ez * mFDir.y) {
        return FALSE;
    }
    if (fabsf(mSDir.z * Dx - mSDir.x * Dz) > ex * mFDir.z + ez * mFDir.x) {
        return FALSE;
    }
    if (fabsf(mSDir.x * Dy - mSDir.y * Dx) > ex * mFDir.y + ey * mFDir.x) {
        return FALSE;
    }
    return TRUE;
}

void LSSCollider::_Collide(const AABBTreeNode* node)
{
    Point center;
    node->mBV.GetCenter(center);
    Point extents;
    node->mBV.GetExtents(extents);
    if (!LSSAABBOverlap(center, extents)) {
        return;
    }

    if (!node->GetPos()) {
        mFlags |= 4;
        const udword* prims = node->mNodePrimitives;
        addPrimitives(*mTouchedPrimitives, prims, node->mNbPrimitives);
    } else {
        _Collide(node->GetPos());
        _Collide(node->GetNeg());
    }
}

HybridLSSCollider::HybridLSSCollider() {}

HybridLSSCollider::~HybridLSSCollider() {}
