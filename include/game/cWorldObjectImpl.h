#ifndef GAME_CWORLDOBJECTIMPL_H
#define GAME_CWORLDOBJECTIMPL_H

// a coordinate of the sphere's centre plus / minus its radius: the bounds the segment's start is tested against first
static inline f32 plusRadius(const sSphere* sphere, f32 coordinate) { return coordinate + sphere->w; }
static inline f32 minusRadius(const sSphere* sphere, f32 coordinate) { return coordinate - sphere->w; }

// *t = the distance squared (-1 for a miss), *hit = the point (gOrigin for a miss)
extern "C" int segmentFindSphereHit(const sSphere* sphere, const sSegment* segment, f32* t, sVector4* hit) {
    if (!((segment->mStart.x > plusRadius(sphere, sphere->x) && segment->mEnd.x > sphere->x + sphere->w) ||
          (segment->mStart.x < minusRadius(sphere, sphere->x) && segment->mEnd.x < sphere->x - sphere->w) ||
          (segment->mStart.z > plusRadius(sphere, sphere->z) && segment->mEnd.z > sphere->z + sphere->w) ||
          (segment->mStart.z < minusRadius(sphere, sphere->z) && segment->mEnd.z < sphere->z - sphere->w) ||
          (segment->mStart.y > plusRadius(sphere, sphere->y) && segment->mEnd.y > sphere->y + sphere->w) ||
          (segment->mStart.y < minusRadius(sphere, sphere->y) && segment->mEnd.y < sphere->y - sphere->w))) {
        sVector4 dir = psSub3(segment->mEnd, segment->mStart);
        sVector4 offset = psSub3(segment->mStart, static_cast<const sVector4&>(*sphere));
        f32 length = vecLength(&dir);
        if (length != 0.0f) {
            if (length > 1e-6f) {
                f32 inv = 1.0f / length;
                dir.x = dir.x * inv;
                dir.y = dir.y * inv;
                dir.z = dir.z * inv;
            } else {
                dir.x = dir.y = dir.z = 0.0f;
            }
        }

        f32 b = 2.0f * (dir.x * offset.x + dir.y * offset.y + dir.z * offset.z);
        f32 c = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z - sphere->w * sphere->w;
        f32 discriminant = b * b - 4.0f * c;
        if (discriminant >= 0.0f) {
            f32 root = psSqrtNewton(discriminant);
            f32 near = (-b - root) / 2.0f;
            f32 dist = -1.0f;
            f32 far = (root - b) / 2.0f;
            if (near > 0.0f && near < length) {
                dist = near;
            }
            if (far < near && far > 0.0f && far < length) {
                dist = far;
            }
            if (dist > 0.0f) {
                sVector4 point = psAdd3(segment->mStart, psScale4XyFirst(dir, dist));
                psCopyVec4(hit, &point);
                *t = dist * dist;
                return 1;
            }
        }
    }
    *t = -1.0f;
    psCopyVec4(hit, &gOrigin);
    return 0;
}

#endif
