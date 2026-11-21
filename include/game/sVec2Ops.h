// The 2D screen vector's inline operations, shared by the HUD map and the controller screen page.
#ifndef GAME_SVEC2OPS_H
#define GAME_SVEC2OPS_H

#include "game/net/sVec2.h"
#include "game/fastSqrt.h"

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 fieldsOf(const sVec2& value) {
    sVec2 copy;
    copy.x = value.x;
    copy.y = value.y;
    return copy;
}

static inline sVec2 operator*(const sVec2& v, f32 factor) {
    sVec2 product;
    product.x = v.x * factor;
    product.y = v.y * factor;
    return product;
}

static inline f32 lengthOf(const sVec2& v) {
    return fastSqrt(v.x * v.x + v.y * v.y);
}

// |v| through fastSqrtIntoX
static inline f32 lengthIntoXOf(const sVec2& v) {
    return fastSqrtIntoX(v.x * v.x + v.y * v.y);
}

// v scaled to length 1 (zero when shorter than 1e-6)
static inline void normalise(sVec2& v) {
    f32 length = lengthIntoXOf(v);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x = v.x * scale;
        v.y = v.y * scale;
    } else {
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

static inline sVec2 copyOf(const sVec2& value) {
    return value;
}

#endif
