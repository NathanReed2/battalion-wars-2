// Float selects by difference (fsel on a - b).
#ifndef GAME_SCALAR_OPS_H
#define GAME_SCALAR_OPS_H

#include "game/gtypes.h"

// The selects themselves: the named difference and the fsel on it.
inline f32 maxSelect(f32 a, f32 b) { f32 d = a - b; return d >= 0.0f ? a : b; }
inline f32 minSelect(f32 a, f32 b) { f32 d = b - a; return d >= 0.0f ? a : b; }

// The selects written with returns over a difference inline.
inline f32 selectDifferenceOf(f32 a, f32 b) {
    return a - b;
}

inline f32 minSelectByReturn(f32 a, f32 b) {
    if (selectDifferenceOf(b, a) >= 0.0f) {
        return a;
    }
    return b;
}

inline f32 maxSelectByReturn(f32 a, f32 b) {
    if (selectDifferenceOf(a, b) >= 0.0f) {
        return a;
    }
    return b;
}

// the larger / the smaller of a and b
inline f32 maxByDifference(f32 a, f32 b) { return maxSelect(a, b); }
inline f32 minByDifference(f32 a, f32 b) { return minSelect(a, b); }

// x clamped to lo .. hi in place: each select an if writing x
inline f32 clampInPlace(f32 x, f32 lo, f32 hi) {
    f32 d = 0.0f;
    d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// clampInPlace's two steps as inlines of their own. Both return x as well.
inline f32 clampMaxInPlace(f32& x, f32 hi) {
    f32 d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    return x;
}

inline f32 clampMinInPlace(f32& x, f32 lo) {
    f32 d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

inline f32 clampInPlaceBySteps(f32 x, f32 lo, f32 hi) {
    clampMaxInPlace(x, hi);
    clampMinInPlace(x, lo);
    return x;
}

// x clamped to lo .. hi by two selects on the differences, hi first: x = hi - x >= 0 ? x : hi, then x - lo >= 0 ? x : lo.
// A NaN lo gives lo; clampByOd (vec_ops.h, the if form) gives x there.
inline f32 clampBySelects(f32 x, f32 lo, f32 hi) {
    x = (hi - x) >= 0.0f ? x : hi;
    return (x - lo) >= 0.0f ? x : lo;
}

// clampBySelects with each difference in a named d
inline f32 clampByNamedDifferences(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    x = d >= 0.0f ? x : hi;
    d = x - lo;
    return d >= 0.0f ? x : lo;
}

// x kept within [lo, hi], the lower bound first (the select rounded once, the result stored unrounded).
inline f32 clampLowThenHigh(f32 x, f32 lo, f32 hi) {
    f32 e;
    f32 d = x - lo;
    double m = d >= 0.0f ? x : lo;
    f32 y = m;
    e = hi - y;
    return e >= 0.0f ? y : hi;
}

#endif
