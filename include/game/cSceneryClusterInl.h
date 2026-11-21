// Inline functions of cSceneryCluster.cpp: the math helpers, then the four inline virtuals.
#ifndef GAME_CSCENERYCLUSTERINL_H
#define GAME_CSCENERYCLUSTERINL_H

// The math inlines (matrix and segment constructors, the shape of a sphere member, the general
// matrix inverse, the segment against sphere test) and the cSceneryCluster virtuals the class body defines inline.

extern "C" {

// the shape that owns the sphere member (mSphere); called by the shape queries (cSurfaceVehiclePhysics contactCallback,
// cAirVehiclePhysics) and by cSceneryCluster::hitsSegment
sCollisionShape* collisionShapeFromSphere(sVector4* sphere) {
    return (sCollisionShape*)((char*)sphere - offsetof(sCollisionShape, mSphere));
}

// cMatrix4x4's constructor, one parameter list for every caller's matrix type (sMatrix, cMatrix4x4,
// sPose, sActorMat34)
void __ct__10cMatrix4x4Fv(void*) {}

// a singular 3x3 part leaves out's rotation rows as they were
void matrixInverse(sMatrix* out, const sMatrix* m) {
    // the general inverse: the identity first, the rows scaled by argument pointers
    f32 det = m->mRow[2].z * (m->mRow[0].x * m->mRow[1].y) - m->mRow[1].z * (m->mRow[0].x * m->mRow[2].y)
        - m->mRow[2].z * (m->mRow[1].x * m->mRow[0].y) + m->mRow[0].z * (m->mRow[1].x * m->mRow[2].y)
        + m->mRow[1].z * (m->mRow[2].x * m->mRow[0].y) - m->mRow[0].z * (m->mRow[2].x * m->mRow[1].y);
    if (det != 0.0f) {
        f32 inverse = 1.0f / det;
        out->mRow[0].z = 0.0f;
        out->mRow[0].y = 0.0f;
        out->mRow[0].x = 1.0f;
        out->mRow[0].w = 0.0f;
        out->mRow[1].z = 0.0f;
        out->mRow[1].y = 1.0f;
        out->mRow[1].x = 0.0f;
        out->mRow[1].w = 0.0f;
        out->mRow[2].z = 1.0f;
        out->mRow[2].y = 0.0f;
        out->mRow[2].x = 0.0f;
        out->mRow[2].w = 0.0f;
        out->mRow[3].z = 0.0f;
        out->mRow[3].y = 0.0f;
        out->mRow[3].x = 0.0f;
        out->mRow[3].w = 1.0f;
        out->mRow[0].x = m->mRow[1].y * m->mRow[2].z - m->mRow[1].z * m->mRow[2].y;
        out->mRow[0].y = m->mRow[2].y * m->mRow[0].z - m->mRow[2].z * m->mRow[0].y;
        out->mRow[0].z = m->mRow[0].y * m->mRow[1].z - m->mRow[0].z * m->mRow[1].y;
        out->mRow[1].x = m->mRow[1].z * m->mRow[2].x - m->mRow[2].z * m->mRow[1].x;
        out->mRow[1].y = m->mRow[2].z * m->mRow[0].x - m->mRow[2].x * m->mRow[0].z;
        out->mRow[1].z = m->mRow[0].z * m->mRow[1].x - m->mRow[0].x * m->mRow[1].z;
        out->mRow[2].x = m->mRow[1].x * m->mRow[2].y - m->mRow[2].x * m->mRow[1].y;
        out->mRow[2].y = m->mRow[2].x * m->mRow[0].y - m->mRow[2].y * m->mRow[0].x;
        out->mRow[2].z = m->mRow[0].x * m->mRow[1].y - m->mRow[1].x * m->mRow[0].y;
        psScaleVec4Pairs(&out->mRow[0], &out->mRow[0], inverse);
        psScaleVec4Pairs(&out->mRow[1], &out->mRow[1], inverse);
        psScaleVec4Pairs(&out->mRow[2], &out->mRow[2], inverse);
    }
    turnDirection(&out->mRow[3], &m->mRow[3], out);
    psScaleVec4Pairs(&out->mRow[3], &out->mRow[3], -1.0f);
}

// the segment against the sphere: the nearer root of |start + t dir - centre|^2 = r^2 within the segment, its point and t^2;
// a miss gives -1 and the origin
static inline bool segmentHitsSphere(const sSphere* sphere, const sSegment* segment, f32* distanceSquared, sVector4* point) {
    bool hit;
    do {
        f32 bound = sphere->x + sphere->w;
        if (segment->mStart.x > bound && segment->mEnd.x > bound) {
            break;
        }
        bound = sphere->x - sphere->w;
        if (segment->mStart.x < bound && segment->mEnd.x < bound) {
            break;
        }
        bound = sphere->z + sphere->w;
        if (segment->mStart.z > bound && segment->mEnd.z > bound) {
            break;
        }
        bound = sphere->z - sphere->w;
        if (segment->mStart.z < bound && segment->mEnd.z < bound) {
            break;
        }
        bound = sphere->y + sphere->w;
        if (segment->mStart.y > bound && segment->mEnd.y > bound) {
            break;
        }
        bound = sphere->y - sphere->w;
        if (segment->mStart.y < bound && segment->mEnd.y < bound) {
            break;
        }
        {
            sVector4 direction = psSub3(segment->mEnd, segment->mStart);
            sVector4 offset = psSub3<sVector4>(segment->mStart, *sphere);
            f32 length = vecLength(&direction);
            if (length != 0.0f) {
                if (length > 1e-6f) {
                    f32 scale = 1.0f / length;
                    direction.x *= scale;
                    direction.y *= scale;
                    direction.z *= scale;
                } else {
                    direction.x = direction.y = direction.z = 0.0f;
                }
            }
            // t^2 + b t + c = 0 along the unit direction
            f32 b = 2.0f * (direction.x * offset.x + direction.y * offset.y + direction.z * offset.z);
            f32 c = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z - sphere->w * sphere->w;
            f32 discriminant = b * b - 4.0f * c;
            if (discriminant >= 0.0f) {
                f32 root = psSqrtNewton(discriminant);
                f32 tNear = (-b - root) / 2.0f;
                f32 tFar = (root - b) / 2.0f;
                f32 t = -1.0f;
                if (tNear > 0.0f && tNear - length < 0.0f) {
                    t = tNear;
                }
                if (tFar < tNear && tFar > 0.0f && tFar - length < 0.0f) {
                    t = tFar;
                }
                if (t > 0.0f) {
                    hit = true;
                    sVector4 hitPoint = psAdd3(segment->mStart, scaled(direction, t));
                    psCopyVec4HiFirst(point, &hitPoint);
                    *distanceSquared = t * t;
                    return hit;
                }
            }
        }
    } while (0);
    hit = false;
    *distanceSquared = -1.0f;
    psCopyVec4(point, &gOrigin);
    return hit;
}

// a start inside the sphere hits at once (distance 0, the start); a miss gives -1 and the origin
bool sphereIntersectSegment(const sSphere* sphere, const sSegment* segment, f32* distanceSquared, sVector4* point) {
    bool hit = segmentHitsSphere(sphere, segment, distanceSquared, point);
    if (!hit) {
        sVector4 offset = psSub3<sVector4>(segment->mStart, *sphere);
        f32 radiusSquared = sphere->w * sphere->w;
        if (psLengthSq3(&offset) <= radiusSquared) {
            psCopyVec4HiFirst(point, &segment->mStart);
            hit = true;
            *distanceSquared = 0.0f;
        }
    }
    return hit;
}

// the empty constructor of a segment
void sSegmentConstruct(sSegment*) {}

}

// a type mask
inline int cSceneryCluster::getUpdateKey() {
    return 0x80000000;
}

// a type mask
inline int cSceneryCluster::getDrawKey() {
    return 0x80000000;
}

inline bool cSceneryCluster::isIndestructible() {
    return true;
}

inline int cSceneryCluster::countBrokenPieces() {
    return 0;
}

#endif
