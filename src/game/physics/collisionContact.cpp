// Contact tests of the collision shapes: a segment against a tree of contact nodes (the ground probes), one shape against
// another (the vehicles), and the segment walk of a shape's tree. A shape's contact tree holds nodes with a body record
// (box, kind) and a matrix; kind 0x96 is a sphere, 0x97 a capsule, the other kinds boxes.
#include "game/sVector4.h"
#include "game/sBounds.h"
#include "game/sSegment.h"
#include "game/sSphere.h"
#include "game/sCapsule.h"
#include "game/sSegmentQuery.h"
#include "game/cPhysicsObject.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/collision_tests.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/cCutsceneSkip.h"
#include "game/cNodeHierarchy.h"
#include "game/cModelInstance.h"
#include "game/eObjtag.h"

// the point the last test hit (world space); gContactHitNode: the node it belongs to
sVector4 gContactHitPoint(0.0f, 0.0f, 0.0f, 0.0f);
sContactNode* gContactHitNode;
f32 gSegmentTolerance;           // the segment tests' tolerance: 0 for exact
u8 gContactShapeHasTree;            // the shape has a contact tree of its own

// dst.xyz = src.xyz through the vector library's out-of-line copy; a function result is bound to the reference
static inline void copyXyz(sVector4* dst, const sVector4& src) {
    vec4Copy(dst, &src);
}

// dst.xyz += src.xyz / -= src.xyz through the out-of-line operators
static inline void addTo(sVector4* dst, const sVector4& src) {
    vec3AddInPlace(dst, &src);
}

static inline void subtractFrom(sVector4* dst, const sVector4& src) {
    vec3SubInPlace(dst, &src);
}

// v / divisor: xyz scaled by the reciprocal, 0 when the divisor is below 1e-6; w kept
static inline sVector4 divided(const sVector4& v, f32 divisor) {
    sVector4 result;
    if (divisor > 1e-6f) {
        f32 scale = 1.0f / divisor;
        result.x = v.x * scale;
        result.y = v.y * scale;
        result.z = v.z * scale;
    } else {
        result.x = result.y = result.z = 0.0f;
    }
    result.w = v.w;
    return result;
}

// the face axis of a box placed by a matrix, as a value
static inline sVector4 faceAxisOutOfLine(const sBounds* box, const sVector4* direction, const sMatrix* m) {
    sVector4 axis;
    boundsFaceAxisInMatrix(&axis, box, direction, m);
    return axis;
}

f32 collisionScaleByTinyEpsilon(f32 value) {
    return value * 1e-5f * 0.01f;
}

// the highest point of the nodes' boxes (and of the trees below them) that the segment crosses, at or below
// maxHeight (0: no limit); fills the contact: normal of the face, point, and the world point in gContactHitPoint
bool collisionSegmentHighestHit(const sSegment* segment, sContact* contact, sContactNode* node, f32 maxHeight) {
    sVector4 local;
    __ct__8sVector4Fv(&local);
    bool found = false;
    for (; node; node = node->mpFirst) {
        bool hit = false;
        if (collisionSegmentHighestHit(segment, contact, node->mpSecond, maxHeight)) {
            found = true;
        }
        if (node->mpInfo) {
            if (objtagCollideFlag(node->mpInfo->mKind) && node->mpInfo->mKind != 0x96 && node->mpInfo->mKind != 0x97 &&
                !boundsHasNoExtent(&node->mpInfo->mBox)) {
                if (gSegmentTolerance == 0.0f) {
                    hit = boundsIntersectSegment(&node->mpInfo->mBox, segment, &node->mTransform, &local);
                } else {
                    hit = boundsIsSegmentWithinToleranceThroughMatrix(&node->mpInfo->mBox, segment, &node->mTransform, &local, gSegmentTolerance);
                }
            }
        }
        if (hit == 1) {
            sVector4 world;
            __ct__8sVector4Fv(&world);
            matrixTransformPoint(&local, &node->mTransform, &world);
            if (found == 1) {
                if (world.y > gContactHitPoint.y && (world.y <= maxHeight || maxHeight == 0.0f)) {
                    vec4Copy(&gContactHitPoint, &world);
                    gContactHitNode = node;
                    sVector4 offset = vec3Sub(local, node->mTransform.mRow[3]);
                    vec4Copy(&contact->mPoint, &world);
                    contact->mPenetration = -1.0f;
                    copyXyz(&contact->mNormal, faceAxisOutOfLine(&node->mpInfo->mBox, &offset, &node->mTransform));
                    found = true;
                }
            } else if (world.y <= maxHeight || maxHeight == 0.0f) {
                matrixTransformPoint(&local, &node->mTransform, &gContactHitPoint);
                gContactHitNode = node;
                sVector4 offset = vec3Sub(local, node->mTransform.mRow[3]);
                vec4Copy(&contact->mPoint, &gContactHitPoint);
                contact->mPenetration = -1.0f;
                copyXyz(&contact->mNormal, faceAxisOutOfLine(&node->mpInfo->mBox, &offset, &node->mTransform));
                found = true;
            }
        }
    }
    return found;
}

// The vector library's operators as inlines: the same statements as the out-of-line copies.
static inline void copyVector4(sVector4* dst, const sVector4* src) {
    psCopyVec4(dst, src);
}

static inline sVector4 difference(const sVector4& a, const sVector4& b) {
    return psSub3(a, b);
}

static inline void invertRigidZwCut(sVector4* inverse, const sVector4* m) {
    inverse[0].x = m[0].x;
    inverse[0].y = m[1].x;
    inverse[0].z = m[2].x;
    inverse[0].w = 0.0f;
    inverse[1].x = m[0].y;
    inverse[1].y = m[1].y;
    inverse[1].z = m[2].y;
    inverse[1].w = 0.0f;
    inverse[2].x = m[0].z;
    inverse[2].y = m[1].z;
    inverse[2].z = m[2].z;
    inverse[2].w = 0.0f;
    psXformDirWAfterHighZwCut(&inverse[3], &m[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
}

// The direction in m's frame.
static inline void directionInFrame(sVector4* local, const sVector4* direction, const sMatrix* m) {
    sVector4 inverse[4];
    invertRigidZwCut(inverse, m->mRow);
    psXformDirWAfterHigh(local, direction, inverse);
}

static inline void faceAxisInMatrix(sVector4* out, const sBounds* box, const sVector4* direction, const sMatrix* m) {
    sVector4 local;
    directionInFrame(&local, direction, m);
    switch (boundsFindFaceTowardDirection(box, &local)) {
    case 0:
        psCopyVec4(out, &m->mRow[0]);
        break;
    case 2:
        psCopyVec4(out, &m->mRow[1]);
        break;
    case 4:
        psCopyVec4(out, &m->mRow[2]);
        break;
    case 1: {
        sVector4 negated;
        psNeg3(&negated, m->mRow[0]);
        psCopyVec4(out, &negated);
        break;
    }
    case 3: {
        sVector4 negated;
        psNeg3(&negated, m->mRow[1]);
        psCopyVec4(out, &negated);
        break;
    }
    case 5: {
        sVector4 negated;
        psNeg3(&negated, m->mRow[2]);
        psCopyVec4(out, &negated);
        break;
    }
    }
}

static inline void assignVector4(sVector4* dst, const sVector4& src) {
    copyVector4(dst, &src);
}

// the first node (or node of the trees below them) that the segment crosses; same outputs as
// collisionSegmentHighestHit
bool collisionSegmentFirstHit(const sSegment* segment, sContact* contact, sContactNode* node) {
    bool found = 0;
    for (; node; node = node->mpFirst) {
        found = 0;
        sVector4 local;
        if (objtagCollideFlag(node->mpInfo->mKind)) {
            if (gSegmentTolerance == 0.0f) {
                found = boundsIntersectSegment(&node->mpInfo->mBox, segment, &node->mTransform, &local);
            } else {
                found = boundsIsSegmentWithinToleranceThroughMatrix(&node->mpInfo->mBox, segment, &node->mTransform, &local, gSegmentTolerance);
            }
        }
        if (found == 1) {
            psXformPointXyFirstChain(&gContactHitPoint, &local, &node->mTransform);
            gContactHitNode = node;
            sVector4 offset = difference(local, node->mTransform.mRow[3]);
            copyVector4(&contact->mPoint, &gContactHitPoint);
            contact->mPenetration = -1.0f;
            sVector4 axis;
            faceAxisInMatrix(&axis, &node->mpInfo->mBox, &offset, &node->mTransform);
            assignVector4(&contact->mNormal, axis);
            return true;
        }
        if (collisionSegmentFirstHit(segment, contact, node->mpSecond)) {
            return true;
        }
    }
    return found;
}

// the segment against a shape's contact tree; a shape with the flat-surface flag (8) takes the highest hit
// or below maxHeight, any other the first
bool collisionSegmentVsShape(const sSegment* segment, sCollisionShape* shape, sContact* contact, f32 maxHeight) {
    bool hit = false;
    if (!shape) {
        return false;
    }
    if (!shape->mSolid) {
        return false;
    }
    u16 kind;
    sContactNode* nodes = collisionShapeGetTree(shape, &kind);
    if (nodes) {
        gContactShapeHasTree = 1;
    } else {
        gContactShapeHasTree = 0;
        nodes = shape->mSolid;
    }
    if (shape) {
        gContactHitNode = 0;
        if (shape->mFlags & 8) {
            hit = collisionSegmentHighestHit(segment, contact, nodes, maxHeight);
        } else {
            hit = collisionSegmentFirstHit(segment, contact, nodes);
        }
    }
    return hit;
}

// the body kinds the contact tests take part in
bool isContactBodyKind(u8 kind) {
    if (kind == 1 || kind == 0x96 || kind == 0x97 || kind == 0x1F) {
        return true;
    }
    return false;
}

// the sphere of a box placed by a matrix: the centre of the box, the mean half side as radius
void collisionBoxSphere(const sBounds* box, const sMatrix* matrix, sSphere* sphere) {
    f32 radius = (-box->mMin.x + box->mMax.x - box->mMin.y + box->mMax.y - box->mMin.z + box->mMax.z) / 6.0f;
    f32 two = 2.0f;
    sVector4 centre = divided(psAdd3(box->mMax, box->mMin), two);
    psXformPoint(sphere, &centre, matrix);
    sphere->w = radius;
}

// the capsule of a box: its longer horizontal side is the diameter, the spheres sit at the top and the bottom
void collisionBoxCapsule(const sBounds* box, sCapsule* capsule) {
    sVector4 size = psSub3(box->mMax, box->mMin);
    f32 x = size.x;
    f32 z = size.z;
    f32 xMinusZ = x - z;
    f32 longer = xMinusZ >= 0.0f ? x : z;
    f32 radius = 0.5f * longer;
    capsule->mTop.x = 0.0f;
    capsule->mTop.y = box->mMax.y - radius;
    capsule->mTop.z = 0.0f;
    capsule->mTop.w = radius;
    capsule->mBottom.x = 0.0f;
    capsule->mBottom.y = box->mMin.y + radius;
    capsule->mBottom.z = 0.0f;
    capsule->mBottom.w = radius;
}

// the capsule of a box placed by a matrix (the radii stay)
void collisionBoxPlacedCapsule(const sBounds* box, const sMatrix* matrix, sCapsule* capsule) {
    collisionBoxCapsule(box, capsule);
    f32 topRadius = capsule->mTop.w;
    f32 bottomRadius = capsule->mBottom.w;
    psXformPoint(&capsule->mTop, &capsule->mTop, matrix);
    psXformPointInPlace(&capsule->mBottom, matrix);
    capsule->mTop.w = topRadius;
    capsule->mBottom.w = bottomRadius;
}

// one shape against another (the vehicles): every node of the first shape's tree against the second's
// (cluster: against each record of its body, otherwise against its tree or its solid); the contact gets the last hit
bool collisionShapeVsShape(sCollisionShape* shape, sContact* contact, sCollisionShape* other, int isCluster) {
    bool result = false;
    if (!shape->mSolid || !other->mSolid || !shape->mpBody || !other->mpBody) {
        return false;
    }
    u16 kindShape;
    u16 kindOther;
    sContactNode* node = collisionShapeGetTree(shape, &kindShape);
    sContactNode* otherNodes = collisionShapeGetTree(other, &kindOther);
    sContactInfo* otherInfo = contactInfoGetLinkedInfo(other->mpBody->mpInfo, &kindOther);
    if (node) {
        while (node && (!result || contact->mHit)) {
            if (node->mpInfo) {
                if (isCluster && otherInfo) {
                    result |= collisionBoxVsRecords(1, &node->mpInfo->mBox, &node->mTransform, contact, other->mSolid, otherInfo);
                } else if (!isCluster && otherNodes) {
                    result |= collisionBoxVsNodes(1, &node->mpInfo->mBox, &node->mTransform, contact, otherNodes);
                } else {
                    result |= collisionBodyVsBody(1, &node->mpInfo->mBox, &node->mTransform, contact, 1, &other->mpBody->mBounds,
                                          &other->mSolid->mTransform);
                }
            }
            if (!result || contact->mHit) {
                node = node->mpSecond;
            }
        }
    } else if (isCluster && otherInfo) {
        result = collisionBoxVsRecords(1, &shape->mpBody->mBounds, &shape->mSolid->mTransform, contact, other->mSolid, otherInfo);
    } else if (!isCluster && otherNodes) {
        result = collisionBoxVsNodes(1, &shape->mpBody->mBounds, &shape->mSolid->mTransform, contact, otherNodes);
    } else {
        result = collisionBodyVsBody(1, &shape->mpBody->mBounds, &shape->mSolid->mTransform, contact, 1, &other->mpBody->mBounds,
                             &other->mSolid->mTransform);
    }
    return result;
}

// a box placed by a matrix against the records of a body (a chain at +4), all with the body's matrix; the contact
// point of a hit goes to gContactHitPoint
bool collisionBoxVsRecords(u8 kindA, const sBounds* boxA, const sMatrix* matrixA, sContact* contact, sContactNode* other,
                 sContactInfo* info) {
    bool result = false;
    while (info && (!result || contact->mHit)) {
        bool hit = false;
        if (isContactBodyKind(info->mKind)) {
            hit = collisionBodyVsBody(kindA, boxA, matrixA, contact, info->mKind, &info->mBox, &other->mTransform);
        }
        if (hit) {
            psCopyVec4(&gContactHitPoint, &contact->mPoint);
            gContactHitNode = other;
        }
        result |= hit;
        if (!result || contact->mHit) {
            info = info->mpNext;
        }
    }
    return result;
}

// the same against the nodes of a tree (followed at +4), each with its own matrix
bool collisionBoxVsNodes(u8 kindA, const sBounds* boxA, const sMatrix* matrixA, sContact* contact, sContactNode* node) {
    bool result = false;
    while (node && (!result || contact->mHit)) {
        bool hit = false;
        if (isContactBodyKind(node->mpInfo->mKind)) {
            hit = collisionBodyVsBody(kindA, boxA, matrixA, contact, node->mpInfo->mKind, &node->mpInfo->mBox, &node->mTransform);
        }
        if (hit) {
            psCopyVec4(&gContactHitPoint, &contact->mPoint);
            gContactHitNode = node;
        }
        result |= hit;
        if (!result || contact->mHit) {
            node = node->mpSecond;
        }
    }
    return result;
}

// two bodies (kind, box, matrix) against each other: sphere (0x96), capsule (0x97) or box; fills the contact
// (normal accumulated, point, w 1 for a sphere's point) and gContactHitPoint for the box tests
bool collisionBodyVsBody(u8 kindA, const sBounds* boxA, const sMatrix* matrixA, sContact* contact, u8 kindB, const sBounds* boxB,
                 const sMatrix* matrixB) {
    sVector4 pointA;
    sVector4 pointB;
    sVector4 normal;
    sSphere sphereA;
    sSphere sphereB;
    sCapsule capsuleA;
    sCapsule capsuleB;
    f32 distanceSquared;
    bool found = false;
    __ct__8sVector4Fv(&pointA);
    __ct__8sVector4Fv(&pointB);
    __ct__8sVector4Fv(&normal);
    sphereConstruct(&sphereA);
    sphereConstruct(&sphereB);
    capsuleConstruct(&capsuleA);
    capsuleConstruct(&capsuleB);
    switch (kindA) {
    case 0x96:
        collisionBoxSphere(boxA, matrixA, &sphereA);
        switch (kindB) {
        case 0x96:
            collisionBoxSphere(boxB, matrixB, &sphereB);
            found = spheresAreOverlapping(&sphereB, &sphereA, &distanceSquared);
            if (found) {
                copyXyz(&normal, vec3Sub(sphereB, sphereA));
                vec3Normalize(&normal);
                subtractFrom(&contact->mNormal, normal);
                copyXyz(&contact->mPoint, vec3Add(sphereA, vec4Scale(normal, sphereA.w)));
                contact->mPoint.w = 1.0f;
            }
            break;
        case 0x97:
            collisionBoxPlacedCapsule(boxB, matrixB, &capsuleB);
            found = capsuleIntersectSphere(&capsuleB, &sphereA, &pointA);
            if (found) {
                copyXyz(&normal, vec3Sub(pointA, sphereA));
                vec3Normalize(&normal);
                subtractFrom(&contact->mNormal, normal);
                copyXyz(&contact->mPoint, vec3Add(sphereA, vec4Scale(normal, sphereA.w)));
                contact->mPoint.w = 1.0f;
            }
            break;
        default: {
            sSphere local;
            sphereConstruct(&local);
            matrixInverseTransformPoint(&sphereA, matrixB, &local);
            local.w = sphereA.w;
            found = boundsIntersectSphere(boxB, &local, &pointA);
            matrixTransformPoint(&pointA, matrixB, &pointA);
            if (found) {
                copyXyz(&normal, vec3Sub(pointA, matrixB->mRow[3]));
                vec4Copy(&gContactHitPoint, &pointA);
                vec4Copy(&contact->mPoint, &pointA);
                contact->mPenetration = -1.0f;
                addTo(&contact->mNormal, faceAxisOutOfLine(boxB, &normal, matrixB));
            }
            break;
        }
        }
        break;
    case 0x97:
        collisionBoxPlacedCapsule(boxA, matrixA, &capsuleA);
        switch (kindB) {
        case 0x96:
            collisionBoxSphere(boxB, matrixB, &sphereB);
            found = capsuleIntersectSphere(&capsuleA, &sphereB, &pointA);
            if (found) {
                copyXyz(&normal, vec3Sub(pointA, sphereB));
                vec3Normalize(&normal);
                addTo(&contact->mNormal, normal);
                vec4Copy(&contact->mPoint, &pointA);
                contact->mPoint.w = 1.0f;
                contact->mPenetration = -1.0f;
            }
            break;
        case 0x97:
            collisionBoxPlacedCapsule(boxB, matrixB, &capsuleB);
            found = capsuleIntersectCapsule(&capsuleA, &capsuleB, &pointA, &pointB);
            if (found) {
                addTo(&contact->mNormal, pointB);
                vec4Copy(&contact->mPoint, &pointA);
                contact->mPenetration = -1.0f;
            }
            break;
        default:
            found = capsuleIntersectBounds(&capsuleA, boxB, matrixB, &pointA, &pointB);
            if (found) {
                addTo(&contact->mNormal, pointB);
                vec4Copy(&contact->mPoint, &pointA);
                contact->mPenetration = -1.0f;
            }
            break;
        }
        break;
    default:
        switch (kindB) {
        case 0x96: {
            collisionBoxSphere(boxB, matrixB, &sphereB);
            sSphere local;
            sphereConstruct(&local);
            matrixInverseTransformPoint(&sphereB, matrixA, &local);
            local.w = sphereB.w;
            found = boundsIntersectSphere(boxA, &local, &pointA);
            matrixTransformPoint(&pointA, matrixA, &pointA);
            if (found) {
                copyXyz(&normal, vec3Sub(pointA, matrixA->mRow[3]));
                vec4Copy(&gContactHitPoint, &pointA);
                vec4Copy(&contact->mPoint, &pointA);
                contact->mPenetration = -1.0f;
                subtractFrom(&contact->mNormal, faceAxisOutOfLine(boxA, &normal, matrixA));
            }
            break;
        }
        case 0x97:
            collisionBoxPlacedCapsule(boxB, matrixB, &capsuleB);
            found = capsuleIntersectBounds(&capsuleB, boxA, matrixA, &pointA, &pointB);
            if (found) {
                addTo(&contact->mNormal, pointB);
                vec4Copy(&contact->mPoint, &pointA);
                contact->mPenetration = -1.0f;
            }
            break;
        default:
            if (!boundsHasNoExtent(boxB)) {
                found = boundsAreBoxesIntersecting(boxB, matrixB, boxA, matrixA);
            }
            if (found) {
                found = boundsIntersectBoxesByEdges(boxB, matrixB, boxA, matrixA, &pointA);
                if (found) {
                    copyXyz(&normal, vec3Sub(pointA, matrixB->mRow[3]));
                    vec4Copy(&gContactHitPoint, &pointA);
                    vec4Copy(&contact->mPoint, &pointA);
                    contact->mPenetration = -1.0f;
                    addTo(&contact->mNormal, faceAxisOutOfLine(boxB, &normal, matrixB));
                }
            }
            break;
        }
        break;
    }
    return found;
}

// constructor of the sphere (empty)
extern "C" void sphereConstruct(sSphere*) {}

// a box placed by a matrix against a shape's contact tree (or its solid)
bool collisionBoxVsShape(const sBounds* box, const sMatrix* matrix, sCollisionShape* shape, sContact* contact) {
    bool result = false;
    if (!shape) {
        return false;
    }
    u16 kind;
    sContactNode* nodes = collisionShapeGetTree(shape, &kind);
    if (nodes) {
        gContactShapeHasTree = 1;
    } else {
        gContactShapeHasTree = 0;
        nodes = shape->mSolid;
    }
    if (shape) {
        result = collisionBoxVsNodes(1, box, matrix, contact, nodes);
    }
    return result;
}

// The segment against a sphere (centre xyz, radius w): the nearer crossing within the segment; a miss gives the origin.
static inline bool segmentHitsSphere(const sVector4* sphere, const sSegment* segment, sVector4* point) {
    bool hit = false;
    do {
        f32 reach = sphere->x + sphere->w;
        if (segment->mStart.x > reach && segment->mEnd.x > reach) {
            break;
        }
        reach = sphere->x - sphere->w;
        if (segment->mStart.x < reach && segment->mEnd.x < reach) {
            break;
        }
        reach = sphere->z + sphere->w;
        if (segment->mStart.z > reach && segment->mEnd.z > reach) {
            break;
        }
        reach = sphere->z - sphere->w;
        if (segment->mStart.z < reach && segment->mEnd.z < reach) {
            break;
        }
        reach = sphere->y + sphere->w;
        if (segment->mStart.y > reach && segment->mEnd.y > reach) {
            break;
        }
        reach = sphere->y - sphere->w;
        if (segment->mStart.y < reach && segment->mEnd.y < reach) {
            break;
        }
        {
            sVector4 direction = psSub3(segment->mEnd, segment->mStart);
            sVector4 toStart = psSub3(segment->mStart, *sphere);
            f32 length = vecLength(&direction);
            if (length != 0.0f) {
                divideByLength(direction, length);
            }
            f32 b = 2.0f * (direction.x * toStart.x + direction.y * toStart.y + direction.z * toStart.z);
            f32 c = (toStart.x * toStart.x + toStart.y * toStart.y + toStart.z * toStart.z) - sphere->w * sphere->w;
            f32 discriminant = b * b - 4.0f * c;
            if (discriminant >= 0.0f) {
                f32 root = psSqrtNewton(discriminant);
                f32 near = (-b - root) / 2.0f;
                f32 far = (root - b) / 2.0f;
                f32 t = -1.0f;
                if (near > 0.0f) {
                    if (near < length) {
                        t = near;
                    }
                }
                if (far < near) {
                    if (far > 0.0f) {
                        if (far < length) {
                            t = far;
                        }
                    }
                }
                if (t > 0.0f) {
                    hit = true;
                    assign(*point, psAdd3(segment->mStart, scaled(direction, t)));
                    return hit;
                }
            }
        }
    } while (0);
    hit = false;
    psCopyVec4(point, &gOrigin);
    return hit;
}

// callback of the segment walk (treeWalk over a shape's contact tree, parent = the node above): crosses the
// segment with the node's body (sphere, capsule or box) and keeps the crossing nearest to the segment's start in the query
void collisionSegmentWalkCallback(sContactNode* node, sContactNode* parent, sSegmentQuery* query) {
    if (!node->mpInfo) {
        return;
    }
    if (!objtagCollideFlag(node->mpInfo->mKind)) {
        return;
    }
    bool hit;
    sVector4 point;
    switch (node->mpInfo->mKind) {
    case 0x96:
        hit = segmentHitsSphere(&node->mSphere, query->mpSegment, &point);
        break;
    case 0x97: {
        sCapsule capsule;
        collisionBoxPlacedCapsule(&node->mpInfo->mBox, &node->mTransform, &capsule);
        hit = capsuleIntersectSegment(&capsule, query->mpSegment, &point);
        break;
    }
    default:
        hit = boundsIntersectSegment(&node->mpInfo->mBox, query->mpSegment, &node->mTransform, &point);
        psXformDirInPlace(&point, &point, &node->mTransform);
        psAddVec3(&point, &point, &node->mTransform.mRow[3]);
        break;
    }
    if (hit) {
        if (query->mpNode) {
            sVector4* best = &query->mPoint;
            sVector4 toOld = psSub3Pairs(query->mpSegment->mStart, *best);
            f32 oldDistance = vecLengthSq(&toOld);
            sVector4 toNew = psSub3(query->mpSegment->mStart, point);
            if (vecLengthSq(&toNew) < oldDistance) {
                query->mpNode = node;
                query->mpParent = parent;
                psCopyVec4Pairs(*best, &point);
            }
        } else {
            query->mpNode = node;
            query->mpParent = parent;
            psCopyVec4Pairs(query->mPoint, &point);
        }
    }
}

f32 collisionScaleByTenth(f32 value) {
    return value * 0.1f;
}
