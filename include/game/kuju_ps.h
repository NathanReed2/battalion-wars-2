// Paired-single helpers: vector, matrix and colour operations on the Gekko's paired-single unit (float pairs
// through GQR0 unless a helper names another quantisation register). The by-value forms are templates on the
// 4-float vector type.
#ifndef GAME_KUJU_PS_H
#define GAME_KUJU_PS_H

#include "game/gtypes.h"
#include "game/msl_math_calls.h"

// dst = src, 16 bytes copied as two float pairs
inline void psCopyVec4(register void* dst, register const void* src) {
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 8(dst), 0, 0
    }
}

// psCopyVec4 with the parameters in (src, dst) order
inline void psCopyVec4SrcFirst(register const void* src, register void* dst) {
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 8(dst), 0, 0
    }
}

// psCopyVec4 to two destinations from one load of the pairs
inline void psCopyVec4Twice(register void* dst, register void* dst2, register const void* src) {
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 8(dst), 0, 0
        psq_st lo, 0(dst2), 0, 0
        psq_st hi, 8(dst2), 0, 0
    }
}

// dst = src, 16 bytes, each destination pair written through a pointer of its own
template <class V> inline void psCopyVec4Pairs(V& dst, register const void* src) {
    register f32* dlo = &dst.x;
    register f32* dhi = &dst.z;
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dlo), 0, 0
        psq_st hi, 0(dhi), 0, 0
    }
}

// dst = src for a 4 x 4 matrix, copied row by row as float pairs
template <class M> inline void psCopyMtx44(M* dst, register const void* src) {
    register f32* d0 = (f32*)dst;
    register f32* d1 = (f32*)dst + 2;
    register f32* d2 = (f32*)dst + 4;
    register f32* d3 = (f32*)dst + 6;
    register f32* d4 = (f32*)dst + 8;
    register f32* d5 = (f32*)dst + 10;
    register f32* d6 = (f32*)dst + 12;
    register f32* d7 = (f32*)dst + 14;
    register f32 hi0, lo0, hi1, lo1, hi2, lo2, hi3, lo3;
    asm {
        psq_l lo0, 0x00(src), 0, 0
        psq_l hi0, 0x08(src), 0, 0
        psq_st lo0, 0(d0), 0, 0
        psq_st hi0, 0(d1), 0, 0
        psq_l lo1, 0x10(src), 0, 0
        psq_l hi1, 0x18(src), 0, 0
        psq_st lo1, 0(d2), 0, 0
        psq_st hi1, 0(d3), 0, 0
        psq_l lo2, 0x20(src), 0, 0
        psq_l hi2, 0x28(src), 0, 0
        psq_st lo2, 0(d4), 0, 0
        psq_st hi2, 0(d5), 0, 0
        psq_l lo3, 0x30(src), 0, 0
        psq_l hi3, 0x38(src), 0, 0
        psq_st lo3, 0(d6), 0, 0
        psq_st hi3, 0(d7), 0, 0
    }
}

// dst = src for a 4 x 4 matrix, all rows loaded before any is stored; row 3 stored through its own address
inline void psCopyMtx44Row3(register void* dst, register const void* src) {
    register f32 hi0, lo0, hi1, lo1, hi2, lo2, hi3, lo3;
    register void* dst3 = (char*)dst + 0x30;
    asm {
        psq_l lo0, 0x00(src), 0, 0
        psq_l hi0, 0x08(src), 0, 0
        psq_l lo1, 0x10(src), 0, 0
        psq_l hi1, 0x18(src), 0, 0
        psq_l lo2, 0x20(src), 0, 0
        psq_l hi2, 0x28(src), 0, 0
        psq_l lo3, 0x30(src), 0, 0
        psq_l hi3, 0x38(src), 0, 0
        psq_st lo0, 0x00(dst), 0, 0
        psq_st hi0, 0x08(dst), 0, 0
        psq_st lo1, 0x10(dst), 0, 0
        psq_st hi1, 0x18(dst), 0, 0
        psq_st lo2, 0x20(dst), 0, 0
        psq_st hi2, 0x28(dst), 0, 0
        psq_st lo3, 0x00(dst3), 0, 0
        psq_st hi3, 0x08(dst3), 0, 0
    }
}

// x*x + y*y + z*z
inline f32 psLengthSq3(register const void* v) {
    register f32 xy, z, sq, s, sum;
    asm {
        psq_l xy, 0(v), 0, 0
        lfs z, 8(v)
        ps_mul sq, xy, xy
        ps_sum0 s, sq, sq, sq
        fmadds sum, z, z, s
    }
    return sum;
}

// x*x + y*y + z*z, z read in C
inline f32 psLengthSq3ZInC(register const void* v) {
    register f32 xy, sq, s, sum;
    register f32 z = ((const f32*)v)[2];
    asm {
        psq_l xy, 0(v), 0, 0
        ps_mul sq, xy, xy
        ps_sum0 s, sq, sq, sq
        fmadds sum, z, z, s
    }
    return sum;
}

// |a - b|^2 over xyz
inline f32 psDistSq3(register const void* a, register const void* b) {
    register const f32* az = (const f32*)a + 2;
    register const f32* bz = (const f32*)b + 2;
    register f32 d, sum, sq, dzw, dxy, bzw, bxy, azw, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l azw, 0(az), 0, 0
        psq_l bzw, 0(bz), 0, 0
        ps_sub dxy, axy, bxy
        ps_sub dzw, azw, bzw
        ps_mul sq, dxy, dxy
        ps_sum0 sum, sq, sq, sq
        ps_madds0 d, dzw, dzw, sum
    }
    return d;
}

// |a - b|^2 over xyz (b's pairs loaded first)
inline f32 psDistSq3BFirst(register const void* a, register const void* b) {
    register const f32* az = (const f32*)a + 2;
    register const f32* bz = (const f32*)b + 2;
    register f32 d, sum, sq, dzw, azw, bzw, dxy, axy, bxy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l azw, 0(az), 0, 0
        psq_l bzw, 0(bz), 0, 0
        ps_sub dxy, axy, bxy
        ps_sub dzw, azw, bzw
        ps_mul sq, dxy, dxy
        ps_sum0 sum, sq, sq, sq
        ps_madds0 d, dzw, dzw, sum
    }
    return d;
}

// Two spheres (centre xyz, radius w) overlap: |a - b|^2 into *distanceSquared, true when below (a.w + b.w)^2
inline bool psSpheresOverlap(register const void* a, register const void* b, f32* distanceSquared) {
    register const f32* az = (const f32*)a + 2;
    register const f32* bz = (const f32*)b + 2;
    register f32 dzw, reach, sq, sum, d, dxy, bzw, azw, bxy, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l azw, 0(az), 0, 0
        psq_l bzw, 0(bz), 0, 0
        ps_sub dxy, axy, bxy
        ps_sub dzw, azw, bzw
        ps_mul sq, dxy, dxy
        ps_sum0 sum, sq, sq, sq
        ps_madds0 d, dzw, dzw, sum
    }
    *distanceSquared = d;
    reach = ((const f32*)a)[3] + ((const f32*)b)[3];
    reach *= reach;
    return *distanceSquared < reach;
}

// a . b over xyz
inline f32 psDot3(register const void* a, register const void* b) {
    register f32 axy, az, bxy, p, bz, s, r;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        lfs az, 8(a)
        ps_mul p, axy, bxy
        lfs bz, 8(b)
        ps_sum0 s, p, p, p
        fmadds r, az, bz, s
    }
    return r;
}

// d.xyz = a.xyz - b.xyz, the differences written over a's values
inline void psSubVec3Fn(register void* d, register const void* a, register const void* b) {
    register f32 bz, bxy, az, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_sub axy, axy, bxy
        ps_sub az, az, bz
        psq_st axy, 0(d), 0, 0
        stfs az, 8(d)
    }
}

// d.xyz = a.xyz - b.xyz, d.w untouched
inline void psSubVec3(register void* d, register const void* a, register const void* b) {
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_sub rxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_sub rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
}

// a - b by value over xyz, w from a
template <class V> inline V psSub3Fn(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 bz, bxy, az, axy;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_sub axy, axy, bxy
        ps_sub bz, az, bz
        psq_st axy, 0(d), 0, 0
        stfs bz, 8(d)
    }
    t.w = a.w;
    return t;
}

// a + b by value over xyz, w from a
template <class V> inline V psAdd3(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_add rxy, axy, bxy
        ps_add rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// a - b by value over xyz, w from a
template <class V> inline V psSub3(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_sub rxy, axy, bxy
        ps_sub rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// psSub3 that also does *store = value between the xy and z stores
template <class V> inline V psSub3StoreBetween(const V& a, const V& b, f32* store, f32 value) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_sub rxy, axy, bxy
        ps_sub rz, az, bz
        psq_st rxy, 0(d), 0, 0
    }
    *store = value;
    asm {
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// a + b by value over xyz, w from a; z added in a second step
template <class V> inline V psAdd3SplitZ(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_add rxy, axy, bxy
        psq_st rxy, 0(d), 0, 0
    }
    register f32* dz = &t.z;
    asm {
        ps_add rz, az, bz
        stfs rz, 0(dz)
    }
    t.w = a.w;
    return t;
}

// a + b by value over xyz, w from a; a's pairs loaded in a step of their own
template <class V> inline V psAdd3SplitA(const V& a, const V& b) {
    V t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l az, 8(pa), 0, 0
    }
    register V* d = &t;
    asm {
        psq_l bxy, 0(pb), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_add rxy, axy, bxy
        ps_add rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// *out = -in over xyz, w kept
template <class V> inline void psNeg3(V* out, const V& in) {
    V t;
    register const V* p = &in;
    register f32 xy, z, nxy, nz;
    asm {
        psq_l xy, 0(p), 0, 0
    }
    register V* d = &t;
    register V* dz = &t;
    asm {
        psq_l z, 8(p), 0, 0
        ps_neg nxy, xy
        ps_neg nz, z
        psq_st nxy, 0(d), 0, 0
        stfs nz, 8(dz)
    }
    t.w = in.w;
    *out = t;
}

// a + b by value over xyz, w from a
template <class V> inline V psAdd3Fn(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 bz, bxy, az, axy;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_add axy, axy, bxy
        ps_add bz, az, bz
        psq_st axy, 0(d), 0, 0
        stfs bz, 8(d)
    }
    t.w = a.w;
    return t;
}

// a - b by value over xyz, w from a, each float pair read through a pointer of its own
template <class V> inline V psSub3Pairs(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const f32* alo = &a.x;
    register const f32* ahi = &a.z;
    register const f32* blo = &b.x;
    register const f32* bhi = &b.z;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(alo), 0, 0
        psq_l az, 0(ahi), 0, 0
        psq_l bz, 0(bhi), 0, 0
        ps_sub rz, az, bz
        psq_l bxy, 0(blo), 0, 0
        ps_sub rxy, axy, bxy
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// a + b by value over xyz, w from a, each float pair read through a pointer of its own
template <class V> inline V psAdd3Pairs(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const f32* alo = &a.x;
    register const f32* ahi = &a.z;
    register const f32* blo = &b.x;
    register const f32* bhi = &b.z;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(alo), 0, 0
        psq_l az, 0(ahi), 0, 0
        psq_l bz, 0(bhi), 0, 0
        ps_add rz, az, bz
        psq_l bxy, 0(blo), 0, 0
        ps_add rxy, axy, bxy
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// d = v * s, all four lanes
inline void psScaleVec4(register void* d, register const void* v, register f32 s) {
    register f32 rzw, rxy, zw, xy;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
}

// d = v * s, all four lanes (zw first)
inline void psScaleVec4RzwFirst(register void* d, register const void* v, register f32 s) {
    register f32 rxy, rzw, zw, xy;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
}

// d = m with its three rotation rows times s and its position row copied
inline void psScaleMtx44Rows3(register void* d, register const void* m, register f32 s) {
    register f32 rzw2, rxy2, rzw1, rxy1, rzw0, rxy0, zw3, xy3, zw2, xy2, zw1, xy1, zw0, xy0;
    asm {
        psq_l xy0, 0x00(m), 0, 0
        psq_l zw0, 0x08(m), 0, 0
        ps_muls0 rxy0, xy0, s
        ps_muls0 rzw0, zw0, s
        psq_st rxy0, 0x00(d), 0, 0
        psq_st rzw0, 0x08(d), 0, 0
        psq_l xy1, 0x10(m), 0, 0
        psq_l zw1, 0x18(m), 0, 0
        ps_muls0 rxy1, xy1, s
        ps_muls0 rzw1, zw1, s
        psq_st rxy1, 0x10(d), 0, 0
        psq_st rzw1, 0x18(d), 0, 0
        psq_l xy2, 0x20(m), 0, 0
        psq_l zw2, 0x28(m), 0, 0
        ps_muls0 rxy2, xy2, s
        ps_muls0 rzw2, zw2, s
        psq_st rxy2, 0x20(d), 0, 0
        psq_st rzw2, 0x28(d), 0, 0
        psq_l xy3, 0x30(m), 0, 0
        psq_l zw3, 0x38(m), 0, 0
        psq_st xy3, 0x30(d), 0, 0
        psq_st zw3, 0x38(d), 0, 0
    }
}

// v * s by value, all four lanes
template <class V> inline V psScale4(const V& a, register f32 s) {
    V t;
    register V* d = &t;
    register const V* v = &a;
    register f32 rzw, rxy, zw, xy;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    return t;
}

// d = v.x * m[0] + v.y * m[1] + v.z * m[2] + m[3]: a point through a matrix of four 16-byte rows
template <class D> inline void psXformPoint(D* dst, register const void* v, register const void* m) {
    register f32* d = (f32*)dst;
    register f32* dz = (f32*)dst + 2;
    register f32 vxy, vzw, m0xy, m3xy, m1xy, m2xy, m0zw, m3zw, m1zw, m2zw, xy1, xy0, zw0, xy, zw1, zw;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m3xy, 0x30(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m3zw, 0x38(m), 0, 0
        ps_madds0 xy0, m0xy, vxy, m3xy
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 zw0, m0zw, vxy, m3zw
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 zw, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        psq_st zw, 0(dz), 0, 0
    }
}

// Loads that are never used: a scheduling barrier between two asm blocks
inline void psCutPad(register const void* p) {
    register f32 dead;
    asm {
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
        psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0; psq_l dead, 0(p), 0, 0
    }
}

// psXformPoint in place
template <class D> inline void psXformPointInPlace(D* p, register const void* m) {
    register f32* pz = (f32*)p + 2;
    psCutPad(pz);
    register f32* pxy = (f32*)p;
    register f32 vxy, vzw, m0xy, m3xy, m1xy, m2xy, m0zw, m3zw, m1zw, m2zw, xy1, xy0, zw0, xy, zw1, zw;
    asm {
        psq_l vxy, 0(pxy), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m3xy, 0x30(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m3zw, 0x38(m), 0, 0
        ps_madds0 xy0, m0xy, vxy, m3xy
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 zw0, m0zw, vxy, m3zw
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        psq_l vzw, 0(pz), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 zw, m2zw, vzw, zw1
        psq_st xy, 0(pxy), 0, 0
        psq_st zw, 0(pz), 0, 0
    }
}

// psXformPoint, xy sums first
inline void psXformPointXyLow(register void* d, register const void* v, register const void* m) {
    register f32 m3zw, m1zw, m0zw, m1xy, m2xy, zw0, zw, xy0, vzw, m2zw, zw1, xy1, xy, vxy, m3xy, m0xy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m3xy, 0x30(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m3zw, 0x38(m), 0, 0
        ps_madds0 xy0, m0xy, vxy, m3xy
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 zw0, m0zw, vxy, m3zw
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 zw, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        psq_st zw, 8(d), 0, 0
    }
}

// psXformPoint, xy sums first (row 3's zw loaded late)
inline void psXformPointXyLowOrder2(register void* d, register const void* v, register const void* m) {
    register f32 m1zw, m0zw, m1xy, m2xy, zw0, zw, xy0, vzw, m2zw, zw1, xy1, xy, m3zw, vxy, m3xy, m0xy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m3xy, 0x30(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m3zw, 0x38(m), 0, 0
        ps_madds0 xy0, m0xy, vxy, m3xy
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 zw0, m0zw, vxy, m3zw
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 zw, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        psq_st zw, 8(d), 0, 0
    }
}

// psXformPoint, xy sums first, the stored xy read back
inline void psXformPointXyLowXyAgain(register void* d, register const void* v, register const void* m) {
    register f32 m1xy, m0xy, m0zw, m3xy, m3zw, vzw, m1zw, m2xy, xy0, m2zw, zw0, xy, zw, zw1, xy1, vxy;
    register f32 xy2;
    register const volatile f32* pv = (const volatile f32*)d;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m3xy, 0x30(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m3zw, 0x38(m), 0, 0
        ps_madds0 xy0, m0xy, vxy, m3xy
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 zw0, m0zw, vxy, m3zw
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 zw, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        psq_l xy2, 0(pv), 0, 0
        psq_st zw, 8(d), 0, 0
    }
}

// m = src with rows 0-2 times s, then d = v.xyz through m and d.w = v.w * s
inline void psCopyScaleXformPoint(register void* d, register const void* v, register void* m, register const void* src,
                                  register f32 s) {
    register f32* p1;
    register f32* p2;
    register f32 xy, vxy, vzw, txy, tzw, s0zw, h0, h1, h2, h3, h4, h5, m3zw, m3xy, rad;
    register const volatile f32* vsrc = (const volatile f32*)src;
    register volatile f32* wm = (volatile f32*)m;
    asm {
        psq_l h0, 8(src), 0, 0
        volatile
        addi p1, m, 0x18
        nonvolatile
        psq_l h1, 0(src), 0, 0
        volatile
        addi p2, m, 0x28
        nonvolatile
    }
    asm {
        psq_st h0, 8(m), 0, 0
        psq_st h1, 0(m), 0, 0
        psq_l h2, 0x18(src), 0, 0
        psq_st h2, 0(p1), 0, 0
        psq_l m3xy, 0x30(src), 0, 0
        psq_l h3, 0x10(vsrc), 0, 0
        psq_st h3, 0x10(m), 0, 0
        psq_l h4, 0x28(src), 0, 0
        psq_l h5, 0x20(src), 0, 0
        psq_st h4, 0(p2), 0, 0
        psq_st h5, 0x20(m), 0, 0
        psq_l m3zw, 0x38(src), 0, 0
        psq_st m3xy, 0x30(wm), 0, 0
        psq_st m3zw, 0x38(m), 0, 0
        ps_muls0 s0zw, h0, s
        ps_muls0 h0, h1, s
        ps_muls0 h1, h2, s
        ps_muls0 h2, h3, s
        ps_muls0 h3, h4, s
        ps_muls0 h4, h5, s
        psq_st h0, 0(m), 0, 0
        psq_st s0zw, 8(m), 0, 0
        psq_st h2, 0x10(m), 0, 0
        psq_st h1, 0(p1), 0, 0
        psq_st h4, 0x20(m), 0, 0
        psq_st h3, 0(p2), 0, 0
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 8(v), 0, 0
        ps_madds0 tzw, s0zw, vxy, m3zw
        ps_madds0 txy, h0, vxy, m3xy
        ps_madds1 tzw, h1, vxy, tzw
        ps_madds1 txy, h2, vxy, txy
        ps_madds0 h5, h3, vzw, tzw
        ps_madds0 xy, h4, vzw, txy
        psq_st h5, 8(d), 0, 0
        psq_st xy, 0(d), 0, 0
        lfs rad, 12(v)
        fmuls rad, rad, s
        stfs rad, 12(d)
    }
}

// psXformPoint by column halves: the xy rows summed and stored before the zw rows are loaded
template <class V> inline void psXformPointXyFirstChain(V* d, register const void* v, register const void* m) {
    register f32* dxy = &d->x;
    register f32 vxy, m0xy, txy, m1xy, vzw, m2xy, axy, bxy, m0zw, tzw, m1zw, m2zw, azw, bzw, cxy, czw;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l txy, 0x30(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 axy, m0xy, vxy, txy
        psq_l vzw, 0x8(v), 0, 0
        ps_madds1 bxy, m1xy, vxy, axy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds0 cxy, m2xy, vzw, bxy
        psq_st cxy, 0(dxy), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l tzw, 0x38(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds0 azw, m0zw, vxy, tzw
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 bzw, m1zw, vxy, azw
    }
    register f32* dzw = &d->z;
    asm {
        ps_madds0 czw, m2zw, vzw, bzw
        psq_st czw, 0(dzw), 0, 0
    }
}

// psXformPointXyFirstChain with the zw rows read through pointers the caller passes
template <class V>
inline void psXformPointXyFirstChainZwRows(register const void* v, register const void* m, register const f32* r3zw,
                                           register const f32* r2zw, register const f32* r1zw, register const f32* r0zw,
                                           V* d) {
    register f32* dxy = &d->x;
    register f32 vxy, m0xy, txy, m1xy, vzw, m2xy, axy, bxy, cxy, m0zw, tzw, m1zw, m2zw, azw, bzw, czw;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l txy, 0x30(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_madds0 axy, m0xy, vxy, txy
        psq_l vzw, 0x8(v), 0, 0
        ps_madds1 bxy, m1xy, vxy, axy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds0 cxy, m2xy, vzw, bxy
        psq_st cxy, 0(dxy), 0, 0
        psq_l m0zw, 0(r0zw), 0, 0
        psq_l tzw, 0(r3zw), 0, 0
        psq_l m1zw, 0(r1zw), 0, 0
        ps_madds0 azw, m0zw, vxy, tzw
        psq_l m2zw, 0(r2zw), 0, 0
        ps_madds1 bzw, m1zw, vxy, azw
    }
    register f32* dzw = &d->z;
    asm {
        ps_madds0 czw, m2zw, vzw, bzw
        psq_st czw, 0(dzw), 0, 0
    }
}

// d.xyz = v.x * m[0] + v.y * m[1] + v.z * m[2], d.w = v.w: a direction through a matrix, no translation
inline void psXformDir(register void* d, register const void* v, register const void* m) {
    register f32 m1zw, m1xy, vxy, m2zw, m2xy, vzw, zw1, zw0, z, xy1, m0zw, xy0, xy, m0xy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDir, usable with d == v
inline void psXformDirInPlace(register void* d, register const void* v, register const void* m) {
    register const f32* vz = (const f32*)v + 2;
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy1, xy, zw0, zw1, z;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0(vz), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDir with v's pairs already in registers
inline void psXformDirInPlacePairs(register void* d, register f32 vxy, register f32 vzw, register const void* v,
                                   register const void* m) {
    register f32 m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy1, xy, zw0, zw1, z;
    asm {
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDir with w stored before z
inline void psXformDirInPlaceWBeforeZ(register void* d, register const void* v, register const void* m) {
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy1, xy, zw0, zw1, z;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
    asm {
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
}

// psXformDir with z read through a pointer of its own
inline void psXformDirXyCut(register void* d, register const void* v, register const void* m) {
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy, xy1, z, zw0, zw1, w;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
    }
    psCutPad(v);
    register f32* dz = (f32*)d + 2;
    asm {
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 0(dz)
        lfs w, 0xc(v)
        stfs w, 0xc(d)
    }
}

// psXformDir with w stored after the xyz sums
inline void psXformDirWAfter(register void* d, register const void* v, register const void* m) {
    register f32 zw0, zw1, z, xy1, xy, xy0, m2zw, m1zw, m0zw, m2xy, m1xy, m0xy, vzw, vxy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 z, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDirWAfter (variant)
inline void psXformDirWAfterHigh(register void* d, register const void* v, register const void* m) {
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy, xy1, z, zw0, zw1;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 z, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDirWAfterHigh with the zw part after the xy store
inline void psXformDirWAfterHighZwCut(register void* d, register const void* v, register const void* m) {
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy, xy1, z, zw0, zw1;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m1xy, 0x10(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
    }
    psCutPad(v);
    register f32* dz = (f32*)d + 2;
    asm {
        ps_muls0 zw0, m0zw, vxy
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 0(dz)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDirWAfterHigh with z computed last
inline void psXformDirWAfterHighZLast(register void* d, register const void* v, register const void* m) {
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy, xy1, zw0, zw1, z;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m1zw, 0x18(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(m), 0, 0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 z, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDirWAfterHigh with each row pair read through a pointer of its own
template <class M> inline void psXformDirWAfterHighPairs(register void* d, register const void* v, M* mat) {
    register const f32* m0 = (const f32*)mat;
    register const f32* m0h = (const f32*)mat + 2;
    register const f32* m1 = (const f32*)mat + 4;
    register const f32* m1h = (const f32*)mat + 6;
    register const f32* m2 = (const f32*)mat + 8;
    register const f32* m2h = (const f32*)mat + 10;
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy, xy1, z, zw1, zw0;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(m0), 0, 0
        psq_l m0zw, 0x0(m0h), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m1xy, 0x0(m1), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m1zw, 0x0(m1h), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x0(m2), 0, 0
        psq_l m2zw, 0x0(m2h), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 z, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// out = point in the frame of the rigid matrix (the rotation transposed, the translation undone), w kept
inline void psMatrixInverseTransformPoint(const void* point, const void* matrix, void* out) {
    f32 inverse[16];
    const f32* m = static_cast<const f32*>(matrix);
    inverse[0] = m[0];
    inverse[1] = m[4];
    inverse[2] = m[8];
    inverse[3] = 0.0f;
    inverse[4] = m[1];
    inverse[5] = m[5];
    inverse[6] = m[9];
    inverse[7] = 0.0f;
    inverse[8] = m[2];
    inverse[9] = m[6];
    inverse[10] = m[10];
    inverse[11] = 0.0f;
    register f32* d = &inverse[12];
    register const f32* v = &m[12];
    register const f32* r = inverse;
    register f32 zw0, xy1, m1zw, z, m2zw, m1xy, xy0, m0zw, m0xy, vzw, vxy, m2xy, zw1, xy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0xy, 0x0(r), 0, 0
        psq_l m0zw, 0x8(r), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m1xy, 0x10(r), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m1zw, 0x18(r), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds1 zw1, m1zw, vxy, zw0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2xy, 0x20(r), 0, 0
        psq_l m2zw, 0x28(r), 0, 0
        ps_madds0 xy, m2xy, vzw, xy1
        ps_madds0 z, m2zw, vzw, zw1
        psq_st xy, 0(d), 0, 0
        stfs z, 8(d)
    }
    inverse[15] = m[15];
    inverse[12] = -inverse[12];
    inverse[13] = -inverse[13];
    inverse[14] = -inverse[14];
    psXformPoint(out, point, inverse);
}

// Reciprocal square root estimate of x as a float (frsqrte)
inline f32 rsqrtEstimate(register f32 x) {
    register f32 estimate;
    asm {
        frsqrte estimate, x
    }
    return estimate;
}

// m = the 4x4 identity
inline void psSetIdentity44(register void* m) {
    register f32 zero, b, a, one;
    one = 1.0f;
    asm {
        fsubs zero, one, one
        ps_merge00 a, one, one
        ps_merge00 b, one, one
        ps_merge00 one, zero, zero
        ps_merge00 zero, zero, zero
        ps_merge01 one, one, a
        ps_merge01 a, b, zero
        ps_sub b, one, one
        psq_st a, 0x00(m), 0, 0
        psq_st b, 0x08(m), 0, 0
        psq_st one, 0x10(m), 0, 0
        psq_st b, 0x18(m), 0, 0
        psq_st b, 0x20(m), 0, 0
        psq_st a, 0x28(m), 0, 0
        psq_st b, 0x30(m), 0, 0
        psq_st one, 0x38(m), 0, 0
    }
}

// Rotation about y of a matrix's x row (m + 0x00) and z row (m + 0x20): x = x c - z s, z = z c + x s over xyz,
// both w = 0
inline void psRotateY(register void* m, register f32 sine, register f32 cosine) {
    register f32 xzw, zxy, zzw, x2, t1, t0, t2, t3, a, xxy;
    register f32 zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l zxy, 0x20(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 t0, xxy, sine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 t1, xxy, cosine
        ps_muls0 t2, zxy, sine
        ps_muls0 t3, xzw, cosine
        ps_muls0 a, zzw, sine
        ps_sub x2, t1, t2
        ps_merge00 t2, cosine, cosine
        ps_sub t1, t3, a
        psq_st x2, 0x0(m), 0, 0
        ps_merge00 a, cosine, cosine
        ps_muls0 t3, xzw, sine
        stfs t1, 0x8(m)
        stfs zero, 0xc(m)
        ps_madds0 t2, zxy, t2, t0
        ps_madds0 a, zzw, a, t3
        psq_st t2, 0x20(m), 0, 0
        stfs a, 0x28(m)
        stfs zero, 0x2c(m)
    }
}

// psRotateY by an angle
inline void psRotateYByAngle(register void* m, f32 angle) {
    register f32 cosine;
    register f32 sine = sin(angle);
    cosine = cos(angle);
    register f32 xzw, zxy, zzw, x2, t1, t0, t2, t3, a, xxy;
    register f32 zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l zxy, 0x20(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 t0, xxy, sine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 t1, xxy, cosine
        ps_muls0 t2, zxy, sine
        ps_muls0 t3, xzw, cosine
        ps_muls0 a, zzw, sine
        ps_sub x2, t1, t2
        ps_merge00 t2, cosine, cosine
        ps_sub t1, t3, a
        psq_st x2, 0x0(m), 0, 0
        ps_merge00 a, cosine, cosine
        ps_muls0 t3, xzw, sine
        stfs t1, 0x8(m)
        stfs zero, 0xc(m)
        ps_madds0 t2, zxy, t2, t0
        ps_madds0 a, zzw, a, t3
        psq_st t2, 0x20(m), 0, 0
        stfs a, 0x28(m)
        stfs zero, 0x2c(m)
    }
}

// psRotateY, row 2 first
template <class M> inline void psRotateYRow2First(M& mat, register f32 sine, register f32 cosine) {
    register f32* x0 = (f32*)&mat;
    register f32* x2 = (f32*)&mat + 2;
    register f32* z0 = (f32*)&mat + 8;
    register f32* z2 = (f32*)&mat + 10;
    register f32 xzw, zxy, zzw, xxy, s1, c, s2, c2;
    register f32 zero = 0.0f;
    asm {
        psq_l xxy, 0(x0), 0, 0
        psq_l xzw, 0(x2), 0, 0
        ps_muls0 s1, xxy, sine
        ps_merge00 c, cosine, cosine
        psq_l zxy, 0(z0), 0, 0
        ps_merge00 c2, cosine, cosine
        psq_l zzw, 0(z2), 0, 0
        ps_madds0 c, zxy, c, s1
        stfs zero, 4(x2)
        ps_muls0 s2, xzw, sine
        stfs zero, 4(z2)
        ps_muls0 xxy, xxy, cosine
        ps_muls0 s1, zxy, sine
        ps_madds0 zero, zzw, c2, s2
        psq_st c, 0(z0), 0, 0
        ps_muls0 s2, xzw, cosine
        ps_sub c, xxy, s1
        ps_muls0 c2, zzw, sine
        stfs zero, 0(z2)
        psq_st c, 0(x0), 0, 0
        ps_sub zero, s2, c2
        stfs zero, 0(x2)
    }
}

// psRotateY, row 2 first (variant)
inline void psRotateYZFirst(register void* m, register f32 sine, register f32 cosine) {
    register f32 xzw, zzw, xxy, zxy, t0, c0, t1, c1;
    register f32 zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 t0, xxy, sine
        psq_l zzw, 0x28(m), 0, 0
        ps_merge00 c0, cosine, cosine
        psq_l zxy, 0x20(m), 0, 0
        ps_merge00 c1, cosine, cosine
        ps_muls0 t1, xzw, sine
        stfs zero, 0xc(m)
        ps_madds0 c0, zxy, c0, t0
        ps_muls0 xxy, xxy, cosine
        stfs zero, 0x2c(m)
        ps_madds0 c1, zzw, c1, t1
        ps_muls0 zxy, zxy, sine
        psq_st c0, 0x20(m), 0, 0
        ps_muls0 t0, xzw, cosine
        ps_muls0 t1, zzw, sine
        stfs c1, 0x28(m)
        ps_sub c0, xxy, zxy
        ps_sub c1, t0, t1
        psq_st c0, 0x0(m), 0, 0
        stfs c1, 0x8(m)
    }
}

// Rotation about z of a matrix's x row (m + 0x00) and y row (m + 0x10): x = x c + y s, y = y c - x s over xyz,
// both w = 0
inline void psRotateZ(register void* m, register f32 sine, register f32 cosine) {
    register f32 azw, bxy, bzw, axy, p1, s1, r1xy, p2, s2, r1zw, p3, as, bc, ws, r2xy, r2zw, zero;
    zero = 0.0f;
    asm {
        psq_l axy, 0x0(m), 0, 0
        psq_l azw, 0x8(m), 0, 0
        ps_merge00 s1, sine, sine
        psq_l bxy, 0x10(m), 0, 0
        ps_merge00 s2, sine, sine
        ps_muls0 p1, axy, cosine
        psq_l bzw, 0x18(m), 0, 0
        ps_muls0 p2, azw, cosine
        ps_muls0 p3, bxy, cosine
        ps_madds0 r1xy, bxy, s1, p1
        ps_madds0 r1zw, bzw, s2, p2
        ps_muls0 as, axy, sine
        psq_st r1xy, 0x0(m), 0, 0
        ps_muls0 bc, bzw, cosine
        ps_muls0 ws, azw, sine
        ps_sub r2xy, p3, as
        stfs r1zw, 0x8(m)
        stfs zero, 0xc(m)
        ps_sub r2zw, bc, ws
        psq_st r2xy, 0x10(m), 0, 0
        stfs r2zw, 0x18(m)
        stfs zero, 0x1c(m)
    }
}

// Rows 0 and 1 of m, already loaded, turned about z by the caller's sine and cosine
inline void psTurnRowsZ(register void* m, register f32 sine, register f32 cosine, register f32 axy, register f32 azw,
                        register f32 bxy, register f32 bzw) {
    register f32 r2zw, ws, bc, r2xy, as, p3, r1zw, s2, p2, r1xy, s1, p1;
    asm {
        ps_merge00 s1, sine, sine
        ps_merge00 s2, sine, sine
        ps_muls0 p1, axy, cosine
        ps_muls0 p2, azw, cosine
        ps_muls0 p3, bxy, cosine
        ps_madds0 r1xy, bxy, s1, p1
        ps_madds0 r1zw, bzw, s2, p2
        ps_muls0 as, axy, sine
        psq_st r1xy, 0x0(m), 0, 0
        ps_muls0 bc, bzw, cosine
        ps_muls0 ws, azw, sine
        ps_sub r2xy, p3, as
        stfs r1zw, 0x8(m)
    }
    ((f32*)m)[3] = 0.0f;
    asm {
        ps_sub r2zw, bc, ws
        psq_st r2xy, 0x10(m), 0, 0
        stfs r2zw, 0x18(m)
    }
    ((f32*)m)[7] = 0.0f;
}

// Rows 0 and 1 of m turned about z by the caller's sine and cosine
inline void psTurnRowsZLoaded(register void* m, register f32 sine, register f32 cosine) {
    register f32 bxy, bzw, axy, azw;
    asm {
        psq_l axy, 0x0(m), 0, 0
        psq_l azw, 0x8(m), 0, 0
        psq_l bxy, 0x10(m), 0, 0
        psq_l bzw, 0x18(m), 0, 0
    }
    psTurnRowsZ(m, sine, cosine, axy, azw, bxy, bzw);
}

// *a = *a * b / 255 per channel on two RGBA byte colours (GQR2: u8 pairs)
inline void psModulateColour(register void* a, register const void* b) {
    register f32 bhi, blo, ahi, alo;
    asm {
        psq_l alo, 0(a), 0, 2
        psq_l ahi, 2(a), 0, 2
        psq_l blo, 0(b), 0, 2
        psq_l bhi, 2(b), 0, 2
        ps_mul blo, alo, blo
    }
    register f32 k = 0.003921569f;
    asm {
        ps_mul ahi, ahi, bhi
        ps_muls0 blo, blo, k
        ps_muls0 alo, ahi, k
        psq_st blo, 0(a), 0, 2
        psq_st alo, 2(a), 0, 2
    }
}

// d.xyz = v.xyz * s, d.w untouched
inline void psScaleVec3(register void* d, register const void* v, register f32 s) {
    register f32 xy, t;
    asm {
        lfs t, 8(v)
        psq_l xy, 0(v), 0, 0
        fmuls t, t, s
        stfs t, 8(d)
        ps_muls0 t, xy, s
        psq_st t, 0(d), 0, 0
    }
}

// d.xyz = v.xyz * s, d.w untouched (z first)
inline void psScaleVec3ZFirst(register void* d, register const void* v, register f32 s) {
    register f32 xy, p, t;
    asm {
        lfs t, 8(v)
        psq_l xy, 0(v), 0, 0
        fmuls t, t, s
        volatile
        ps_muls0 p, xy, s
        nonvolatile
        stfs t, 8(d)
        psq_st p, 0(d), 0, 0
    }
}

// v.xyz *= s, v.w untouched
inline void psScaleVec3InPlace(register void* v, register f32 s) {
    register f32 xy, z;
    asm {
        psq_l xy, 0(v), 0, 0
        lfs z, 8(v)
        ps_muls0 xy, xy, s
        fmuls z, z, s
        psq_st xy, 0(v), 0, 0
        stfs z, 8(v)
    }
}

// v.xyz *= s, v.w untouched, s kept
inline void psScaleVec3InPlaceKeep(register void* v, register f32 s) {
    register f32 xy, z, p;
    asm {
        psq_l xy, 0(v), 0, 0
        lfs z, 8(v)
        ps_muls0 p, xy, s
        fmuls z, z, s
        psq_st p, 0(v), 0, 0
        stfs z, 8(v)
    }
}

// Three 16-byte rows copied
inline void psCopyVec4Rows3(register void* d, register const void* s) {
    register f32 lo0, hi0, lo1, hi1, lo2, hi2;
    asm {
        psq_l lo0, 0x00(s), 0, 0
        psq_l hi0, 0x08(s), 0, 0
        psq_st lo0, 0x00(d), 0, 0
        psq_st hi0, 0x08(d), 0, 0
        psq_l lo1, 0x10(s), 0, 0
        psq_l hi1, 0x18(s), 0, 0
        psq_st lo1, 0x10(d), 0, 0
        psq_st hi1, 0x18(d), 0, 0
        psq_l lo2, 0x20(s), 0, 0
        psq_l hi2, 0x28(s), 0, 0
        psq_st lo2, 0x20(d), 0, 0
        psq_st hi2, 0x28(d), 0, 0
    }
}

// v[0..2].xyz *= s, the w words untouched
inline void psScaleVec3Rows3InPlace(register void* v, register f32 s) {
    register f32 xy0, xy1, xy2, r0, r1, r2, z0, z1, z2;
    asm {
        psq_l xy0, 0x00(v), 0, 0
        lfs z0, 0x08(v)
        ps_muls0 r0, xy0, s
        fmuls z0, z0, s
        psq_st r0, 0x00(v), 0, 0
        stfs z0, 0x08(v)
        psq_l xy1, 0x10(v), 0, 0
        lfs z1, 0x18(v)
        ps_muls0 r1, xy1, s
        fmuls z1, z1, s
        psq_st r1, 0x10(v), 0, 0
        stfs z1, 0x18(v)
        psq_l xy2, 0x20(v), 0, 0
        lfs z2, 0x28(v)
        ps_muls0 r2, xy2, s
        fmuls z2, z2, s
        psq_st r2, 0x20(v), 0, 0
        stfs z2, 0x28(v)
    }
}

// a.xyz += b.xyz, a.w untouched
inline void psAddVec3To(register void* a, register const void* b) {
    register f32 axy, az, bxy, bz;
    register f32 sxy, sz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add sxy, axy, bxy
        ps_add sz, az, bz
        psq_st sxy, 0(a), 0, 0
        stfs sz, 8(a)
    }
}

// a.xyz += b.xyz, a.w untouched, a.zw reloaded
inline void psAddVec3ToZAgain(register void* a, register const void* b) {
    register f32 axy, az, bxy, bz;
    register f32 sxy, sz;
    register f32 az2;
    register f32* pz = (f32*)a + 2;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l az2, 0(pz), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add sxy, axy, bxy
        ps_add sz, az, bz
        psq_st sxy, 0(a), 0, 0
        stfs az2, 0(pz)
        stfs sz, 8(a)
    }
}

// a.xyz -= b.xyz, a.w untouched
inline void psSubVec3From(register void* a, register const void* b) {
    register f32 axy, az, bxy, bz;
    register f32 dxy, dz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_sub dxy, axy, bxy
        ps_sub dz, az, bz
        psq_st dxy, 0(a), 0, 0
        stfs dz, 8(a)
    }
}

// d.x / d.y / d.z = the xyz dot products of three 16-byte rows with v
inline void psDotRows3(register void* d, register const void* m, register const void* v) {
    register f32 vz, z0, z1, z2, vxy, m0, m1, m2;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        psq_l m2, 32(m), 0, 0
        ps_mul m0, vxy, m0
        ps_mul m1, vxy, m1
        lfs vz, 8(v)
        ps_mul m2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 m0, m0, m0, m0
        ps_sum0 m1, m1, m1, m1
        lfs z1, 24(m)
        ps_sum0 m2, m2, m2, m2
        lfs z2, 40(m)
        fmadds m0, vz, z0, m0
        fmadds m1, vz, z1, m1
        fmadds m2, vz, z2, m2
        stfs m0, 0(d)
        stfs m1, 4(d)
        stfs m2, 8(d)
    }
}

// psDotRows3, the inputs kept
inline void psDotRows3Keep(register void* d, register const void* m, register const void* v) {
    register f32 m2, p1, p0, z2, z1, z0, vz, s2, y, x, z, p2, s1, s0, vxy, m1, m0;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        ps_mul p0, vxy, m0
        psq_l m2, 32(m), 0, 0
        ps_mul p1, vxy, m1
        lfs vz, 8(v)
        ps_mul p2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 s0, p0, p0, p0
        lfs z1, 24(m)
        ps_sum0 s1, p1, p1, p1
        lfs z2, 40(m)
        ps_sum0 s2, p2, p2, p2
        fmadds x, vz, z0, s0
        fmadds y, vz, z1, s1
        fmadds z, vz, z2, s2
        stfs x, 0(d)
        stfs y, 4(d)
        stfs z, 8(d)
    }
}

// psDotRows3, the inputs kept (variant)
inline void psDotRows3Inline(register void* d, register const void* m, register const void* v) {
    register f32 vz, z, y, x, s2, p2, p1, p0, s1, s0, z2, z1, z0, m2, vxy, m1, m0;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        ps_mul p0, vxy, m0
        psq_l m2, 32(m), 0, 0
        ps_mul p1, vxy, m1
        lfs vz, 8(v)
        ps_mul p2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 s0, p0, p0, p0
        lfs z1, 24(m)
        ps_sum0 s1, p1, p1, p1
        lfs z2, 40(m)
        ps_sum0 s2, p2, p2, p2
        fmadds x, vz, z0, s0
        fmadds y, vz, z1, s1
        fmadds z, vz, z2, s2
        stfs x, 0(d)
        stfs y, 4(d)
        stfs z, 8(d)
    }
}

// psDotRows3 with the z terms and the stores in C
template <class D, class V> inline void psDotRows3XyAsm(D* d, register const void* m, register const V* v) {
    register f32 z0, z1, z2, s0, s1, s2, vxy, m0, m1, m2;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        psq_l m2, 32(m), 0, 0
        ps_mul m0, vxy, m0
        ps_mul m1, vxy, m1
        ps_mul m2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 s0, m0, m0, m0
        ps_sum0 s1, m1, m1, m1
        lfs z1, 24(m)
        ps_sum0 s2, m2, m2, m2
        lfs z2, 40(m)
    }
    d->x = v->z * z0 + s0;
    d->y = v->z * z1 + s1;
    d->z = v->z * z2 + s2;
}

// psDotRows3XyAsm, the rows kept loaded
template <class D, class V> inline void psDotRows3XyAsmKeep(D* d, register const void* m, register const V* v) {
    register f32 m0, m1, m2, vxy, z0, z1, z2, p0, s0, p1, s1, p2, s2;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        psq_l m2, 32(m), 0, 0
        ps_mul p0, vxy, m0
        ps_mul p1, vxy, m1
        ps_mul p2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 s0, p0, p0, p0
        ps_sum0 s1, p1, p1, p1
        lfs z1, 24(m)
        ps_sum0 s2, p2, p2, p2
        lfs z2, 40(m)
    }
    d->x = v->z * z0 + s0;
    d->y = v->z * z1 + s1;
    d->z = v->z * z2 + s2;
}

// Four floats to four bytes (GQR6)
inline void psPackU8x4(register void* dst, register const void* src) {
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 6
        psq_st hi, 2(dst), 0, 6
    }
}

// Rows 1 and 2 of m, already loaded, turned about x: row 1 = row 1 * c + row 2 * s, row 2 = row 2 * c - row 1 * s
inline void psTurnRowsX(register void* m, register f32 sine, register f32 cosine, register f32 axy, register f32 azw,
                        register f32 bxy, register f32 bzw) {
    register f32 r2zw, ws, bc, r2xy, as, p3, r1zw, s2, p2, r1xy, s1, p1;
    asm {
        ps_merge00 s1, sine, sine
        ps_merge00 s2, sine, sine
        ps_muls0 p1, axy, cosine
        ps_muls0 p2, azw, cosine
        ps_muls0 p3, bxy, cosine
        ps_madds0 r1xy, bxy, s1, p1
        ps_madds0 r1zw, bzw, s2, p2
        ps_muls0 as, axy, sine
        psq_st r1xy, 0x10(m), 0, 0
        ps_muls0 bc, bzw, cosine
        ps_muls0 ws, azw, sine
        ps_sub r2xy, p3, as
        stfs r1zw, 0x18(m)
    }
    ((f32*)m)[7] = 0.0f;
    asm {
        ps_sub r2zw, bc, ws
        psq_st r2xy, 0x20(m), 0, 0
        stfs r2zw, 0x28(m)
    }
    ((f32*)m)[11] = 0.0f;
}

// Rows 1 and 2 of m turned about x by angle
inline void psMatrixRotateX(register void* m, f32 angle) {
    register f32 sine, cosine, axy, azw, bxy, bzw;
    sine = sin(angle);
    cosine = cos(angle);
    asm {
        psq_l axy, 0x10(m), 0, 0
        psq_l azw, 0x18(m), 0, 0
        psq_l bxy, 0x20(m), 0, 0
        psq_l bzw, 0x28(m), 0, 0
    }
    psTurnRowsX(m, sine, cosine, axy, azw, bxy, bzw);
}

// Rows 1 and 2 of m turned about x by the caller's sine and cosine
inline void psTurnRowsXLoaded(register void* m, register f32 sine, register f32 cosine) {
    register f32 axy, azw, bxy, bzw;
    asm {
        psq_l axy, 0x10(m), 0, 0
        psq_l azw, 0x18(m), 0, 0
        psq_l bxy, 0x20(m), 0, 0
        psq_l bzw, 0x28(m), 0, 0
    }
    psTurnRowsX(m, sine, cosine, axy, azw, bxy, bzw);
}

// Rows 0 and 2 of m turned about y by angle: row 2 = row 2 * c + row 0 * s, row 0 = row 0 * c - row 2 * s,
// both w 0
inline void psMatrixRotateY(register void* m, f32 angle) {
    register f32 a, sine;
    register f32 zzw, zxy, xzw, xxy, cosine, r0zw, c2, xs2, r2zw, c1, xs1, r2xy, zero, zzs, xzc, r0xy, xc, zs;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 xs1, xxy, sine
        ps_merge00 c1, cosine, cosine
        psq_l zxy, 0x20(m), 0, 0
        ps_merge00 c2, cosine, cosine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 xs2, xzw, sine
        ps_madds0 r2xy, zxy, c1, xs1
        stfs zero, 0xc(m)
        ps_muls0 xc, xxy, cosine
        ps_madds0 r2zw, zzw, c2, xs2
        stfs zero, 0x2c(m)
        ps_muls0 zs, zxy, sine
        ps_muls0 zzs, zzw, sine
        psq_st r2xy, 0x20(m), 0, 0
        ps_muls0 xzc, xzw, cosine
        ps_sub r0xy, xc, zs
        stfs r2zw, 0x28(m)
        ps_sub r0zw, xzc, zzs
        psq_st r0xy, 0x0(m), 0, 0
        stfs r0zw, 0x8(m)
    }
}

// psMatrixRotateY (variant)
inline void psMatrixRotateYCosProductFirst(register void* m, f32 angle) {
    register f32 a, sine, cosine, xzw, zxy, zzw, xxy, r0zw, xs1, c1, xc, zs, r2xy, xs2, c2, r0xy, xzc, zzs, r2zw, zero;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 xs1, xxy, sine
        ps_merge00 c1, cosine, cosine
        psq_l zxy, 0x20(m), 0, 0
        ps_merge00 c2, cosine, cosine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 xs2, xzw, sine
        ps_madds0 r2xy, zxy, c1, xs1
        stfs zero, 0xc(m)
        ps_muls0 xc, xxy, cosine
        ps_madds0 r2zw, zzw, c2, xs2
        stfs zero, 0x2c(m)
        ps_muls0 zs, zxy, sine
        ps_muls0 xzc, xzw, cosine
        ps_muls0 zzs, zzw, sine
        psq_st r2xy, 0x20(m), 0, 0
        ps_sub r0xy, xc, zs
        stfs r2zw, 0x28(m)
        ps_sub r0zw, xzc, zzs
        psq_st r0xy, 0x0(m), 0, 0
        stfs r0zw, 0x8(m)
    }
}

// psMatrixRotateY, row 0 first
inline void psMatrixRotateYRow0First(register void* m, f32 angle) {
    register f32 cosine, sine;
    register f32 c0, c1, p0, p5, r3, r2, r1, r0, p4, p3, p2, p1;
    register f32 zzw, zxy;
    register f32 zero;
    register f32 xzw, xxy;
    sine = sin(angle);
    cosine = cos(angle);
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l zxy, 0x20(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 p0, xxy, sine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 p1, xxy, cosine
        ps_muls0 p2, zxy, sine
        ps_muls0 p3, xzw, cosine
        ps_muls0 p4, zzw, sine
        ps_sub r0, p1, p2
        ps_merge00 c0, cosine, cosine
        ps_sub r1, p3, p4
        psq_st r0, 0x0(m), 0, 0
        ps_merge00 c1, cosine, cosine
        ps_muls0 p5, xzw, sine
        stfs r1, 0x8(m)
        stfs zero, 0xc(m)
        ps_madds0 r2, zxy, c0, p0
        ps_madds0 r3, zzw, c1, p5
        psq_st r2, 0x20(m), 0, 0
        stfs r3, 0x28(m)
        stfs zero, 0x2c(m)
    }
}

// psMatrixRotateYRow0First by the caller's sine and cosine
inline void psMatrixRotateYRow0FirstSinCos(register void* m, register f32 sine, register f32 cosine) {
    register f32 zero, c1, p5, c0, p4, p3, p2, p0, p1, r3, r2, r1, r0, zzw, zxy, xzw, xxy;
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l zxy, 0x20(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 p0, xxy, sine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 p1, xxy, cosine
        ps_muls0 p2, zxy, sine
        ps_muls0 p3, xzw, cosine
        ps_muls0 p4, zzw, sine
        ps_sub r0, p1, p2
        ps_merge00 c0, cosine, cosine
        ps_sub r1, p3, p4
        psq_st r0, 0x0(m), 0, 0
        ps_merge00 c1, cosine, cosine
        ps_muls0 p5, xzw, sine
        stfs r1, 0x8(m)
        stfs zero, 0xc(m)
        ps_madds0 r2, zxy, c0, p0
        ps_madds0 r3, zzw, c1, p5
        psq_st r2, 0x20(m), 0, 0
        stfs r3, 0x28(m)
        stfs zero, 0x2c(m)
    }
}

// psMatrixRotateYRow0FirstSinCos (variant)
inline void psMatrixRotateYRow0FirstSinCosOrder2(register void* m, register f32 sine, register f32 cosine) {
    register f32 xxy, xzw, zxy, zzw, r0, p0, c0, p5, r1, c1, p1, p2, p3, p4, r3, zero, r2;
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l zxy, 0x20(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 p0, xxy, sine
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 p1, xxy, cosine
        ps_muls0 p2, zxy, sine
        ps_muls0 p3, xzw, cosine
        ps_muls0 p4, zzw, sine
        ps_sub r0, p1, p2
        ps_merge00 c0, cosine, cosine
        ps_sub r1, p3, p4
        psq_st r0, 0x0(m), 0, 0
        ps_merge00 c1, cosine, cosine
        ps_muls0 p5, xzw, sine
        stfs r1, 0x8(m)
        stfs zero, 0xc(m)
        ps_madds0 r2, zxy, c0, p0
        ps_madds0 r3, zzw, c1, p5
        psq_st r2, 0x20(m), 0, 0
        stfs r3, 0x28(m)
        stfs zero, 0x2c(m)
    }
}

// psMatrixRotateYRow0FirstSinCos with row 2's xy and both zw pairs read through pointers the caller passes
inline void psMatrixRotateYRow0FirstSinCosRows(register void* m, register const f32* r2zw, register f32* r2xy,
                                               register const f32* r0zw, register f32 sine, register f32 cosine) {
    register f32 xxy, xzw, zxy, zzw, r0, r1, r2, r3, p1, p0, p2, p3, p4, c0, p5, c1, zero;
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l zxy, 0(r2xy), 0, 0
        psq_l xzw, 0(r0zw), 0, 0
        ps_muls0 p0, xxy, sine
        psq_l zzw, 0(r2zw), 0, 0
        ps_muls0 p1, xxy, cosine
        ps_muls0 p2, zxy, sine
        ps_muls0 p3, xzw, cosine
        ps_muls0 p4, zzw, sine
        ps_sub r0, p1, p2
        ps_merge00 c0, cosine, cosine
        ps_sub r1, p3, p4
        psq_st r0, 0x0(m), 0, 0
        ps_merge00 c1, cosine, cosine
        ps_muls0 p5, xzw, sine
        stfs r1, 0x8(m)
        stfs zero, 0xc(m)
        ps_madds0 r2, zxy, c0, p0
        ps_madds0 r3, zzw, c1, p5
        psq_st r2, 0(r2xy), 0, 0
        stfs r3, 0x28(m)
        stfs zero, 0x2c(m)
    }
}

// Rows 0 and 2 of m turned about y by angle, the row pairs kept
inline void psMatrixRotateYKeep(register void* m, f32 angle) {
    register f32 sine, a;
    register f32 cosine, xzw, zxy, zzw, xxy, t0, c1, t1, c2, zero;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 t0, xxy, sine
        ps_merge00 c1, cosine, cosine
        psq_l zxy, 0x20(m), 0, 0
        ps_merge00 c2, cosine, cosine
        psq_l zzw, 0x28(m), 0, 0
        ps_madds0 c1, zxy, c1, t0
        stfs zero, 0xc(m)
        ps_muls0 t1, xzw, sine
        stfs zero, 0x2c(m)
        ps_muls0 xxy, xxy, cosine
        ps_muls0 t0, zxy, sine
        ps_madds0 zero, zzw, c2, t1
        psq_st c1, 0x20(m), 0, 0
        ps_muls0 t1, xzw, cosine
        ps_sub c1, xxy, t0
        ps_muls0 c2, zzw, sine
        stfs zero, 0x28(m)
        psq_st c1, 0x0(m), 0, 0
        ps_sub zero, t1, c2
        stfs zero, 0x8(m)
    }
}

// psMatrixRotateYKeep (variant)
inline void psMatrixRotateYKeep2(register void* m, f32 angle) {
    register f32 sine, a;
    register f32 cosine, xzw, zxy, zzw, xxy, t0, c1, t1, c2, zero;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    zero = 0.0f;
    asm {
        psq_l xxy, 0x0(m), 0, 0
        psq_l xzw, 0x8(m), 0, 0
        ps_muls0 t0, xxy, sine
        ps_merge00 c1, cosine, cosine
        psq_l zxy, 0x20(m), 0, 0
        ps_merge00 c2, cosine, cosine
        psq_l zzw, 0x28(m), 0, 0
        ps_madds0 c1, zxy, c1, t0
        stfs zero, 0xc(m)
        ps_muls0 t1, xzw, sine
        stfs zero, 0x2c(m)
        ps_muls0 xxy, xxy, cosine
        ps_muls0 t0, zxy, sine
        ps_madds0 c2, zzw, c2, t1
        psq_st c1, 0x20(m), 0, 0
        ps_muls0 t1, xzw, cosine
        ps_muls0 zero, zzw, sine
        stfs c2, 0x28(m)
        ps_sub c2, xxy, t0
        ps_sub zero, t1, zero
        psq_st c2, 0x0(m), 0, 0
        stfs zero, 0x8(m)
    }
}

// Rows 1 and 2 of m turned about x by angle, the row pairs kept
inline void psMatrixRotateXKeep(register void* m, f32 angle) {
    register f32 sine, a;
    register f32 cosine, azw, bxy, bzw, p1, s2, p2, s1, p3, axy, zero;
    register f32* row1 = (f32*)m + 4;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    zero = 0.0f;
    asm {
        psq_l axy, 0x0(row1), 0, 0
        psq_l azw, 0x8(row1), 0, 0
        ps_merge00 s1, sine, sine
        psq_l bxy, 0x10(row1), 0, 0
        ps_merge00 s2, sine, sine
        ps_muls0 p1, axy, cosine
        psq_l bzw, 0x18(row1), 0, 0
        ps_muls0 p2, azw, cosine
        ps_muls0 p3, bxy, cosine
        ps_madds0 p2, bzw, s1, p2
        stfs zero, 0xc(row1)
        ps_muls0 axy, axy, sine
        ps_madds0 s2, bxy, s2, p1
        stfs zero, 0x1c(row1)
        ps_sub s1, p3, axy
        stfs p2, 0x8(row1)
        ps_muls0 p3, bzw, cosine
        ps_muls0 axy, azw, sine
        psq_st s2, 0x0(row1), 0, 0
        psq_st s1, 0x10(row1), 0, 0
        ps_sub axy, p3, axy
        stfs axy, 0x18(row1)
    }
}

// Fade distance of a point: (view.xy * fade[0] + p.xy) . (view.xy * fade[2]) + (view.zw * fade[0..1] + p.zw) .
// (view.zw * fade[2] + fade[4..5]); fade is 6 floats
inline f32 psFadeDistance(register const void* fade, register const void* position, register const void* view) {
    register f32 fadeZw, fadeYz, viewZw, viewXy, posZw, posXy, fadeXy;
    asm {
        psq_l fadeXy, 0(fade), 0, 0
        psq_l posXy, 0(position), 0, 0
        psq_l viewXy, 0(view), 0, 0
        psq_l fadeYz, 8(fade), 0, 0
        ps_madds0 posXy, viewXy, fadeXy, posXy
        psq_l posZw, 8(position), 0, 0
        psq_l viewZw, 8(view), 0, 0
        ps_muls0 viewXy, viewXy, fadeYz
        psq_l fadeZw, 16(fade), 0, 0
        ps_madd posZw, viewZw, fadeXy, posZw
        ps_madds0 viewZw, viewZw, fadeYz, fadeZw
        ps_mul posXy, posXy, viewXy
        ps_mul posZw, posZw, viewZw
        ps_sum0 posXy, posXy, posXy, posXy
        ps_sum0 posZw, posZw, posZw, posZw
        ps_add posXy, posXy, posZw
    }
    return posXy;
}

// One float to one byte (GQR2: u8)
inline void psStoreU8(register void* dst, register f32 v) {
    register f32 t;
    asm {
        ps_merge00 t, v, v
        psq_st t, 0(dst), 1, 2
    }
}

// v *= s, all four lanes in place
inline void psScaleVec4InPlace(register void* v, register f32 s) {
    register f32 xy, zw, rxy, rzw;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(v), 0, 0
        psq_st rzw, 8(v), 0, 0
    }
}

// a.xyz -= b.xyz, a.w untouched; a's z pair read through a pointer of its own
inline void psSubVec3FromKeep(register void* a, register const void* b) {
    register const f32* azw = (const f32*)a + 2;
    register f32 az, dxy, axy, bxy, bz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 0(azw), 0, 0
        ps_sub dxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_sub bz, az, bz
        psq_st dxy, 0(a), 0, 0
        stfs bz, 8(a)
    }
}

// rgb *= s on an RGBA byte colour, alpha untouched (GQR2: u8 pairs)
inline void psScaleColourRGB(register void* rg, register void* ba, register f32 s) {
    register f32 hi, lo;
    register f32 slo, shi;
    asm {
        psq_l lo, 0(rg), 0, 2
        psq_l hi, 0(ba), 0, 2
        ps_muls0 slo, lo, s
        ps_muls0 shi, hi, s
        psq_st slo, 0(rg), 0, 2
        psq_st shi, 0(ba), 1, 2
    }
}

// d = a + (b - a) * t on RGBA byte colours (GQR2: u8 pairs)
inline void psLerpColour(register void* dlo, register void* dhi, register const void* alo, register const void* ahi,
                         register const void* blo, register const void* bhi, register f32 t) {
    register f32 lo, hi, al, ah, bl, bh;
    register const u8* blc;
    register const u8* bhc;
    register u8* dlc;
    register const u8* ahc;
    asm { psq_l al, 0(alo), 0, 2 }
    ahc = (const u8*)ahi;
    asm { psq_l ah, 0(ahc), 0, 2 }
    blc = (const u8*)blo;
    asm { psq_l bl, 0(blc), 0, 2 }
    bhc = (const u8*)bhi;
    asm {
        psq_l bh, 0(bhc), 0, 2
        ps_sub bl, bl, al
        ps_sub bh, bh, ah
        ps_madds0 lo, bl, t, al
        ps_madds0 hi, bh, t, ah
    }
    dlc = (u8*)dlo;
    asm {
        psq_st lo, 0(dlc), 0, 2
        psq_st hi, 0(dhi), 0, 2
    }
}

// a.xyz += b.xyz, a.w untouched
inline void psAddVec3ToA(register void* a, register const void* b) {
    register f32 bz, bxy, axy, az;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_add axy, axy, bxy
        psq_l az, 8(a), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add az, az, bz
        psq_st axy, 0(a), 0, 0
        stfs az, 8(a)
    }
}

// v *= s in place, each pair through a pointer of its own
template <class V> inline void psScaleVec4PairsInPlace(V& v, register f32 s) {
    register f32* lo = &v.x;
    register f32* hi = &v.z;
    register f32 rzw, zw, xy;
    asm {
        psq_l xy, 0(lo), 0, 0
        psq_l zw, 0(hi), 0, 0
        ps_muls0 xy, xy, s
        ps_muls0 rzw, zw, s
        psq_st xy, 0(lo), 0, 0
        psq_st rzw, 0(hi), 0, 0
    }
}

// v * s by value, all four lanes, the source pairs read through pointers of their own
template <class V> inline V psScale4Pairs(const V& a, f32 s) {
    V t;
    register V* d = &t;
    register const f32* lo = &a.x;
    register const f32* hi = &a.z;
    register f32 k = s;
    register f32 zw, xy;
    asm {
        psq_l xy, 0(lo), 0, 0
        psq_l zw, 0(hi), 0, 0
        ps_muls0 xy, xy, k
        ps_muls0 zw, zw, k
        psq_st xy, 0(d), 0, 0
        psq_st zw, 8(d), 0, 0
    }
    return t;
}

// One byte to one float (GQR2: u8)
inline f32 psLoadU8(register const void* src) {
    register f32 v;
    asm {
        psq_l v, 0(src), 1, 2
    }
    return v;
}

// psXformDir with each row pair read through a pointer of its own
template <class M> inline void psXformDirRowPairs(register void* d, register const void* v, const M& mat) {
    register const f32* m0 = (const f32*)&mat;
    register const f32* m0h = (const f32*)&mat + 2;
    register const f32* m1 = (const f32*)&mat + 4;
    register const f32* m1h = (const f32*)&mat + 6;
    register const f32* m2 = (const f32*)&mat + 8;
    register const f32* m2h = (const f32*)&mat + 10;
    register f32 vxy, vzw, m2xy, m1xy, m2zw, m1zw, m0xy, zw, m0zw, w, xy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0zw, 0(m0h), 0, 0
        psq_l m0xy, 0(m0), 0, 0
        ps_muls0 zw, m0zw, vxy
        psq_l m1zw, 0(m1h), 0, 0
        lfs w, 0xc(v)
        ps_muls0 m0xy, m0xy, vxy
        psq_l vzw, 8(v), 0, 0
        ps_madds1 zw, m1zw, vxy, zw
        psq_l m2zw, 0(m2h), 0, 0
        psq_l m1xy, 0(m1), 0, 0
        stfs w, 0xc(d)
        ps_madds0 zw, m2zw, vzw, zw
        ps_madds1 m0xy, m1xy, vxy, m0xy
        psq_l m2xy, 0(m2), 0, 0
        stfs zw, 8(d)
        ps_madds0 xy, m2xy, vzw, m0xy
        psq_st xy, 0(d), 0, 0
    }
}

// Rows 1 and 2 of m turned about x: y = y c + z s, z = z c - y s over xyz, both w 0
inline void psRotateX(register void* m, register f32 sine, register f32 cosine) {
    register f32 yxy, yzw, zxy, zzw;
    register f32 yxyCos, sineXy, newYxy, yzwCos, sineZw, newYzw;
    register f32 zxyCos, yxySin, newZxy, zzwCos, yzwSin, newZzw;
    register f32 zero = 0.0f;
    asm {
        psq_l yxy, 0x10(m), 0, 0
        psq_l yzw, 0x18(m), 0, 0
        psq_l zxy, 0x20(m), 0, 0
        psq_l zzw, 0x28(m), 0, 0
        ps_muls0 yxyCos, yxy, cosine
        ps_merge00 sineXy, sine, sine
        ps_madds0 newYxy, zxy, sineXy, yxyCos
        ps_muls0 yzwCos, yzw, cosine
        ps_merge00 sineZw, sine, sine
        ps_madds0 newYzw, zzw, sineZw, yzwCos
        ps_muls0 zxyCos, zxy, cosine
        ps_muls0 yxySin, yxy, sine
        ps_sub newZxy, zxyCos, yxySin
        ps_muls0 zzwCos, zzw, cosine
        ps_muls0 yzwSin, yzw, sine
        ps_sub newZzw, zzwCos, yzwSin
        psq_st newYxy, 0x10(m), 0, 0
        stfs newYzw, 0x18(m)
        psq_st newZxy, 0x20(m), 0, 0
        stfs newZzw, 0x28(m)
        stfs zero, 0x1c(m)
        stfs zero, 0x2c(m)
    }
}

// d.xyz = v.x * m[0] + v.y * m[1] + v.z * m[2], d.w untouched
inline void psXformDir3(register void* d, register const void* v, register const void* m) {
    register f32 vxy, vzw, m1xy, m1zw, m2xy, m2zw, xy1, xy, xy0, zw0, zw1, z, m0xy, m0zw;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
}

// psXformDir3 with row 2's xy and both zw pairs read through the caller's pointers
inline void psXformDir3RowsW(register void* d, register const void* v, register const void* m, register const f32* r2xy,
                             register const f32* r0zw, register const f32* r2zw) {
    register f32 vxy, vzw, m1xy, m1zw, m2xy, m2zw, xy1, xy, xy0, zw0, zw1, z, m0xy, m0zw;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0(r2xy), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0(r0zw), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0(r2zw), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
    static_cast<f32*>(d)[3] = static_cast<const f32*>(v)[3];
}

// psXformDir3 (variant)
inline void psXformDir3Reuse(register void* d, register const void* v, register const void* m) {
    register f32 p, b, a, vzw, vxy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l a, 0x0(m), 0, 0
        psq_l b, 0x10(m), 0, 0
        ps_muls0 p, a, vxy
        psq_l a, 0x20(m), 0, 0
        ps_madds1 b, b, vxy, p
        ps_madds0 a, a, vzw, b
        psq_st a, 0(d), 0, 0
        psq_l a, 0x8(m), 0, 0
        psq_l b, 0x18(m), 0, 0
        ps_muls0 p, a, vxy
        psq_l a, 0x28(m), 0, 0
        ps_madds1 vxy, b, vxy, p
        ps_madds0 a, a, vzw, vxy
        stfs a, 8(d)
    }
}

// psCopyVec4 with both high pairs addressed in C
inline void psCopyVec4HiSplit(register void* dst, register const void* src) {
    register f32 lo;
    register f32 hi;
    register const void* src8 = (const char*)src + 8;
    register f32* dst8 = (f32*)dst + 2;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 0(src8), 0, 0
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 0(dst8), 0, 0
    }
}

// a.xyz += b.xyz, a.w untouched, z stored from C
template <class V> inline void psAddVec3ToStoreZHi(register V* a, register const V* b) {
    register f32 sxy, axy, az, bxy, bz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add sxy, axy, bxy
        ps_add bz, az, bz
        psq_st sxy, 0(a), 0, 0
    }
    ((f32*)a)[2] = bz;
}

// a - b by value, w from a; the xy pair stored here, z and w assigned in C
template <class V> inline V psSub3XyStoredPairs(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const f32* pb = &b.x;
    register const f32* pbz = &b.z;
    register f32 rz, rxy, bz, az, bxy, axy;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 8(pa), 0, 0
        psq_l bz, 0(pbz), 0, 0
        ps_sub rxy, axy, bxy
        ps_sub rz, az, bz
        psq_st rxy, 0(d), 0, 0
    }
    t.z = rz;
    t.w = a.w;
    return t;
}

// a + b by value, w from a; the xy pair stored here, z and w assigned in C
template <class V> inline V psAdd3XyStoredPairs(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const f32* pa = &a.x;
    register const f32* paz = &a.z;
    register const V* pb = &b;
    register f32 rz, rxy, axy, az, bz, bxy;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 0(paz), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_add rxy, axy, bxy
        ps_add rz, az, bz
        psq_st rxy, 0(d), 0, 0
    }
    t.z = rz;
    t.w = a.w;
    return t;
}

// psCopyVec4 (variant)
inline void psCopyVec4HiFirst(register void* dst, register const void* src) {
    register f32 hi;
    register f32 lo;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 8(dst), 0, 0
    }
}

// psCopyVec4 (variant)
inline void psCopyVec4HiFirstCut(register void* dst, register const void* src) {
    register f32 hi;
    register f32 lo;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 0
    }
    psCutPad(src);
    register f32* dz = (f32*)dst + 2;
    asm {
        psq_st hi, 0(dz), 0, 0
    }
}

// a . b over xyz (b loaded first)
inline f32 psDot3BFirst(register const void* a, register const void* b) {
    register f32 bxy, axy, s, bz, az, p, r;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        lfs az, 8(a)
        ps_mul p, axy, bxy
        lfs bz, 8(b)
        ps_sum0 s, p, p, p
        fmadds r, az, bz, s
    }
    return r;
}

// a . b over xyz (variant)
inline f32 psDot3BzEarly(register const void* a, register const void* b) {
    register f32 axy, az, bxy, bz, p, s, r;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        lfs az, 8(a)
        ps_mul p, axy, bxy
        lfs bz, 8(b)
        ps_sum0 s, p, p, p
        fmadds r, az, bz, s
    }
    return r;
}

// v * s by value, all four lanes (xy first)
template <class V> inline V psScale4XyFirst(const V& a, register f32 s) {
    V t;
    register V* d = &t;
    register const V* v = &a;
    register f32 rxy, rzw, xy, zw;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    return t;
}

// psScale4XyFirst (variant)
template <class V> inline V psScale4XyFirstCut(const V& a, register f32 s) {
    psCutPad(&a);
    V t;
    register V* d = &t;
    register const V* v = &a;
    register f32 rxy, rzw, xy, zw;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    return t;
}

// v * s by value, all four lanes; also returns *top - *bottom
template <class V> inline V psScale4Difference(const V& a, register f32 s, const f32* top, const f32* bottom, f32& difference) {
    f32 x, y, z, w;
    V t;
    register V* d = &t;
    register const V* v = &a;
    register f32 rzw, xy, zw, rxy;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
    }
    rxy = *top;
    f32 topMinusBottom = rxy - *bottom;
    asm {
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    difference = topMinusBottom;
    x = t.x;
    y = t.y;
    z = t.z;
    w = t.w;
    return V(x, y, z, w);
}

// a + (b - a) * t over xyz by value, w from a
template <class V> inline V psLerp3Value(const V& a, const V& b, register f32 t) {
    V r;
    register V* d = &r;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, az, bxy, bz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        lfs bz, 8(pb)
        ps_sub bxy, bxy, axy
        lfs az, 8(pa)
        fsubs bz, bz, az
        ps_madds0 bxy, bxy, t, axy
        fmadds bz, t, bz, az
        psq_st bxy, 0(d), 0, 0
        stfs bz, 8(d)
    }
    r.w = a.w;
    return r;
}

// a + (b - a) * t over xyz by value, w from a; z computed in C
template <class V> inline V psLerp3ValueZInC(const V& a, const V& b, register f32 t) {
    V r;
    register V* d = &r;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, bxy, dxy, rxy;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        ps_sub dxy, bxy, axy
        ps_madds0 rxy, dxy, t, axy
        psq_st rxy, 0(d), 0, 0
    }
    f32 bz = b.z;
    f32 az = a.z;
    az = t * (bz - az) + az;
    r.z = az;
    r.w = a.w;
    return r;
}

// a.xyz += b.xyz, a.w untouched, each float pair read through a pointer of its own
template <class V> inline void psAddVec3ToPairs(V* a, const V* b) {
    register f32* alo = &a->x;
    register f32* ahi = &a->z;
    register const f32* blo = &b->x;
    register const f32* bhi = &b->z;
    register f32 axy, az, bxy, bz, rxy;
    asm {
        psq_l axy, 0(alo), 0, 0
        psq_l az, 0(ahi), 0, 0
        psq_l bxy, 0(blo), 0, 0
        ps_add rxy, axy, bxy
        psq_l bz, 0(bhi), 0, 0
        ps_add bz, az, bz
        psq_st rxy, 0(alo), 0, 0
        stfs bz, 0(ahi)
    }
}

// m = the 4x4 identity, each pair stored through a pointer of its own
template <class M> inline void psSetIdentity44Pairs(M& mat) {
    register f32* p00 = &mat.mRow[0].x;
    register f32* p08 = &mat.mRow[0].z;
    register f32* p10 = &mat.mRow[1].x;
    register f32* p18 = &mat.mRow[1].z;
    register f32* p20 = &mat.mRow[2].x;
    register f32* p28 = &mat.mRow[2].z;
    register f32* p30 = &mat.mRow[3].x;
    register f32* p38 = &mat.mRow[3].z;
    register f32 zeros, c, a, one, zero;
    one = 1.0f;
    asm {
        fsubs zero, one, one
        ps_merge00 a, one, one
        ps_merge00 one, one, one
        ps_merge00 c, zero, zero
        ps_merge00 zero, zero, zero
        ps_merge01 a, c, a
        ps_merge01 zero, one, zero
        ps_sub zeros, a, a
        psq_st a, 0(p10), 0, 0
        psq_st zero, 0(p00), 0, 0
        psq_st zeros, 0(p08), 0, 0
        psq_st zeros, 0(p18), 0, 0
        psq_st zeros, 0(p20), 0, 0
        psq_st zero, 0(p28), 0, 0
        psq_st zeros, 0(p30), 0, 0
        psq_st a, 0(p38), 0, 0
    }
}

// psModulateColour with each pair of a read and written through a pointer of its own
template <class C> inline void psModulateColourPairs(C& a, register const void* b) {
    register u8* lo = &a.r;
    register u8* hi = &a.b;
    register f32 ahi, alo, k, blo, bhi;
    asm {
        psq_l alo, 0(lo), 0, 2
        psq_l ahi, 0(hi), 0, 2
        psq_l blo, 0(b), 0, 2
        psq_l bhi, 2(b), 0, 2
        ps_mul blo, alo, blo
    }
    k = 0.003921569f;
    asm {
        ps_mul bhi, ahi, bhi
        ps_muls0 blo, blo, k
        ps_muls0 bhi, bhi, k
        psq_st blo, 0(lo), 0, 2
        psq_st bhi, 0(hi), 0, 2
    }
}

// psModulateColour (variant)
template <class C> inline void psModulateColourBLow(register void* a, const C& b) {
    register f32 ahi, alo, k, blo, bhi;
    register const void* b0;
    register const void* b1;
    asm {
        psq_l alo, 0(a), 0, 2
        psq_l ahi, 2(a), 0, 2
    }
    b0 = &b;
    asm { psq_l blo, 0(b0), 0, 2 }
    b1 = &b;
    asm {
        psq_l bhi, 2(b1), 0, 2
        ps_mul blo, alo, blo
    }
    k = 0.003921569f;
    asm {
        ps_mul bhi, ahi, bhi
        ps_muls0 blo, blo, k
        ps_muls0 bhi, bhi, k
        psq_st blo, 0(a), 0, 2
        psq_st bhi, 2(a), 0, 2
    }
}

// psRotateX with each row pair read and written through a pointer of its own
template <class M> inline void psRotateXPairs(M& mat, register f32 sine, register f32 cosine) {
    register f32* y0 = &mat.m[1][0];
    register f32* y2 = &mat.m[1][2];
    register f32* z0 = &mat.m[2][0];
    register f32* z2 = &mat.m[2][2];
    register f32 yxy, yzw, zxy, zzw, yxyC, sXy, newYxy, yzwC, newYzw, sZw, zxyC, newZxy, zzwC, yxyS, yzwS, newZzw;
    register f32 zero = 0.0f;
    asm {
        psq_l yxy, 0(y0), 0, 0
        psq_l zxy, 0(z0), 0, 0
        ps_merge00 sXy, sine, sine
        psq_l yzw, 0(y2), 0, 0
        ps_merge00 sZw, sine, sine
        ps_muls0 yxyC, yxy, cosine
        ps_muls0 zxyC, zxy, cosine
        psq_l zzw, 0(z2), 0, 0
        ps_muls0 yxyS, yxy, sine
        ps_muls0 yzwC, yzw, cosine
        stfs zero, 4(y2)
        ps_sub newZxy, zxyC, yxyS
        stfs zero, 4(z2)
        ps_madds0 newYxy, zxy, sXy, yxyC
        ps_madds0 newYzw, zzw, sZw, yzwC
        psq_st newZxy, 0(z0), 0, 0
        ps_muls0 zzwC, zzw, cosine
        ps_muls0 yzwS, yzw, sine
        psq_st newYxy, 0(y0), 0, 0
        stfs newYzw, 0(y2)
        ps_sub newZzw, zzwC, yzwS
        stfs newZzw, 0(z2)
    }
}

// psRotateY with each row pair read and written through a pointer of its own
template <class M> inline void psRotateYPairs(M& mat, register f32 sine, register f32 cosine) {
    register f32* x0 = &mat.m[0][0];
    register f32* x2 = &mat.m[0][2];
    register f32* z0 = &mat.m[2][0];
    register f32* z2 = &mat.m[2][2];
    register f32 xxy, xzw, zxy, zzw, xxyC, xxyS, zxyS, cXy, newZxy, newXxy, xzwS, xzwC, cZw, zzwS, newZzw, newXzw;
    register f32 zero = 0.0f;
    asm {
        psq_l xxy, 0(x0), 0, 0
        psq_l xzw, 0(x2), 0, 0
        ps_muls0 xxyS, xxy, sine
        psq_l zzw, 0(z2), 0, 0
        ps_merge00 cXy, cosine, cosine
        psq_l zxy, 0(z0), 0, 0
        ps_merge00 cZw, cosine, cosine
        ps_madds0 newZxy, zxy, cXy, xxyS
        stfs zero, 4(x2)
        ps_muls0 xzwS, xzw, sine
        stfs zero, 4(z2)
        ps_muls0 xxyC, xxy, cosine
        ps_muls0 zxyS, zxy, sine
        ps_madds0 newZzw, zzw, cZw, xzwS
        psq_st newZxy, 0(z0), 0, 0
        ps_muls0 xzwC, xzw, cosine
        ps_sub newXxy, xxyC, zxyS
        ps_muls0 zzwS, zzw, sine
        stfs newZzw, 0(z2)
        psq_st newXxy, 0(x0), 0, 0
        ps_sub newXzw, xzwC, zzwS
        stfs newXzw, 0(x2)
    }
}

// psRotateZ with each row pair read and written through a pointer of its own
template <class M> inline void psRotateZPairs(M& mat, register f32 sine, register f32 cosine) {
    register f32* x0 = &mat.m[0][0];
    register f32* x2 = &mat.m[0][2];
    register f32* y0 = &mat.m[1][0];
    register f32* y2 = &mat.m[1][2];
    register f32 yxy, xxy, xzw, xxyC, newXxy, yzw, newXzw, sXy, yxyC, xzwC, xxyS, yzwC, newYxy, sZw, xzwS, newYzw;
    register f32 zero = 0.0f;
    asm {
        psq_l xzw, 0(x2), 0, 0
        ps_merge00 sZw, sine, sine
        psq_l yzw, 0(y2), 0, 0
        ps_merge00 sXy, sine, sine
        psq_l xxy, 0(x0), 0, 0
        ps_muls0 xzwC, xzw, cosine
        ps_muls0 yzwC, yzw, cosine
        ps_muls0 xxyC, xxy, cosine
        psq_l yxy, 0(y0), 0, 0
        ps_madds0 newXzw, yzw, sZw, xzwC
        ps_muls0 xzwS, xzw, sine
        ps_madds0 newXxy, yxy, sXy, xxyC
        ps_muls0 yxyC, yxy, cosine
        ps_sub newYzw, yzwC, xzwS
        ps_muls0 xxyS, xxy, sine
        ps_sub newYxy, yxyC, xxyS
        stfs newXzw, 0(x2)
        stfs zero, 4(x2)
        stfs newYzw, 0(y2)
        stfs zero, 4(y2)
        psq_st newXxy, 0(x0), 0, 0
        psq_st newYxy, 0(y0), 0, 0
    }
}

// 32-byte copy as four float pairs, all loads before the stores
inline void psCopyVec4x2(register void* dst, register const void* src) {
    register f32 hi0, lo0, hi1, lo1;
    asm {
        psq_l lo0, 0x00(src), 0, 0
        psq_l hi0, 0x08(src), 0, 0
        psq_l lo1, 0x10(src), 0, 0
        psq_l hi1, 0x18(src), 0, 0
        psq_st lo0, 0x00(dst), 0, 0
        psq_st hi0, 0x08(dst), 0, 0
        psq_st lo1, 0x10(dst), 0, 0
        psq_st hi1, 0x18(dst), 0, 0
    }
}

// v * s by value, all four lanes, the zw pair loaded through a pointer of its own
template <class V> inline V psScale4ZwOwn(const V& a, register f32 s) {
    V t;
    register V* d = &t;
    register const V* v = &a;
    register const f32* hi = &a.z;
    register f32 xy, zw, rxy, rzw;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 0(hi), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    return t;
}

// A vector's two pairs, already in registers (psLoadVec4Pairs), stored at dst
inline void psStoreVec4Pairs(register void* dst, register f32 lo, register f32 hi) {
    asm {
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 8(dst), 0, 0
    }
}

// A vector's two pairs loaded once, for psStoreVec4Pairs
inline void psLoadVec4Pairs(register const void* src, f32& outLo, f32& outHi) {
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
    }
    outLo = lo;
    outHi = hi;
}

// colour.rgb . weights (GQR2: u8 pairs)
template <class W>
inline f32 psDotColourU8WeightsLate(register const void* c, const W& weights) {
    register f32 crg, cba, wzw, wxy;
    asm {
        psq_l crg, 0(c), 0, 2
        psq_l cba, 2(c), 0, 2
    }
    register const void* w = &weights;
    asm {
        psq_l wxy, 0(w), 0, 0
        psq_l wzw, 8(w), 0, 0
        ps_mul wxy, crg, wxy
        ps_sum0 wxy, wxy, wxy, wxy
        ps_madds0 wxy, cba, wzw, wxy
    }
    return wxy;
}

// d.xyz = a.xyz + b.xyz, d.w = a.w
inline void psAddVec3KeepW(register void* d, register const void* a, register const void* b) {
    register const void* pa = a;
    register const void* pb = b;
    register f32 rxy, axy, bxy, rz, az, bz;
    asm {
        psq_l bxy, 0(pb), 0, 0
        psq_l bz, 8(pb), 0, 0
        psq_l axy, 0(pa), 0, 0
        ps_add rxy, axy, bxy
        psq_l az, 8(pa), 0, 0
        psq_st rxy, 0(d), 0, 0
        ps_add rz, az, bz
        psq_st az, 8(d), 0, 0
        stfs rz, 8(d)
    }
}

// d = a * w.w + b * w.z + c * w.y + e * w.x over four lanes (a cubic Bernstein sum)
inline void psCubicSum4(register void* d, register const void* a, register const void* b, register const void* c,
                        register const void* e, register const void* w) {
    register f32 wzw, axy, azw, bxy, bzw, wxy, cxy, czw, exy, ezw;
    register f32 xy0, zw0, xy1, zw1, xy2, zw2, xy3, zw3;
    asm {
        psq_l wzw, 8(w), 0, 0
        psq_l axy, 0(a), 0, 0
        psq_l azw, 8(a), 0, 0
        ps_muls1 xy0, axy, wzw
        psq_l bxy, 0(b), 0, 0
        ps_muls1 zw0, azw, wzw
        psq_l bzw, 8(b), 0, 0
        psq_l wxy, 0(w), 0, 0
        ps_madds0 xy1, bxy, wzw, xy0
        ps_madds0 zw1, bzw, wzw, zw0
        psq_l cxy, 0(c), 0, 0
        psq_l czw, 8(c), 0, 0
        ps_madds1 xy2, cxy, wxy, xy1
        psq_l exy, 0(e), 0, 0
        ps_madds1 zw2, czw, wxy, zw1
        psq_l ezw, 8(e), 0, 0
        ps_madds0 xy3, exy, wxy, xy2
        ps_madds0 zw3, ezw, wxy, zw2
        psq_st xy3, 0(d), 0, 0
        psq_st zw3, 8(d), 0, 0
    }
}

// x*x + y*y + z*z of a vector held as its xy pair and z in registers
inline f32 psLengthSqPair(register f32 xy, register f32 z) {
    register f32 sum, t;
    asm {
        ps_mul t, xy, xy
        ps_sum0 t, t, t, t
        fmadds sum, z, z, t
    }
    return sum;
}

// Both lanes of a pair times s
inline f32 psScalePair(register f32 xy, register f32 s) {
    register f32 r;
    asm {
        ps_muls0 r, xy, s
    }
    return r;
}

// A float pair stored
inline void psStorePair(register void* p, register f32 xy) {
    asm {
        psq_st xy, 0(p), 0, 0
    }
}

// n . p over xyz, n's xy pair and z already in registers
inline f32 psDot3Pair(register f32 nxy, register f32 nz, register const void* p) {
    register f32 s, t, pxy, sum, pz;
    asm {
        psq_l pxy, 0(p), 0, 0
        ps_mul t, nxy, pxy
        ps_sum0 s, t, t, t
        lfs pz, 8(p)
        fmadds sum, nz, pz, s
    }
    return sum;
}

// c's four u8 lanes moved toward to's by t: c + (to - c) * t (GQR2, set by the caller)
inline void psBlendColourRgba(register void* c, register const void* to, register f32 t) {
    register f32 c0, c1, t0, t1;
    asm {
        psq_l c0, 0(c), 0, 2
        psq_l c1, 2(c), 0, 2
        psq_l t0, 0(to), 0, 2
        psq_l t1, 2(to), 0, 2
        ps_sub t0, t0, c0
        ps_sub t1, t1, c1
        ps_madds0 t0, t0, t, c0
        ps_madds0 t, t1, t, c1
        psq_st t0, 0(c), 0, 2
        psq_st t, 2(c), 0, 2
    }
}

// psCubicSum4 (variant)
inline void psCubicSum4WxyFirst(register void* d, register const void* a, register const void* b, register const void* c,
                                register const void* e, register const void* w) {
    register f32 wxy, wzw, axy, azw, bxy, bzw, cxy, czw, exy, ezw, xy0, zw0, xy1, zw1, xy2, zw2, xy3, zw3;
    asm {
        psq_l wzw, 8(w), 0, 0
        psq_l axy, 0(a), 0, 0
        psq_l azw, 8(a), 0, 0
        ps_muls1 xy0, axy, wzw
        psq_l bxy, 0(b), 0, 0
        ps_muls1 zw0, azw, wzw
        psq_l bzw, 8(b), 0, 0
        psq_l wxy, 0(w), 0, 0
        ps_madds0 xy1, bxy, wzw, xy0
        ps_madds0 zw1, bzw, wzw, zw0
        psq_l cxy, 0(c), 0, 0
        psq_l czw, 8(c), 0, 0
        ps_madds1 xy2, cxy, wxy, xy1
        psq_l exy, 0(e), 0, 0
        ps_madds1 zw2, czw, wxy, zw1
        psq_l ezw, 8(e), 0, 0
        ps_madds0 xy3, exy, wxy, xy2
        ps_madds0 zw3, ezw, wxy, zw2
        psq_st xy3, 0(d), 0, 0
        psq_st zw3, 8(d), 0, 0
    }
}

// psCubicSum4 (variant)
inline void psCubicSum4ZwFirst(register void* d, register const void* a, register const void* b, register const void* c,
                               register const void* e, register const void* w) {
    register f32 zw3, xy3, ezw, zw2, exy, xy2, cxy, czw, zw1, xy1, bzw, bxy, wzw, wxy, zw0, xy0, azw, axy;
    asm {
        psq_l wzw, 8(w), 0, 0
        psq_l axy, 0(a), 0, 0
        psq_l azw, 8(a), 0, 0
        ps_muls1 xy0, axy, wzw
        psq_l bxy, 0(b), 0, 0
        ps_muls1 zw0, azw, wzw
        psq_l bzw, 8(b), 0, 0
        psq_l wxy, 0(w), 0, 0
        ps_madds0 xy1, bxy, wzw, xy0
        ps_madds0 zw1, bzw, wzw, zw0
        psq_l cxy, 0(c), 0, 0
        psq_l czw, 8(c), 0, 0
        ps_madds1 xy2, cxy, wxy, xy1
        psq_l exy, 0(e), 0, 0
        ps_madds1 zw2, czw, wxy, zw1
        psq_l ezw, 8(e), 0, 0
        ps_madds0 xy3, exy, wxy, xy2
        ps_madds0 zw3, ezw, wxy, zw2
        psq_st xy3, 0(d), 0, 0
        psq_st zw3, 8(d), 0, 0
    }
}

// psCubicSum4 over the four columns of a 4 x 4 grid: d[i] from p[i], p[i + 4], p[i + 8], p[i + 12], the weights
// loaded once
inline void psCubicSum4Columns(register void* d, register const void* p, register const void* w) {
    register f32 e7, e6, e5, e4, e3, e2, e1, c7, c6, e0, c5, c4, c3, c2, c1, b7, c0, b6, b5, b4, b3, b2, b1, b0;
    register f32 r7, r6, r5, r4, r3, r2, r1, r0, wzw, wxy, a7, a6, a5, a4, a3, a2, a1, a0;
    asm {
        psq_l wzw, 8(w), 0, 0
        psq_l a0, 0x00(p), 0, 0
        psq_l a1, 0x08(p), 0, 0
        psq_l a2, 0x10(p), 0, 0
        psq_l a3, 0x18(p), 0, 0
        psq_l a4, 0x20(p), 0, 0
        psq_l a5, 0x28(p), 0, 0
        psq_l a6, 0x30(p), 0, 0
        psq_l a7, 0x38(p), 0, 0
        ps_muls1 a0, a0, wzw
        ps_muls1 a1, a1, wzw
        ps_muls1 a2, a2, wzw
        ps_muls1 a3, a3, wzw
        ps_muls1 a4, a4, wzw
        ps_muls1 a5, a5, wzw
        ps_muls1 a6, a6, wzw
        ps_muls1 a7, a7, wzw
        psq_l b0, 0x40(p), 0, 0
        psq_l b1, 0x48(p), 0, 0
        psq_l b2, 0x50(p), 0, 0
        psq_l b3, 0x58(p), 0, 0
        psq_l b4, 0x60(p), 0, 0
        psq_l b5, 0x68(p), 0, 0
        psq_l b6, 0x70(p), 0, 0
        psq_l b7, 0x78(p), 0, 0
        ps_madds0 a0, b0, wzw, a0
        ps_madds0 a1, b1, wzw, a1
        ps_madds0 a2, b2, wzw, a2
        ps_madds0 a3, b3, wzw, a3
        ps_madds0 a4, b4, wzw, a4
        ps_madds0 a5, b5, wzw, a5
        ps_madds0 a6, b6, wzw, a6
        ps_madds0 a7, b7, wzw, a7
        psq_l wxy, 0(w), 0, 0
        psq_l c0, 0x80(p), 0, 0
        psq_l c1, 0x88(p), 0, 0
        psq_l c2, 0x90(p), 0, 0
        psq_l c3, 0x98(p), 0, 0
        psq_l c4, 0xa0(p), 0, 0
        psq_l c5, 0xa8(p), 0, 0
        psq_l c6, 0xb0(p), 0, 0
        psq_l c7, 0xb8(p), 0, 0
        ps_madds1 a0, c0, wxy, a0
        ps_madds1 a1, c1, wxy, a1
        ps_madds1 a2, c2, wxy, a2
        ps_madds1 a3, c3, wxy, a3
        ps_madds1 a4, c4, wxy, a4
        ps_madds1 a5, c5, wxy, a5
        ps_madds1 a6, c6, wxy, a6
        ps_madds1 a7, c7, wxy, a7
        psq_l e0, 0xc0(p), 0, 0
        psq_l e1, 0xc8(p), 0, 0
        psq_l e2, 0xd0(p), 0, 0
        psq_l e3, 0xd8(p), 0, 0
        psq_l e4, 0xe0(p), 0, 0
        psq_l e5, 0xe8(p), 0, 0
        psq_l e6, 0xf0(p), 0, 0
        psq_l e7, 0xf8(p), 0, 0
        ps_madds0 r0, e0, wxy, a0
        ps_madds0 r1, e1, wxy, a1
        ps_madds0 r2, e2, wxy, a2
        ps_madds0 r3, e3, wxy, a3
        ps_madds0 r4, e4, wxy, a4
        ps_madds0 r5, e5, wxy, a5
        ps_madds0 r6, e6, wxy, a6
        ps_madds0 r7, e7, wxy, a7
        psq_st r0, 0x00(d), 0, 0
        psq_st r1, 0x08(d), 0, 0
        psq_st r2, 0x10(d), 0, 0
        psq_st r3, 0x18(d), 0, 0
        psq_st r4, 0x20(d), 0, 0
        psq_st r5, 0x28(d), 0, 0
        psq_st r6, 0x30(d), 0, 0
        psq_st r7, 0x38(d), 0, 0
    }
}

// One s16 to one float (GQR3: the texture coordinates' scale)
inline f32 psLoadS16Q3(register const void* src) {
    register f32 v;
    asm {
        psq_l v, 0(src), 1, 3
    }
    return v;
}

// (a, b) as one pair
inline f32 psMakePair(register f32 a, register f32 b) {
    register f32 r, bb, aa;
    asm {
        ps_merge00 aa, a, a
        ps_merge00 bb, b, b
        ps_merge00 r, aa, bb
    }
    return r;
}

// A colour's rgb scaled by s and its alpha by sa.y, stored as four bytes
inline void psStoreColourScaledU8(register void* d, register const void* c, register f32 s, register f32 sa) {
    register f32 zw, xy;
    asm {
        psq_l xy, 0(c), 0, 0
        psq_l zw, 8(c), 0, 0
        ps_muls0 xy, xy, s
        ps_mul zw, zw, sa
        psq_st xy, 0(d), 0, 2
        psq_st zw, 2(d), 0, 2
    }
}

// xyz as three s16 (GQR5) from two native pairs
inline void psStoreXyzS16Pairs(register void* d, register __vec2x32float__ xy, register __vec2x32float__ zw) {
    asm {
        psq_st xy, 0(d), 0, 5
        psq_st zw, 4(d), 1, 5
    }
}

// Four floats as four s16 (GQR5)
inline void psStoreVec4S16(register void* d, register const void* v) {
    register f32 zw, xy;
    asm {
        psq_l xy, 0(v), 0, 0
        psq_l zw, 8(v), 0, 0
        psq_st xy, 0(d), 0, 5
        psq_st zw, 4(d), 0, 5
    }
}

// -(d . t) for the translation column t of a 3 x 4 matrix a (its fourth floats at 0x0C, 0x1C, 0x2C), turned by
// the rows of p first when there is one
inline f32 psNegDotColumn3(register const void* a, register const void* p, register const void* d) {
    register f32 v7, v6, v5, v4, v3, v2, v1, v0;
    if (p) {
        asm {
            psq_l v2, 0x8(a), 0, 0
            psq_l v5, 0x0(p), 0, 0
            psq_l v6, 0x10(p), 0, 0
            ps_muls0 v0, v2, v5
            psq_l v3, 0x18(a), 0, 0
            ps_muls0 v1, v2, v6
            psq_l v7, 0x20(p), 0, 0
            psq_l v4, 0x28(a), 0, 0
            ps_madds1 v0, v3, v5, v0
            ps_madds1 v1, v3, v6, v1
            psq_l v5, 0x8(p), 0, 0
            psq_l v6, 0x18(p), 0, 0
            ps_muls0 v2, v2, v7
            ps_madds0 v0, v4, v5, v0
            ps_madds0 v1, v4, v6, v1
            ps_madds1 v2, v3, v7, v2
            psq_l v5, 0x28(p), 0, 0
            ps_neg v3, v0
            psq_l v6, 0x0(d), 0, 0
            ps_neg v1, v1
            ps_madds0 v0, v4, v5, v2
            psq_l v2, 0x8(d), 0, 0
            ps_merge11 v1, v3, v1
            ps_neg v0, v0
            ps_mul v1, v6, v1
            ps_muls1 v0, v2, v0
            ps_sum0 v1, v1, v1, v1
            ps_add v0, v0, v1
        }
    } else {
        asm {
            psq_l v0, 0x8(a), 0, 0
            psq_l v1, 0x18(a), 0, 0
            ps_neg v0, v0
            psq_l v2, 0x28(a), 0, 0
            ps_neg v1, v1
            psq_l v3, 0x0(d), 0, 0
            ps_neg v2, v2
            psq_l v4, 0x8(d), 0, 0
            ps_merge11 v0, v0, v1
            ps_muls1 v1, v4, v2
            ps_mul v0, v3, v0
            ps_sum0 v0, v0, v0, v0
            ps_add v0, v1, v0
        }
    }
    return v0;
}

// The rgb bytes of a colour times s (GQR2 in, GQR7 out), alpha kept
inline void psScaleColourRgbQ7(register u8* c, register f32 s) {
    register f32 rg, ba;
    asm {
        psq_l rg, 0(c), 0, 2
        psq_l ba, 2(c), 0, 2
        ps_muls0 rg, rg, s
        ps_muls0 ba, ba, s
        psq_st rg, 0(c), 0, 7
        psq_st ba, 2(c), 1, 7
    }
}

// One byte times s (GQR2 in, GQR7 out)
inline void psScaleByteQ7(register u8* c, register f32 s) {
    register f32 v;
    asm {
        psq_l v, 0(c), 1, 2
        fmuls v, s, v
        psq_st v, 0(c), 1, 7
    }
}

// d.xyz = a.xyz - b.xyz, returning |d|^2
inline f32 psSubVec3LengthSqTail(register void* d, register const void* a, register const void* b) {
    f32 lengthSq;
    f32 z;
    register f32 t;
    register double az;
    register f32 s, dxy, bz, axy, bxy;
    register double dz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        ps_sub dxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_sub dz, az, bz
        ps_mul t, dxy, dxy
        psq_st dxy, 0(d), 0, 0
        ps_sum0 s, t, t, t
        stfs dz, 8(d)
    }
    z = dz;
    lengthSq = z * z + s;
    return lengthSq;
}

// m = the 4x4 identity from a given 1.0
inline void psSetIdentity44Keep(register void* m, register f32 one) {
    register f32 b, a, zero, c;
    asm {
        fsubs zero, one, one
        ps_merge00 a, one, one
        ps_merge00 b, zero, zero
        ps_merge00 c, zero, zero
        ps_merge00 zero, one, one
        ps_merge01 a, b, a
        ps_merge01 c, zero, c
        ps_sub zero, a, a
        psq_st c, 0x00(m), 0, 0
        psq_st zero, 0x08(m), 0, 0
        psq_st a, 0x10(m), 0, 0
        psq_st zero, 0x18(m), 0, 0
        psq_st zero, 0x20(m), 0, 0
        psq_st c, 0x28(m), 0, 0
        psq_st zero, 0x30(m), 0, 0
        psq_st a, 0x38(m), 0, 0
    }
}

// a . b over xy (a loaded first)
inline f32 psDotXyAFirst(register const void* a, register const void* b) {
    register f32 axy, bxy, t, r;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_mul t, axy, bxy
        ps_sum0 r, t, t, t
    }
    return r;
}

// Reciprocal square root estimate of x (ps_rsqrte)
inline f32 psRsqrte(register f32 x) {
    register f32 r;
    asm {
        .volatile
        ps_rsqrte r, x
    }
    return r;
}

// The plane's distance to a box: the corner furthest along its normal, picked per component by the normal's
// sign, dotted with the normal, minus w
inline f32 psBoxPlaneDistance(register const void* plane, const void* min, const void* max) {
    register const f32 *maxZW, *maxXY, *minZW, *minXY;
    register f32 npzw, cxy, hi, lo, pzw, pxy;
    minXY = (const f32*)min;
    maxXY = (const f32*)max;
    minZW = (const f32*)min + 2;
    maxZW = (const f32*)max + 2;
    asm {
        psq_l pxy, 0(plane), 0, 0
        psq_l lo, 0(minXY), 0, 0
        psq_l hi, 0(maxXY), 0, 0
        psq_l pzw, 8(plane), 0, 0
        ps_sel cxy, pxy, hi, lo
        psq_l lo, 0(minZW), 0, 0
        psq_l hi, 0(maxZW), 0, 0
        ps_neg npzw, pzw
        ps_mul cxy, cxy, pxy
        ps_sel pxy, pzw, hi, lo
        ps_sum0 lo, cxy, cxy, cxy
        ps_madds0 pxy, pxy, pzw, lo
        ps_sum0 pxy, pxy, npzw, npzw
    }
    return pxy;
}

// One byte times s (GQR2: u8 both ways)
inline void psScaleByteU8(register u8* c, register f32 s) {
    register f32 v;
    asm {
        psq_l v, 0(c), 1, 2
        fmuls s, s, v
        psq_st s, 0(c), 1, 2
    }
}

// A point's depth against a plane given as two float pairs
inline f32 psPlaneDepth(register const void* v, register const void* planeXy, register const void* planeZw) {
    register f32 vzw, vxy, pzw, pxy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 8(v), 0, 0
        psq_l pxy, 0(planeXy), 0, 0
        psq_l pzw, 0(planeZw), 0, 0
        ps_mul pxy, vxy, pxy
        ps_sum0 pxy, pxy, pxy, pxy
        ps_madds0 pxy, vzw, pzw, pxy
        ps_sum0 pxy, pxy, pzw, pzw
    }
    return pxy;
}

// psPlaneDepth (variant)
inline f32 psPlaneDepthZw(register const void* v, register const void* planeXy, register const void* planeZw) {
    register f32 vzw, vxy, pzw, pxy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 8(v), 0, 0
        psq_l pxy, 0(planeXy), 0, 0
        psq_l pzw, 0(planeZw), 0, 0
        ps_mul pxy, vxy, pxy
        ps_sum0 pxy, pxy, pxy, pxy
        ps_madds0 pxy, vzw, pzw, pxy
        ps_sum0 pzw, pxy, pzw, pzw
    }
    return pzw;
}

// A particle's alpha byte (GQR2: u8) faded by depth: times rate * (far - depth)
inline f32 psLoadU8DepthFade(register const void* src, const f32& rate, f32 far, f32 depth) {
    register f32 v;
    asm {
        psq_lu v, 0(src), 1, 2
    }
    v *= rate * (far - depth);
    return v;
}

// The four corners of a particle quad to the write-gather pipe: centre c, half extents a and b, uv rectangle
// (u0 v0 u1 v1) at +0x30; corners c + b - a, c + b + a, c - b + a, c - b - a, each with the colour and its uv
inline void psQuadToFifo(register const void* q, register u32 colour) {
    register u8* fifo;
    register int off;
    register f32 uv23, uv01, bzw, bxy, azw, axy, czw, cxy, t2, t1, t0;
    asm {
        volatile
        psq_l cxy, 0(q), 0, 0
        lis fifo, 0xCC01
        psq_l bxy, 32(q), 0, 0
        li off, -0x8000
        psq_l czw, 8(q), 0, 0
        psq_l bzw, 40(q), 0, 0
        ps_add t1, cxy, bxy
        psq_l axy, 16(q), 0, 0
        ps_add t0, czw, bzw
        psq_l azw, 24(q), 0, 0
        ps_sub t1, t1, axy
        ps_sub t0, t0, azw
        psq_stx t1, fifo, off, 0, 0
        stfs t0, -0x8000(fifo)
        stw colour, -0x8000(fifo)
        psq_l uv01, 48(q), 0, 0
        psq_l uv23, 56(q), 0, 0
        psq_stx uv01, fifo, off, 0, 0
        ps_add t1, cxy, bxy
        ps_add t0, czw, bzw
        ps_add t1, axy, t1
        ps_add t2, azw, t0
        psq_stx t1, fifo, off, 0, 0
        ps_merge01 t0, uv23, uv01
        stfs t2, -0x8000(fifo)
        stw colour, -0x8000(fifo)
        psq_stx t0, fifo, off, 0, 0
        ps_sub t1, cxy, bxy
        ps_sub t0, czw, bzw
        ps_add t1, axy, t1
        ps_add t0, azw, t0
        psq_stx t1, fifo, off, 0, 0
        stfs t0, -0x8000(fifo)
        stw colour, -0x8000(fifo)
        psq_stx uv23, fifo, off, 0, 0
        ps_sub t1, cxy, bxy
        ps_sub t0, czw, bzw
        ps_sub t1, t1, axy
        ps_sub t2, t0, azw
        psq_stx t1, fifo, off, 0, 0
        ps_merge01 t0, uv01, uv23
        stfs t2, -0x8000(fifo)
        stw colour, -0x8000(fifo)
        psq_stx t0, fifo, off, 0, 0
    }
}

// a + b by value over all four lanes
template <class V> inline V psAdd4(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 axy, bxy, azw, bzw;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        ps_add bxy, axy, bxy
        psq_st bxy, 0(d), 0, 0
        psq_l azw, 8(pa), 0, 0
        psq_l bzw, 8(pb), 0, 0
        ps_add bzw, azw, bzw
        psq_st bzw, 8(d), 0, 0
    }
    return t;
}

// x*x + y*y of v's xy pair
inline f32 psLengthSqXy(register const void* v) {
    register f32 xy;
    asm {
        psq_l xy, 0(v), 0, 0
        ps_mul xy, xy, xy
        ps_sum0 xy, xy, xy, xy
    }
    return xy;
}

// d = a * b on three-row axes (rows of four floats, no translation)
inline void psMulAxes3x4(register void* d, register const void* a, register const void* b) {
    register f32 v31, v13, v12, v11, v10, v9, v8, v7, v6, v5, v4, v3, v2, v1, v0;
    asm {
        psq_l v3, 0x0(b), 0, 0
        psq_l v9, 0x0(a), 0, 0
        psq_l v5, 0x8(b), 0, 0
        ps_muls0 v0, v3, v9
        psq_l v6, 0x10(b), 0, 0
        psq_l v11, 0x10(a), 0, 0
        ps_muls0 v1, v5, v9
        psq_l v13, 0x20(a), 0, 0
        psq_l v8, 0x18(b), 0, 0
        ps_madds1 v0, v6, v9, v0
        psq_l v7, 0x20(b), 0, 0
        psq_l v10, 0x8(a), 0, 0
        ps_muls0 v2, v3, v11
        ps_muls0 v4, v3, v13
        psq_l v12, 0x18(a), 0, 0
        ps_muls0 v3, v5, v11
        psq_l v31, 0x28(a), 0, 0
        ps_muls0 v5, v5, v13
        ps_madds1 v1, v8, v9, v1
        psq_l v9, 0x28(b), 0, 0
        ps_madds0 v0, v7, v10, v0
        ps_madds1 v2, v6, v11, v2
        ps_madds1 v3, v8, v11, v3
        psq_st v0, 0x0(d), 0, 0
        ps_madds0 v0, v9, v10, v1
        ps_madds0 v1, v7, v12, v2
        ps_madds0 v2, v9, v12, v3
        ps_madds1 v4, v6, v13, v4
        psq_st v0, 0x8(d), 0, 0
        ps_madds1 v5, v8, v13, v5
        psq_st v1, 0x10(d), 0, 0
        ps_madds0 v3, v7, v31, v4
        ps_madds0 v0, v9, v31, v5
        psq_st v2, 0x18(d), 0, 0
        psq_st v3, 0x20(d), 0, 0
        psq_st v0, 0x28(d), 0, 0
    }
}

// d = a + (b - a) * t on four bytes (GQR2: u8 pairs)
inline void psBlendU8x4(register void* d, register const void* a, register const void* b, register f32 t) {
    register f32 a2, a0, b2, hi, b0;
    asm {
        psq_l a0, 0x0(a), 0, 2
        psq_l a2, 0x2(a), 0, 2
        psq_l b0, 0x0(b), 0, 2
        psq_l b2, 0x2(b), 0, 2
        ps_sub b0, b0, a0
        ps_sub b2, b2, a2
        ps_madds0 b0, b0, t, a0
        ps_madds0 hi, b2, t, a2
        psq_st b0, 0x0(d), 0, 2
        psq_st hi, 0x2(d), 0, 2
    }
}

// x*x + y*y of v's xy pair
inline f32 psLengthSqXySum(register const void* v) {
    register f32 sum, xy;
    asm {
        psq_l xy, 0(v), 0, 0
        ps_mul xy, xy, xy
        ps_sum0 sum, xy, xy, xy
    }
    return sum;
}

// p.xy += v.xy * s; z is left to C
inline void psMaddsXy(register void* p, register const void* v, register f32 s) {
    register f32 pxy, vxy, ss;
    asm {
        psq_l pxy, 0(p), 0, 0
        psq_l vxy, 0(v), 0, 0
        ps_merge00 ss, s, s
        ps_madds0 ss, vxy, ss, pxy
        psq_st ss, 0(p), 0, 0
    }
}

// v.xy *= s, z and w untouched
inline void psScaleXyInPlace(register void* v, register f32 s) {
    register f32 xy;
    asm {
        psq_l xy, 0(v), 0, 0
        ps_muls0 s, xy, s
        psq_st s, 0(v), 0, 0
    }
}

// d = s in all four lanes
inline void psSplatVec4(register void* d, register f32 s) {
    register f32 r, zw, xy;
    asm {
        ps_merge00 zw, s, s
        ps_merge00 xy, s, s
        ps_merge00 r, xy, zw
        psq_st r, 0(d), 0, 0
        psq_st r, 8(d), 0, 0
    }
}

// d.xy = v.xy * s, d.zw untouched
inline void psScaleXy(register void* d, register const void* v, register f32 s) {
    register f32 r, xy;
    asm {
        psq_l xy, 0(v), 0, 0
        ps_muls0 r, xy, s
        psq_st r, 0(d), 0, 0
    }
}

// psDotRows3 with the results stored by C
inline void psDotRows3Store(register void* d, register const void* m, register const void* v) {
    register f32 vz, z0, z1, z2, vxy, m0, m1, m2;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        psq_l m2, 32(m), 0, 0
        ps_mul m0, vxy, m0
        ps_mul m1, vxy, m1
        lfs vz, 8(v)
        ps_mul m2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 m0, m0, m0, m0
        ps_sum0 m1, m1, m1, m1
        lfs z1, 24(m)
        ps_sum0 m2, m2, m2, m2
        lfs z2, 40(m)
        fmadds m0, vz, z0, m0
        fmadds m1, vz, z1, m1
        fmadds m2, vz, z2, m2
    }
    ((f32*)d)[0] = m0;
    ((f32*)d)[1] = m1;
    ((f32*)d)[2] = m2;
}

// a.xyz += b.xyz, a.w untouched, each pair of a through a pointer of its own
template <class V> inline void psAddVec3PairsTo(V& a, register const void* b) {
    register f32* pxy = &a.x;
    register f32* pz = &a.z;
    register f32 bz, bxy, az, axy;
    asm {
        psq_l axy, 0(pxy), 0, 0
        psq_l az, 0(pz), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add axy, axy, bxy
        ps_add az, az, bz
        psq_st axy, 0(pxy), 0, 0
        stfs az, 0(pz)
    }
}

// d.xyz = a.xyz - b.xyz, w untouched; returns the xy difference pair
inline f32 psSubVec3KeepXy(register void* d, register const void* a, register const void* b) {
    register f32 axy, bxy, az, dxy, bz, dz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        ps_sub dxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_sub dz, az, bz
        psq_st dxy, 0(d), 0, 0
        stfs dz, 8(d)
    }
    return dxy;
}

// x * x + y * y of a pair held in a register
inline f32 psPairSumSq(register f32 xy) {
    register f32 sq;
    asm {
        ps_mul sq, xy, xy
        ps_sum0 sq, sq, sq, sq
    }
    return sq;
}

// psBoxPlaneDistance over one box (low corner at +0, high at +0x10)
inline f32 psBoxPlaneDistanceLow(register const void* plane, register const void* box) {
    register f32 npzw, cxy, hzw, lzw, hxy, lxy, pzw, pxy;
    asm {
        psq_l pxy, 0(plane), 0, 0
        psq_l lxy, 0(box), 0, 0
        psq_l hxy, 16(box), 0, 0
        psq_l pzw, 8(plane), 0, 0
        ps_sel cxy, pxy, lxy, hxy
        psq_l lzw, 8(box), 0, 0
        psq_l hzw, 24(box), 0, 0
        ps_neg npzw, pzw
        ps_mul cxy, cxy, pxy
        ps_sel pxy, pzw, lzw, hzw
        ps_sum0 lzw, cxy, cxy, cxy
        ps_madds0 pxy, pxy, pzw, lzw
        ps_sum0 pxy, pxy, npzw, npzw
    }
    return pxy;
}

// psCopyRows3XformRow (variant)
inline void psCopyRows3XformRowZwFirst(register void* d, register const void* v, register const void* m) {
    register f32 vzw, m3xy, vxy, m0zw, m0xy, m1zw, m1xy, m2zw, m2xy, xy, zw;
    asm {
        psq_l vxy, 0x0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        ps_muls0 xy, m0xy, vxy
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw, m0zw, vxy
        psq_l m1xy, 0x10(m), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw, m1zw, vxy, zw
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy, m1xy, vxy, xy
        psq_l m3xy, 0x30(m), 0, 0
        psq_l vxy, 0x38(m), 0, 0
        ps_madds0 zw, m2zw, vzw, zw
        ps_madds0 xy, m2xy, vzw, xy
        psq_st m0xy, 0x0(d), 0, 0
        ps_madds1 zw, vxy, vzw, zw
        psq_st m0zw, 0x8(d), 0, 0
        ps_madds1 xy, m3xy, vzw, xy
        psq_st m1xy, 0x10(d), 0, 0
        psq_st m1zw, 0x18(d), 0, 0
        psq_st m2xy, 0x20(d), 0, 0
        psq_st m2zw, 0x28(d), 0, 0
        psq_st xy, 0x30(d), 0, 0
        psq_st zw, 0x38(d), 0, 0
    }
}

// d.xy = the xy of v.x * m[0] + v.y * m[1] + v.z * m[2]; returns its z
inline f32 psXformDirXyRowsZ(register void* d, register const void* v, register const void* m) {
    register f32 t, a, vzw, vxy, b, t2, c, d2, r, e, g;
    register double z;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l a, 0x0(m), 0, 0
        ps_muls0 t, a, vxy
        psq_l vzw, 8(v), 0, 0
        psq_l b, 0x10(m), 0, 0
        psq_l a, 0x8(m), 0, 0
        ps_madds1 b, b, vxy, t
        ps_muls0 t2, a, vxy
        psq_l c, 0x20(m), 0, 0
        psq_l d2, 0x18(m), 0, 0
        ps_madds0 r, c, vzw, b
        ps_madds1 e, d2, vxy, t2
        psq_st r, 0(d), 0, 0
        psq_l g, 0x28(m), 0, 0
        ps_madds0 z, g, vzw, e
    }
    return z;
}

// m = the 4x4 identity
inline void psSetIdentity44OneZero(register void* m) {
    register f32 one = 1.0f;
    register f32 zero = one - one;
    register f32 z0, o0, zp, v01, o1, z1, v10;
    asm {
        ps_merge00 o0, one, one
        ps_merge00 z0, zero, zero
        ps_merge01 v01, z0, o0
        ps_sub zp, v01, v01
        ps_merge00 z1, zero, zero
        ps_merge00 o1, one, one
        ps_merge01 v10, o1, z1
        psq_st v10, 0x00(m), 0, 0
        psq_st zp, 0x08(m), 0, 0
        psq_st v01, 0x10(m), 0, 0
        psq_st zp, 0x18(m), 0, 0
        psq_st zp, 0x20(m), 0, 0
        psq_st v10, 0x28(m), 0, 0
        psq_st zp, 0x30(m), 0, 0
        psq_st v01, 0x38(m), 0, 0
    }
}

// a + b * t over xyz by value, w from b
template <class V> inline V psMadd3XyC(const V& a, const V& b, register f32 t) {
    V r;
    register V* d = &r;
    register const V* pa = &a;
    register const V* pb = &b;
    register f32 bxy, axy;
    asm {
        psq_l bxy, 0(pb), 0, 0
        psq_l axy, 0(pa), 0, 0
        ps_madds0 axy, bxy, t, axy
        psq_st axy, 0(d), 0, 0
    }
    r.z = t * b.z + a.z;
    r.w = b.w;
    return r;
}

// The set-up of a quaternion interpolation: from copied, to negated when that is the nearer way, to returned
inline f32 psQuatInterpPrepareC(register const void* from, register const void* to, register void* out) {
    register f32 dot, tzw, txy, fzw, fxy, s1, s0, d1, d0;
    asm {
        psq_l fxy, 0(from), 0, 0
        psq_l txy, 0(to), 0, 0
        psq_l fzw, 8(from), 0, 0
        psq_l tzw, 8(to), 0, 0
        ps_sub d0, fxy, txy
        ps_add s0, fxy, txy
        ps_sub d1, fzw, tzw
        ps_add s1, fzw, tzw
        ps_mul d0, d0, d0
        ps_mul d1, d1, d1
        psq_st fxy, 0(out), 0, 0
        ps_mul s0, s0, s0
        ps_mul s1, s1, s1
        psq_st fzw, 8(out), 0, 0
        ps_sum0 d0, d0, d0, d0
        ps_sum0 d1, d1, d1, d1
        ps_sum0 s0, s0, s0, s0
        ps_sum0 s1, s1, s1, s1
        ps_add d1, d0, d1
        ps_add d0, s0, s1
    }
    if (d1 >= d0) {
        asm {
            ps_neg txy, txy
            ps_neg tzw, tzw
        }
    }
    asm {
        ps_mul d1, fxy, txy
        ps_mul s0, fzw, tzw
        psq_st txy, 16(out), 0, 0
        ps_sum0 d1, d1, d1, d1
        psq_st tzw, 24(out), 0, 0
        ps_sum0 s0, s0, s0, s0
        ps_add dot, d1, s0
    }
    return dot;
}

// v *= s in place, each pair through a pointer of its own
template <class V> inline void psScaleVec4PairsOwnInPlace(V& v, register f32 s) {
    register f32* lo = &v.x;
    register f32* hi = &v.z;
    register f32 rxy, rzw, xy, zw;
    asm {
        psq_l xy, 0(lo), 0, 0
        psq_l zw, 0(hi), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(lo), 0, 0
        psq_st rzw, 0(hi), 0, 0
    }
}

// Pair routines with a pointer argument per pair, the zw pair's first.

// d = v * s, each pair through its own pointer
inline void psScalePairs(register f32* dhi, register f32* dlo, register const f32* shi, register const f32* slo, register f32 s) {
    register f32 rzw, rxy, zw, xy;
    asm {
        psq_l xy, 0(slo), 0, 0
        psq_l zw, 0(shi), 0, 0
        ps_muls0 rxy, xy, s
        ps_muls0 rzw, zw, s
        psq_st rxy, 0(dlo), 0, 0
        psq_st rzw, 0(dhi), 0, 0
    }
}

// d = v * s, all four lanes, through psScalePairs
template <class V> inline void psScaleVec4Pairs(V* d, const V* v, f32 s) {
    psScalePairs(&d->z, &d->x, &v->z, &v->x, s);
}

// d = s, each pair through its own pointer
inline void psCopyPairs(register f32* dhi, register f32* dlo, register const f32* shi, register const f32* slo) {
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(slo), 0, 0
        psq_l hi, 0(shi), 0, 0
        psq_st lo, 0(dlo), 0, 0
        psq_st hi, 0(dhi), 0, 0
    }
}

// psModulateColour with b's second pair read through b + 2
inline void psModulateColourBHiPtr(register void* a, register const void* b) {
    register const u8* b2;
    register f32 alo, ahi, blo, bhi, k, lo, hi, scaledLo, scaledHi;
    asm {
        psq_l alo, 0(a), 0, 2
        psq_l ahi, 2(a), 0, 2
        psq_l blo, 0(b), 0, 2
    }
    b2 = (const u8*)((u32)b + 2);
    asm {
        psq_l bhi, 0(b2), 0, 2
        ps_mul lo, alo, blo
    }
    k = 0.003921569f;
    asm {
        ps_mul hi, ahi, bhi
        ps_muls0 scaledLo, lo, k
        ps_muls0 scaledHi, hi, k
        psq_st scaledLo, 0(a), 0, 2
        psq_st scaledHi, 2(a), 0, 2
    }
}

// a * s by value, all four lanes, through a's xy and zw addresses
template <class V> inline V psScale4PairsZwOwn(const V& a, f32 s) {
    V t;
    register V* d = &t;
    register const f32* lo = &a.x;
    register const f32* hi = &a.z;
    register f32 k = s;
    register f32 zw, xy, rzw;
    asm {
        psq_l xy, 0(lo), 0, 0
        psq_l zw, 0(hi), 0, 0
        ps_muls0 xy, xy, k
        ps_muls0 rzw, zw, k
        psq_st xy, 0(d), 0, 0
        psq_st rzw, 8(d), 0, 0
    }
    return t;
}
// dst = src for a 4 x 4 matrix, each destination pair through a pointer of its own
template <class M> inline void psCopyMtx44PairsZwFirst(M& dst, register const void* src) {
    register f32* p00 = &dst.mRow[0].x;
    register f32* p08 = &dst.mRow[0].z;
    register f32* p10 = &dst.mRow[1].x;
    register f32* p18 = &dst.mRow[1].z;
    register f32* p20 = &dst.mRow[2].x;
    register f32* p28 = &dst.mRow[2].z;
    register f32* p30 = &dst.mRow[3].x;
    register f32* p38 = &dst.mRow[3].z;
    register f32 hi0, lo0, hi1, lo1, hi2, lo2, hi3, lo3;
    asm {
        psq_l hi0, 0x08(src), 0, 0
        psq_l lo0, 0x00(src), 0, 0
        psq_l lo1, 0x10(src), 0, 0
        psq_l hi1, 0x18(src), 0, 0
        psq_l lo2, 0x20(src), 0, 0
        psq_l hi2, 0x28(src), 0, 0
        psq_l lo3, 0x30(src), 0, 0
        psq_l hi3, 0x38(src), 0, 0
        psq_st lo0, 0(p00), 0, 0
        psq_st hi0, 0(p08), 0, 0
        psq_st lo1, 0(p10), 0, 0
        psq_st hi1, 0(p18), 0, 0
        psq_st lo2, 0(p20), 0, 0
        psq_st hi2, 0(p28), 0, 0
        psq_st lo3, 0(p30), 0, 0
        psq_st hi3, 0(p38), 0, 0
    }
}
// a.xyz -= b.xyz, a.w untouched, a's zw pair read through a pointer of its own
inline void psSubVec3FromZwPtr(register void* a, register const void* b) {
    register f32 axy, az, bxy, bz;
    register const f32* azp = (const f32*)((char*)a + 8);
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 0(azp), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_sub bxy, axy, bxy
        ps_sub bz, az, bz
        psq_st bxy, 0(a), 0, 0
        stfs bz, 8(a)
    }
}

// dst = v, 16 bytes
template <class V> inline void psCopyVec4Ref(register V* dst, const V& v) {
    register const V* src = &v;
    register f32 lo;
    register f32 hi;
    asm {
        psq_l lo, 0(src), 0, 0
        psq_l hi, 8(src), 0, 0
        psq_st lo, 0(dst), 0, 0
        psq_st hi, 8(dst), 0, 0
    }
}

// Rows 0-2 of m copied to d, row 3 of d = v.x * m[0] + v.y * m[1] + v.z * m[2] + v.w * m[3]
inline void psCopyRows3XformRow(register void* d, register const void* v, register const void* m) {
    register f32 vzw, m3xy, vxy, m0zw, m0xy, m1zw, m1xy, m2zw, m2xy, xy, zw;
    asm {
        psq_l vxy, 0x0(v), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        ps_muls0 xy, m0xy, vxy
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 zw, m0zw, vxy
        psq_l m1zw, 0x18(m), 0, 0
        psq_l vzw, 0x8(v), 0, 0
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw, m1zw, vxy, zw
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy, m1xy, vxy, xy
        psq_l m3xy, 0x30(m), 0, 0
        psq_l vxy, 0x38(m), 0, 0
        ps_madds0 zw, m2zw, vzw, zw
        ps_madds0 xy, m2xy, vzw, xy
        psq_st m0xy, 0x0(d), 0, 0
        ps_madds1 zw, vxy, vzw, zw
        psq_st m0zw, 0x8(d), 0, 0
        ps_madds1 xy, m3xy, vzw, xy
        psq_st m1xy, 0x10(d), 0, 0
        psq_st m1zw, 0x18(d), 0, 0
        psq_st m2xy, 0x20(d), 0, 0
        psq_st m2zw, 0x28(d), 0, 0
        psq_st xy, 0x30(d), 0, 0
        psq_st zw, 0x38(d), 0, 0
    }
}

// The rgb bytes of a GXColor scaled by s (GQR2: u8 pairs), alpha kept
inline void psScaleColourRgb(register void* c, register f32 s) {
    register f32 ba, rg;
    asm {
        psq_l rg, 0(c), 0, 2
        psq_l ba, 2(c), 0, 2
        ps_muls0 rg, rg, s
        ps_muls0 s, ba, s
        psq_st rg, 0(c), 0, 2
        psq_st s, 2(c), 1, 2
    }
}

// All four bytes of a GXColor scaled by s (GQR2: u8 pairs)
inline void psScaleColourRgba(register void* c, register f32 s) {
    register f32 ba, rg;
    asm {
        psq_l rg, 0(c), 0, 2
        psq_l ba, 2(c), 0, 2
        ps_muls0 rg, rg, s
        ps_muls0 s, ba, s
        psq_st rg, 0(c), 0, 2
        psq_st s, 2(c), 0, 2
    }
}

// psScaleColourRgb, s kept
inline void psScaleColourRgbKeep(register void* c, register f32 s) {
    register f32 rg, ba;
    asm {
        psq_l rg, 0(c), 0, 2
        psq_l ba, 2(c), 0, 2
        ps_muls0 rg, rg, s
        ps_muls0 ba, ba, s
        psq_st rg, 0(c), 0, 2
        psq_st ba, 2(c), 1, 2
    }
}

// A plane's distance (dot - w) to the corner of a box (low, high) furthest along its normal
inline f32 psBoxPlaneDistFar(register const void* plane, register const void* box) {
    register f32 nzw, czw, cxy, hzw, hxy, lzw, lxy, pzw, pxy;
    asm {
        psq_l pxy, 0(plane), 0, 0
        psq_l pzw, 8(plane), 0, 0
        psq_l lxy, 0(box), 0, 0
        psq_l lzw, 8(box), 0, 0
        psq_l hxy, 0x10(box), 0, 0
        psq_l hzw, 0x18(box), 0, 0
        ps_sel cxy, pxy, hxy, lxy
        ps_sel czw, pzw, hzw, lzw
        ps_neg nzw, pzw
        ps_mul pxy, cxy, pxy
        ps_sum0 pxy, pxy, pxy, pxy
        ps_madds0 pxy, czw, pzw, pxy
        ps_sum0 pxy, pxy, nzw, nzw
    }
    return pxy;
}

// The same to the nearest corner
inline f32 psBoxPlaneDistNear(register const void* plane, register const void* box) {
    register f32 nzw, czw, cxy, hzw, hxy, lzw, lxy, pzw, pxy;
    asm {
        psq_l pxy, 0(plane), 0, 0
        psq_l pzw, 8(plane), 0, 0
        psq_l lxy, 0(box), 0, 0
        psq_l lzw, 8(box), 0, 0
        psq_l hxy, 0x10(box), 0, 0
        psq_l hzw, 0x18(box), 0, 0
        ps_sel cxy, pxy, lxy, hxy
        ps_sel czw, pzw, lzw, hzw
        ps_neg nzw, pzw
        ps_mul pxy, cxy, pxy
        ps_sum0 pxy, pxy, pxy, pxy
        ps_madds0 pxy, czw, pzw, pxy
        ps_sum0 pxy, pxy, nzw, nzw
    }
    return pxy;
}

// m = the 4x4 identity
inline void psSetIdentity44Z(register void* m) {
    register f32 b, a, one, zero;
    one = 1.0f;
    asm {
        fsubs zero, one, one
        ps_merge00 a, one, one
        ps_merge00 b, one, one
        ps_merge00 one, zero, zero
        ps_merge00 zero, zero, zero
        ps_merge01 one, one, a
        ps_merge01 a, b, zero
        ps_sub zero, one, one
        psq_st a, 0x00(m), 0, 0
        psq_st zero, 0x08(m), 0, 0
        psq_st one, 0x10(m), 0, 0
        psq_st zero, 0x18(m), 0, 0
        psq_st zero, 0x20(m), 0, 0
        psq_st a, 0x28(m), 0, 0
        psq_st zero, 0x30(m), 0, 0
        psq_st one, 0x38(m), 0, 0
    }
}

// q /= |q| over four lanes: reciprocal square root estimate with one Newton step
inline void psNormaliseQuat(register void* q) {
    register f32 sq;
    register f32 half = 0.5f;
    register f32 three = 3.0f;
    register f32 nzw, nxy;
    register f32 t, sum, zw, xy;
    asm {
        psq_l xy, 0(q), 0, 0
        psq_l zw, 8(q), 0, 0
        ps_mul sum, xy, xy
        ps_mul t, zw, zw
        ps_sum0 sum, sum, sum, sum
        ps_sum0 t, t, t, t
        ps_add sum, sum, t
        frsqrte t, sum
        fmuls sq, t, t
        fmuls t, t, half
        fnmsubs sq, sq, sum, three
        fmuls t, sq, t
        fsel sum, t, t, sum
        ps_muls0 nxy, xy, sum
        ps_muls0 nzw, zw, sum
        psq_st nxy, 0(q), 0, 0
        psq_st nzw, 8(q), 0, 0
    }
}

// v.xyz /= |v.xyz|, w kept
inline void psNormaliseVec3(register void* v) {
    register f32 r, sum, z, xy, sq;
    register f32 half = 0.5f;
    register f32 three = 3.0f;
    register f32 s, t;
    asm {
        psq_l xy, 0(v), 0, 0
        lfs z, 8(v)
        ps_mul s, xy, xy
        ps_sum0 s, s, s, s
        fmadds sum, z, z, s
        frsqrte t, sum
        fmuls sq, t, t
        fmuls t, t, half
        fnmsubs sq, sq, sum, three
        fmuls t, sq, t
        fsel t, t, t, sum
        ps_muls0 r, xy, t
        fmuls z, z, t
        psq_st r, 0(v), 0, 0
        stfs z, 8(v)
    }
}

// The blend of two joint poses (rotation + position, 16 bytes each; the result may be pose A itself): position =
// A * (1 - weight) + B * weight, rotation the same, taking the shorter way round when A . B < 0
inline void psBlendPose(register void* rotation, register void* position, register const void* rotationA,
                        register const void* positionA, register const void* rotationB, register const void* positionB,
                        register f32 weight) {
    register f32 inverse = 1.0f - weight;
    register f32 paxy, pazw, pbxy, pbzw, qaxy, qazw, qbxy, qbzw;
    register f32 pxy, pzw, qxy, qzw;
    register f32 dot;
    register f32 pwxy;
    register __vec2x32float__ pixy = inverse;
    register f32 pwzw;
    register __vec2x32float__ pizw = inverse;
    register f32 mxy, mzw, sumxy, sumzw;
    asm {
        psq_l qaxy, 0(rotationA), 0, 0
        psq_l qbxy, 0(rotationB), 0, 0
        psq_l qazw, 8(rotationA), 0, 0
        ps_mul mxy, qaxy, qbxy
        psq_l qbzw, 8(rotationB), 0, 0
        ps_mul mzw, qazw, qbzw
        ps_sum0 sumxy, mxy, mxy, mxy
        ps_sum0 sumzw, mzw, mzw, mzw
        ps_add dot, sumxy, sumzw
        psq_l paxy, 0(positionA), 0, 0
        psq_l pazw, 8(positionA), 0, 0
        psq_l pbxy, 0(positionB), 0, 0
        psq_l pbzw, 8(positionB), 0, 0
        ps_muls0 pwxy, pbxy, weight
        ps_muls0 pwzw, pbzw, weight
        ps_madds0 pxy, paxy, pixy, pwxy
        ps_madds0 pzw, pazw, pizw, pwzw
        psq_st pxy, 0(position), 0, 0
        psq_st pzw, 8(position), 0, 0
    }
    if (dot < 0.0f) {
        inverse = -inverse;
    }
    register f32 qwxy;
    register __vec2x32float__ qixy = inverse;
    register f32 qwzw;
    register __vec2x32float__ qizw = inverse;
    asm {
        ps_muls0 qwxy, qbxy, weight
        ps_muls0 qwzw, qbzw, weight
        ps_madds0 qxy, qaxy, qixy, qwxy
        ps_madds0 qzw, qazw, qizw, qwzw
        psq_st qxy, 0(rotation), 0, 0
        psq_st qzw, 8(rotation), 0, 0
    }
}

// d = a * s + b * w over four lanes from pairs in registers
inline void psLerpPairs(register void* d, register f32 axy, register f32 azw, register f32 bxy, register f32 bzw,
                        register f32 s, register f32 w) {
    register f32 szw, wzw, sxy, wxy;
    register f32 dzw, dxy;
    asm {
        ps_muls0 wxy, bxy, w
        ps_muls0 wzw, bzw, w
        ps_merge00 sxy, s, s
        ps_merge00 szw, s, s
        ps_madds0 dxy, axy, sxy, wxy
        ps_madds0 dzw, azw, szw, wzw
        psq_st dxy, 0(d), 0, 0
        psq_st dzw, 8(d), 0, 0
    }
}

// One float pair loaded
inline f32 psLoadPair(register const void* p) {
    register f32 r;
    asm {
        psq_l r, 0(p), 0, 0
    }
    return r;
}

// A plane's distance (dot - w) to a point given as its two pairs
inline f32 psPlaneDistancePairs(register const void* plane, register f32 pzw, register f32 vxy, register f32 vzw) {
    register f32 nzw, pxy;
    asm {
        psq_l pxy, 0(plane), 0, 0
        ps_mul pxy, vxy, pxy
        ps_neg nzw, pzw
        ps_sum0 pxy, pxy, pxy, pxy
        ps_madds0 pxy, vzw, pzw, pxy
        ps_sum0 pxy, pxy, nzw, nzw
    }
    return pxy;
}

// d = a - b over four lanes
inline void psSubVec4(register void* d, register const void* a, register const void* b) {
    register f32 bzw, bxy, azw, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l azw, 8(a), 0, 0
        psq_l bzw, 8(b), 0, 0
        ps_sub axy, axy, bxy
        ps_sub azw, azw, bzw
        psq_st axy, 0(d), 0, 0
        psq_st azw, 8(d), 0, 0
    }
}
// d = a - b over four lanes (variant)
inline void psSubVec4ReloadB(register void* d, register const void* a, register const void* b) {
    register f32 axy, bxy, rxy, azw, rzw;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_sub rxy, axy, bxy
        psq_st rxy, 0(d), 0, 0
        psq_l azw, 8(a), 0, 0
        psq_l bxy, 8(b), 0, 0
        ps_sub rzw, azw, bxy
        psq_st rzw, 8(d), 0, 0
    }
}

// A float pair loaded into the caller's register variable r
#define PS_LOAD_PAIR_INTO(r, p) asm { psq_l r, 0(p), 0, 0 }

// PS_LOAD_PAIR_INTO through GQR q
#define PS_LOAD_PAIR_Q_INTO(r, p, q) asm { psq_l r, 0(p), 0, q }

// One s16 loaded into the caller's register variable r (GQR5)
#define PS_LOAD_S16_INTO(r, p) asm { psq_lu r, 0(p), 1, 5 }

// d = a + b over four lanes
inline void psAddVec4(register void* d, register const void* a, register const void* b) {
    register f32 bzw, bxy, azw, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l azw, 8(a), 0, 0
        psq_l bzw, 8(b), 0, 0
        ps_add axy, axy, bxy
        ps_add azw, azw, bzw
        psq_st axy, 0(d), 0, 0
        psq_st azw, 8(d), 0, 0
    }
}
// d = a * b per lane
inline void psMulVec4(register void* d, register const void* a, register const void* b) {
    register f32 bzw, bxy, azw, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l azw, 8(a), 0, 0
        psq_l bzw, 8(b), 0, 0
        ps_mul axy, axy, bxy
        ps_mul azw, azw, bzw
        psq_st axy, 0(d), 0, 0
        psq_st azw, 8(d), 0, 0
    }
}

// -v over xyz by value, w from v
template <class V> inline V psNeg3Pairs(const V& v) {
    V t;
    register V* d = &t;
    register const V* p = &v;
    register f32 nzw, zw, nxy, xy;
    asm {
        psq_l xy, 0(p), 0, 0
        ps_neg nxy, xy
        psq_l zw, 8(p), 0, 0
        ps_neg nzw, zw
        psq_st nxy, 0(d), 0, 0
    }
    t.z = nzw;
    t.w = v.w;
    return t;
}

// sqrt(x) as x times its reciprocal square root after one Newton step; 0 for x at or below 1.24726e-37
inline f32 psSqrtNewton(register f32 x) {
    f32 result;
    register f32 t, sq, h;
    register f32 half = 0.5f;
    register f32 three = 3.0f;
    if (x <= 1.24726e-37f) {
        result = 0.0f;
    } else {
        asm {
            frsqrte t, x
            fmuls sq, t, t
            fmuls h, t, half
            fnmsubs sq, sq, x, three
            fmuls t, sq, h
            fsel t, t, t, x
        }
        result = x * t;
    }
    return result;
}

// 1 / sqrt(x) after one Newton step
inline f32 psInverseRootNewton(register f32 x) {
    register f32 three, half;
    register f32 sq, t, h;
    half = 0.5f;
    three = 3.0f;
    asm {
        frsqrte t, x
        fmuls sq, t, t
        fmuls h, t, half
        fnmsubs sq, sq, x, three
        fmuls t, sq, h
    }
    return t;
}

// 1 / sqrt(x) after one Newton step
inline f32 psInverseRootNewtonTFirst(register f32 x) {
    register f32 three, half;
    register f32 t, sq, h;
    half = 0.5f;
    three = 3.0f;
    asm {
        frsqrte t, x
        fmuls sq, t, t
        fmuls h, t, half
        fnmsubs sq, sq, x, three
        fmuls t, sq, h
    }
    return t;
}

// 1 / sqrt(1 - cosine * cosine) (1 / sin of the angle) after one Newton step
inline f32 psInverseRootNewtonFromCosine(f32 cosine) {
    register f32 x = 1.0f - cosine * cosine;
    register f32 three, half;
    register f32 sq, t, h;
    half = 0.5f;
    three = 3.0f;
    asm {
        frsqrte t, x
        fmuls sq, t, t
        fmuls h, t, half
        fnmsubs sq, sq, x, three
        fmuls t, sq, h
    }
    return t >= 0.0f ? t : x;
}

// sqrt(x) after one Newton step, as psSqrtNewton
inline f32 psSqrtNewtonHalfFirst(register f32 x) {
    f32 result;
    register f32 three, half;
    register f32 sq, t, h;
    half = 0.5f;
    three = 3.0f;
    if (x <= 1.24726e-37f) {
        result = 0.0f;
    } else {
        asm {
            frsqrte t, x
            fmuls sq, t, t
            fmuls h, t, half
            fnmsubs sq, sq, x, three
            fmuls t, sq, h
            fsel t, t, t, x
        }
        result = x * t;
    }
    return result;
}

// One nop, a spin-wait's pause
inline void spinNop() {
    asm {
        nop
    }
}

// a.xyz += b.xyz, a.w untouched
template <class V> inline void psAddVec3ToPairsCz(V* a, register const void* b) {
    register f32 sz, sxy, bz, bxy, az, axy;
    register f32* ahi = &a->z;
    register f32* alo = &a->x;
    asm {
        psq_l bxy, 0(b), 0, 0
        psq_l bz, 8(b), 0, 0
        psq_l axy, 0(alo), 0, 0
        psq_l az, 0(ahi), 0, 0
        ps_add sz, az, bz
        ps_add sxy, axy, bxy
        psq_st sxy, 0(alo), 0, 0
    }
    a->z = sz;
}

// psDotRows3Store with v.z read by C
template <class V> inline void psDotRows3StoreCz(register void* d, register const void* m, V* v) {
    register const f32* vlo = &v->x;
    register f32 vz, z0, z1, z2, vxy, p0, m0, m1, m2;
    vz = v->z;
    asm {
        psq_l vxy, 0(vlo), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        psq_l m2, 32(m), 0, 0
        ps_mul p0, vxy, m0
        ps_mul m1, vxy, m1
        ps_mul m2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 p0, p0, p0, p0
        ps_sum0 m1, m1, m1, m1
        lfs z1, 24(m)
        ps_sum0 m2, m2, m2, m2
        lfs z2, 40(m)
        fmadds p0, vz, z0, p0
        fmadds m1, vz, z1, m1
        fmadds m2, vz, z2, m2
    }
    ((f32*)d)[0] = p0;
    ((f32*)d)[1] = m1;
    ((f32*)d)[2] = m2;
}

// Rows 0 and 1 of m turned about z by angle: row 0 = row 0 * c + row 1 * s, row 1 = row 1 * c - row 0 * s
inline void psMatrixRotateZ(register void* m, f32 angle) {
    register f32 a, sine;
    register f32 cosine, bxy, bzw, azw, p1, s1, p3, s2, p2, axy, zero, q, r;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    zero = 0.0f;
    asm {
        psq_l axy, 0x0(m), 0, 0
        psq_l bxy, 0x10(m), 0, 0
        ps_merge00 s1, sine, sine
        psq_l azw, 0x8(m), 0, 0
        ps_merge00 s2, sine, sine
        ps_muls0 p1, axy, cosine
        psq_l bzw, 0x18(m), 0, 0
        ps_muls0 p2, bxy, cosine
        ps_muls0 axy, axy, sine
        stfs zero, 0xc(m)
        ps_muls0 p3, azw, cosine
        stfs zero, 0x1c(m)
        ps_sub p2, p2, axy
        ps_madds0 s1, bxy, s1, p1
        ps_madds0 s2, bzw, s2, p3
        ps_muls0 q, bzw, cosine
        psq_st p2, 0x10(m), 0, 0
        ps_muls0 r, azw, sine
        psq_st s1, 0x0(m), 0, 0
        ps_sub r, q, r
        stfs s2, 0x8(m)
        stfs r, 0x18(m)
    }
}

// p[0..2] = p[1..3], p[3] = *n on four vectors
inline void psShiftVec4Rows(register void* p, register const void* n) {
    register f32 xy4, zw4, xy3, zw3, xy2, zw2, xy1, zw1;
    asm {
        psq_l xy1, 0x10(p), 0, 0
        psq_l zw1, 0x18(p), 0, 0
        psq_l xy2, 0x20(p), 0, 0
        psq_l zw2, 0x28(p), 0, 0
        psq_l xy3, 0x30(p), 0, 0
        psq_l zw3, 0x38(p), 0, 0
        psq_l xy4, 0x0(n), 0, 0
        psq_l zw4, 0x8(n), 0, 0
        psq_st xy1, 0x0(p), 0, 0
        psq_st zw1, 0x8(p), 0, 0
        psq_st xy2, 0x10(p), 0, 0
        psq_st zw2, 0x18(p), 0, 0
        psq_st xy3, 0x20(p), 0, 0
        psq_st zw3, 0x28(p), 0, 0
        psq_st xy4, 0x30(p), 0, 0
        psq_st zw4, 0x38(p), 0, 0
    }
}

// Two texels of the height field's normal map from the heights' slopes: dx = right - left, dz = above - below,
// the normal (dx, -s, dz) normalised, scaled, biased and stored as two u8 (GQR2) at a and b
inline void psNormalTexelPair(register const f32* left, register const f32* right, register const f32* above,
                              register const f32* below, register __vec2x32float__ ss, register __vec2x32float__ down,
                              register __vec2x32float__ scale, register __vec2x32float__ bias, register u8* a,
                              register u8* b) {
    register __vec2x32float__ t5, t4, t3, t2, t1, t0;
    asm {
        psq_l t0, 0(left), 0, 0
        psq_l t1, 0(right), 0, 0
        psq_l t2, 0(above), 0, 0
        ps_sub t0, t1, t0
        psq_l t1, 0(below), 0, 0
        ps_sub t1, t2, t1
        ps_madd t2, t0, t0, ss
        ps_merge00 t3, t0, down
        ps_merge00 t5, down, t1
        ps_madd t2, t1, t1, t2
        ps_merge11 t4, t0, down
        ps_merge11 t1, down, t1
        ps_rsqrte t0, t2
        ps_muls0 t2, t3, t0
        ps_muls0 t5, t5, t0
        ps_muls1 t3, t4, t0
        ps_muls1 t0, t1, t0
        ps_mul t1, t2, t5
        ps_mul t0, t3, t0
        ps_madd t1, t1, scale, bias
        ps_madd t0, t0, scale, bias
        psq_st t1, 0(a), 0, 2
        psq_st t0, 0(b), 0, 2
    }
}

// psNormalTexelPair for the pairs at the pointers
inline void psNormalTexelPairs(register const f32* left, register const f32* right, register const f32* above,
                               register const f32* below, register __vec2x32float__ ss, register __vec2x32float__ down,
                               register __vec2x32float__ scale, register __vec2x32float__ bias, register u8* a,
                               register u8* b, register u8* c, register u8* d) {
    register __vec2x32float__ t5, t4, t3, t2, t1, t0;
    asm {
        psq_l t0, 0(left), 0, 0
        psq_l t1, 0(right), 0, 0
        psq_l t2, 0(above), 0, 0
        ps_sub t0, t1, t0
        psq_l t1, 0(below), 0, 0
        ps_sub t1, t2, t1
        ps_madd t2, t0, t0, ss
        ps_merge00 t3, t0, down
        ps_merge00 t5, down, t1
        ps_madd t2, t1, t1, t2
        ps_merge11 t4, t0, down
        ps_merge11 t1, down, t1
        ps_rsqrte t0, t2
        ps_muls0 t2, t3, t0
        ps_muls0 t5, t5, t0
        ps_muls1 t3, t4, t0
        ps_muls1 t0, t1, t0
        ps_mul t1, t2, t5
        ps_mul t0, t3, t0
        ps_madd t1, t1, scale, bias
        ps_madd t0, t0, scale, bias
        psq_st t1, 0(a), 0, 2
        psq_st t0, 0(b), 0, 2
        psq_l t0, 0x8(left), 0, 0
        psq_l t1, 0x8(right), 0, 0
        psq_l t2, 0x8(above), 0, 0
        ps_sub t0, t1, t0
        psq_l t1, 0x8(below), 0, 0
        ps_sub t1, t2, t1
        ps_madd t2, t0, t0, ss
        ps_merge00 t3, t0, down
        ps_merge00 t5, down, t1
        ps_madd t2, t1, t1, t2
        ps_merge11 t4, t0, down
        ps_merge11 t1, down, t1
        ps_rsqrte t0, t2
        ps_muls0 t2, t3, t0
        ps_muls0 t5, t5, t0
        ps_muls1 t3, t4, t0
        ps_muls1 t0, t1, t0
        ps_mul t1, t2, t5
        ps_mul t0, t3, t0
        ps_madd t1, t1, scale, bias
        ps_madd t0, t0, scale, bias
        psq_st t1, 0(c), 0, 2
        psq_st t0, 0(d), 0, 2
    }
}

// The pair (a, b) of two __vec2x32float__
inline __vec2x32float__ psPair00(register __vec2x32float__ a, register __vec2x32float__ b) {
    register __vec2x32float__ d;
    asm { ps_merge00 d, a, b }
    return d;
}

// d.xyz = a.xyz + b.xyz, d.w untouched, z stored from C
inline void psAddVec3StoreZ(register void* d, register const void* a, register const void* b) {
    register f32 bz, bxy, az, axy;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add axy, axy, bxy
        ps_add az, az, bz
        psq_st axy, 0(d), 0, 0
    }
    ((f32*)d)[2] = az;
}

// psDotRows3 with the rows 16 bytes into m (a frame's rotation after its translation)
inline void psDotRows3At16Store(register void* d, register const void* m, register const void* v) {
    register f32 vz, z0, z1, z2, vxy, m0, m1, m2;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 16(m), 0, 0
        psq_l m1, 32(m), 0, 0
        psq_l m2, 48(m), 0, 0
        ps_mul m0, vxy, m0
        ps_mul m1, vxy, m1
        lfs vz, 8(v)
        ps_mul m2, vxy, m2
        lfs z0, 24(m)
        ps_sum0 m0, m0, m0, m0
        ps_sum0 m1, m1, m1, m1
        lfs z1, 40(m)
        ps_sum0 m2, m2, m2, m2
        lfs z2, 56(m)
        fmadds m0, vz, z0, m0
        fmadds m1, vz, z1, m1
        fmadds m2, vz, z2, m2
    }
    ((f32*)d)[0] = m0;
    ((f32*)d)[1] = m1;
    ((f32*)d)[2] = m2;
}

// Rows a / b (m, m + 0x10) turned by angle: a = a c + b s, b = b c - a s, w 0
inline void psTurnRowsPairsHigh(register void* m, f32 angle) {
    register f32 sine;
    register f32 cosine, axy, azw, bzw, bxy, p, d, s1, q, s0, sz;
    register f32 zero;
    sine = sin(angle);
    cosine = cos(angle);
    zero = 0.0f;
    asm {
        psq_l axy, 0x0(m), 0, 0
        psq_l azw, 0x8(m), 0, 0
        ps_merge00 s1, sine, sine
        psq_l bxy, 0x10(m), 0, 0
        ps_merge00 s0, sine, sine
        ps_muls0 p, axy, cosine
        psq_l bzw, 0x18(m), 0, 0
        ps_muls0 q, azw, cosine
        ps_muls0 d, bxy, cosine
        ps_madds0 bxy, bxy, s1, p
        ps_madds0 p, bzw, s0, q
        ps_muls0 s1, axy, sine
        psq_st bxy, 0x0(m), 0, 0
        ps_muls0 q, bzw, cosine
        ps_muls0 s0, azw, sine
        stfs p, 0x8(m)
        ps_sub s1, d, s1
        stfs zero, 0xc(m)
        ps_sub sz, q, s0
        psq_st s1, 0x10(m), 0, 0
        stfs sz, 0x18(m)
        stfs zero, 0x1c(m)
    }
}

// psTurnRowsPairsHigh for the z turn (rows 0 / 1)
inline void psTurnRowsPairsHighZ(register void* m, f32 angle) {
    register f32 sine;
    register f32 cosine, bzw, axy, azw, bxy, p, rz, d, q, s0, s1, sxy, u, t0;
    register f32 zero;
    sine = sin(angle);
    cosine = cos(angle);
    zero = 0.0f;
    asm {
        psq_l axy, 0x0(m), 0, 0
        psq_l azw, 0x8(m), 0, 0
        ps_merge00 s1, sine, sine
        psq_l bxy, 0x10(m), 0, 0
        ps_merge00 s0, sine, sine
        ps_muls0 p, axy, cosine
        psq_l bzw, 0x18(m), 0, 0
        ps_muls0 q, azw, cosine
        ps_muls0 d, bxy, cosine
        ps_madds0 bxy, bxy, s1, p
        ps_madds0 rz, bzw, s0, q
        ps_muls0 s1, axy, sine
        psq_st bxy, 0x0(m), 0, 0
        ps_muls0 u, bzw, cosine
        ps_muls0 t0, azw, sine
        stfs rz, 0x8(m)
        ps_sub sxy, d, s1
        stfs zero, 0xc(m)
        ps_sub t0, u, t0
        psq_st sxy, 0x10(m), 0, 0
        stfs t0, 0x18(m)
        stfs zero, 0x1c(m)
    }
}

// psTurnRowsPairsHighZ by the caller's sine and cosine
inline void psTurnRowsPairsHighZSinCos(register void* m, register f32 sine, register f32 cosine) {
    register f32 bzw, axy, azw, bxy, p, rz, d, q, s0, s1, sxy, u, t0;
    register f32 zero;
    zero = 0.0f;
    asm {
        psq_l axy, 0x0(m), 0, 0
        psq_l azw, 0x8(m), 0, 0
        ps_merge00 s1, sine, sine
        psq_l bxy, 0x10(m), 0, 0
        ps_merge00 s0, sine, sine
        ps_muls0 p, axy, cosine
        psq_l bzw, 0x18(m), 0, 0
        ps_muls0 q, azw, cosine
        ps_muls0 d, bxy, cosine
        ps_madds0 bxy, bxy, s1, p
        ps_madds0 rz, bzw, s0, q
        ps_muls0 s1, axy, sine
        psq_st bxy, 0x0(m), 0, 0
        ps_muls0 u, bzw, cosine
        ps_muls0 t0, azw, sine
        stfs rz, 0x8(m)
        ps_sub sxy, d, s1
        stfs zero, 0xc(m)
        ps_sub t0, u, t0
        psq_st sxy, 0x10(m), 0, 0
        stfs t0, 0x18(m)
        stfs zero, 0x1c(m)
    }
}

// a.xyz -= b.xyz, a.w untouched, z stored from C
inline void psSubVec3FromCz(register void* a, register const void* b) {
    register f32 axy, az, bxy, bz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_sub bxy, axy, bxy
        ps_sub bz, az, bz
        psq_st bxy, 0(a), 0, 0
    }
    reinterpret_cast<f32*>(a)[2] = bz;
}

// Native pairs (__vec2x32float__) held in registers between the helpers below

// a + b, both lanes
inline __vec2x32float__ psAddPairs(register __vec2x32float__ a, register __vec2x32float__ b) {
    register __vec2x32float__ r;
    asm {
        ps_add r, a, b
    }
    return r;
}

// a - b, both lanes
inline __vec2x32float__ psSubPairs(register __vec2x32float__ a, register __vec2x32float__ b) {
    register __vec2x32float__ r;
    asm {
        ps_sub r, a, b
    }
    return r;
}

// -a, both lanes
inline __vec2x32float__ psNegPair(register __vec2x32float__ a) {
    register __vec2x32float__ r;
    asm {
        ps_neg r, a
    }
    return r;
}

// (a.0, b.0) of two float pairs held in f32
inline f32 psMerge00Pairs(register f32 a, register f32 b) {
    register f32 r;
    asm {
        ps_merge00 r, a, b
    }
    return r;
}

// (a.1, b.0)
inline __vec2x32float__ psMerge10Pairs(register __vec2x32float__ a, register __vec2x32float__ b) {
    register __vec2x32float__ r;
    asm {
        ps_merge10 r, a, b
    }
    return r;
}

// a * b.1, both lanes
inline __vec2x32float__ psMuls1Pair(register __vec2x32float__ a, register f32 b) {
    register __vec2x32float__ r;
    asm {
        ps_muls1 r, a, b
    }
    return r;
}

// a * b.0 + c, both lanes, of float pairs held in f32
inline f32 psMadds0Pair(register f32 a, register f32 b, register f32 c) {
    register f32 r;
    asm {
        ps_madds0 r, a, b, c
    }
    return r;
}

// a * b.0 + c, both lanes, on native pairs
inline __vec2x32float__ psMadds0Pair(register __vec2x32float__ a, register f32 b, register __vec2x32float__ c) {
    register __vec2x32float__ r;
    asm {
        ps_madds0 r, a, b, c
    }
    return r;
}

// a * b.0 + c, both lanes, b a native pair
inline __vec2x32float__ psMadds0Pair(register __vec2x32float__ a, register __vec2x32float__ b,
                                     register __vec2x32float__ c) {
    register __vec2x32float__ r;
    asm {
        ps_madds0 r, a, b, c
    }
    return r;
}

// Lane 0 of a native pair as a float
inline f32 psPairLane0(register __vec2x32float__ v) {
    register f32 r;
    asm {
        fmr r, v
    }
    return r;
}

// The dot product of the pairs (xy, zw) and (vxy, vzw) in lane 0
inline f32 psDot4Pairs(register __vec2x32float__ xy, register __vec2x32float__ zw, register __vec2x32float__ vxy,
                       register __vec2x32float__ vzw) {
    register f32 b, a;
    asm {
        ps_mul a, xy, vxy
        ps_mul b, zw, vzw
        ps_sum0 a, a, a, a
        ps_sum0 b, b, b, b
        ps_add a, a, b
    }
    return a;
}

// Two s16 at p as floats (GQR5: the terrain particle's 1/16 units)
inline __vec2x32float__ psLoadPairQ5(register const void* p) {
    register __vec2x32float__ r;
    asm {
        psq_l r, 0(p), 0, 5
    }
    return r;
}

// One s8 at p as a float (GQR7: the terrain particle's 1/16 lean)
inline f32 psLoadOneQ7(register const void* p) {
    register f32 r;
    asm {
        psq_l r, 0(p), 1, 7
    }
    return r;
}

// Lane 0 of v stored as one byte (GQR2) at dst, the rest of the word untouched
inline void psStoreOneQ2(register volatile void* dst, register f32 v) {
    asm {
        psq_st v, 0(dst), 1, 2
    }
}

// The xy dot product of two pairs held in registers
inline f32 psDotXyPairs(register f32 a, register f32 b) {
    register f32 r, t;
    asm {
        ps_mul t, a, b
        ps_sum0 r, t, t, t
    }
    return r;
}

// s in both lanes of a native pair
inline __vec2x32float__ psSplatPairMerged(register f32 s) {
    register __vec2x32float__ zw, xy;
    asm {
        ps_merge00 zw, s, s
        ps_merge00 xy, s, s
        ps_merge00 xy, xy, zw
    }
    return xy;
}

// A native pair loaded from offset 0
inline __vec2x32float__ psLoadPairVec(register const void* p) {
    register __vec2x32float__ r;
    asm {
        psq_l r, 0(p), 0, 0
    }
    return r;
}

// A native pair stored at offset 0
inline void psStorePairVec(register void* p, register __vec2x32float__ v) {
    asm {
        psq_st v, 0(p), 0, 0
    }
}

// a.rgba *= b.rgba (GQR2 in, GQR7 out)
inline void psModulateColourQ7Late(register void* a, register const void* b) {
    register f32 ar, ab, br, bb;
    register const u8* bc;
    register u8* ac;
    register u8* aba;
    register const u8* bba;
    ac = (u8*)a;
    asm { psq_l ar, 0(ac), 0, 2 }
    aba = ac + 2;
    asm { psq_l ab, 0(aba), 0, 2 }
    bc = (const u8*)b;
    asm { psq_l br, 0(bc), 0, 2 }
    bba = bc + 2;
    asm {
        psq_l bb, 0(bba), 0, 2
        ps_mul br, ar, br
        ps_mul bb, ab, bb
        psq_st br, 0(ac), 0, 7
        psq_st bb, 0(aba), 0, 7
    }
}

// d.xyz = a.xyz + b.xyz, d.w untouched
inline void psAddVec3(register void* d, register const void* a, register const void* b) {
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 8(a), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_add rxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_add rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
}

// d = d * (one - weight) + s * weight on four lanes
inline void psBlend4Inverse(register void* d, register const void* s, const f32& weight, register f32 one) {
    register f32 inv, d0, d1, a, w, x, y;
    w = weight;
    asm {
        psq_l x, 0(s), 0, 0
        fsubs inv, one, w
        psq_l y, 8(s), 0, 0
        ps_muls0 a, x, w
        psq_l d0, 0(d), 0, 0
        ps_muls0 x, y, w
        psq_l d1, 8(d), 0, 0
        ps_merge00 w, inv, inv
        ps_merge00 y, inv, inv
        ps_madds0 w, d0, w, a
        ps_madds0 y, d1, y, x
        psq_st w, 0(d), 0, 0
        psq_st y, 8(d), 0, 0
    }
}

// d.xyz = lo + (hi - lo) * t
inline void psLerp3XyFirst(register void* d, register const void* lo, register const void* hi, register f32 t) {
    register f32 lxy, lzw, hxy, txy, rxy, hzw, tzw, rzw;
    asm {
        psq_l lxy, 0(lo), 0, 0
        ps_merge00 txy, t, t
        psq_l hxy, 0(hi), 0, 0
        ps_merge00 tzw, t, t
        psq_l lzw, 8(lo), 0, 0
        psq_l hzw, 8(hi), 0, 0
        ps_sub hxy, hxy, lxy
        ps_sub hzw, hzw, lzw
        ps_madds0 rxy, hxy, txy, lxy
        ps_madds0 rzw, hzw, tzw, lzw
        psq_st rxy, 0(d), 0, 0
        stfs rzw, 8(d)
    }
}

// d = a x b for 4 x 4 matrices
inline void psMulMtx44F27(register void* d, register const void* a, register const void* b) {
    register f32 f25_, f26_, f28_, f29_, f30_, f31_, f13_, f12_, f11_, f10_, f9_, f8_, f7_, f6_, f5_, f4_, f3_, f2_, f1_, f0_;
    asm {
        psq_l f7_, 0(a), 0, 0
        psq_l f3_, 0(b), 0, 0
        psq_l f5_, 8(b), 0, 0
        psq_l f27, 16(a), 0, 0
        ps_muls0 f2_, f3_, f7_
        psq_l f26_, 32(a), 0, 0
        ps_muls0 f4_, f5_, f7_
        psq_l f25_, 48(a), 0, 0
        ps_muls0 f10_, f3_, f27
        psq_l f29_, 16(b), 0, 0
        psq_l f28_, 24(b), 0, 0
        ps_muls0 f12_, f3_, f26_
        ps_muls0 f31_, f3_, f25_
        psq_l f0_, 8(a), 0, 0
        ps_muls0 f11_, f5_, f27
        psq_l f1_, 32(b), 0, 0
        ps_madds1 f8_, f29_, f7_, f2_
        ps_madds1 f9_, f28_, f7_, f4_
        ps_muls0 f13_, f5_, f26_
        psq_l f3_, 40(b), 0, 0
        ps_muls0 f30_, f5_, f25_
        psq_l f5_, 24(a), 0, 0
        ps_madds1 f10_, f29_, f27, f10_
        ps_madds1 f11_, f28_, f27, f11_
        ps_madds1 f12_, f29_, f26_, f12_
        psq_l f6_, 40(a), 0, 0
        ps_madds1 f13_, f28_, f26_, f13_
        psq_l f7_, 56(a), 0, 0
        ps_madds1 f31_, f29_, f25_, f31_
        ps_madds1 f30_, f28_, f25_, f30_
        ps_madds0 f8_, f1_, f0_, f8_
        psq_l f2_, 48(b), 0, 0
        ps_madds0 f9_, f3_, f0_, f9_
        psq_l f4_, 56(b), 0, 0
        ps_madds0 f10_, f1_, f5_, f10_
        ps_madds0 f11_, f3_, f5_, f11_
        ps_madds0 f12_, f1_, f6_, f12_
        ps_madds0 f31_, f1_, f7_, f31_
        ps_madds1 f1_, f2_, f0_, f8_
        ps_madds1 f0_, f4_, f0_, f9_
        ps_madds0 f13_, f3_, f6_, f13_
        ps_madds0 f30_, f3_, f7_, f30_
        psq_st f1_, 0(d), 0, 0
        ps_madds1 f3_, f2_, f5_, f10_
        ps_madds1 f1_, f2_, f6_, f12_
        psq_st f0_, 8(d), 0, 0
        ps_madds1 f0_, f2_, f7_, f31_
        ps_madds1 f5_, f4_, f5_, f11_
        psq_st f3_, 16(d), 0, 0
        ps_madds1 f6_, f4_, f6_, f13_
        ps_madds1 f2_, f4_, f7_, f30_
        psq_st f1_, 32(d), 0, 0
        psq_st f5_, 24(d), 0, 0
        psq_st f6_, 40(d), 0, 0
        psq_st f0_, 48(d), 0, 0
        psq_st f2_, 56(d), 0, 0
    }
}

// psRotateX with every access through the pointer of its pair
inline void psRotateXPairs(register f32* m, register f32 sine, register f32 cosine) {
    register f32* yxyp = m + 4;
    register f32* yzwp = m + 6;
    register f32* zxyp = m + 8;
    register f32* zzwp = m + 10;
    register f32 yzw, zxy, zzw, a, s0, b, s1, d, yxy;
    register f32 zero = 0.0f;
    asm {
        psq_l yxy, 0(yxyp), 0, 0
        psq_l yzw, 0(yzwp), 0, 0
        ps_merge00 s1, sine, sine
        psq_l zxy, 0(zxyp), 0, 0
        ps_merge00 s0, sine, sine
        ps_muls0 a, yxy, cosine
        psq_l zzw, 0(zzwp), 0, 0
        ps_muls0 b, yzw, cosine
        ps_muls0 d, zxy, cosine
        ps_madds0 b, zzw, s1, b
        stfs zero, 4(yzwp)
        ps_muls0 yxy, yxy, sine
        ps_madds0 s0, zxy, s0, a
        stfs zero, 4(zzwp)
        ps_sub s1, d, yxy
        stfs b, 0(yzwp)
        ps_muls0 d, zzw, cosine
        ps_muls0 yxy, yzw, sine
        psq_st s0, 0(yxyp), 0, 0
        psq_st s1, 0(zxyp), 0, 0
        ps_sub yxy, d, yxy
        stfs yxy, 0(zzwp)
    }
}

// count weight vectors summed over four rows (d[i] = the rows weighted by w[i]'s lanes)
inline void psSumRowsWeighted(register void* d, register const void* r, register const void* w, u32 count) {
    register f32 wzw, wxy;
    register f32 ezw, exy, czw, cxy, bzw, bxy, azw, axy;
    register f32 zw3, zw2, xy2, zw0, xy0;
    asm {
        psq_l axy, 0(r), 0, 0
        psq_l azw, 8(r), 0, 0
        psq_l bxy, 0x10(r), 0, 0
        psq_l bzw, 0x18(r), 0, 0
        psq_l cxy, 0x20(r), 0, 0
        psq_l czw, 0x28(r), 0, 0
        psq_l exy, 0x30(r), 0, 0
        psq_l ezw, 0x38(r), 0, 0
    }
    for (; count != 0; count--) {
        asm {
            psq_l wzw, 8(w), 0, 0
            psq_l wxy, 0(w), 0, 0
            ps_muls1 xy0, axy, wzw
            ps_muls1 zw0, azw, wzw
            ps_madds0 xy0, bxy, wzw, xy0
            ps_madds0 zw0, bzw, wzw, zw0
            ps_madds1 xy2, cxy, wxy, xy0
            ps_madds1 zw2, czw, wxy, zw0
            ps_madds0 xy2, exy, wxy, xy2
            ps_madds0 zw3, ezw, wxy, zw2
            psq_st xy2, 0(d), 0, 0
            psq_st zw3, 8(d), 0, 0
        }
        d = (u8*)d + 0x10;
        w = (const u8*)w + 0x10;
    }
}

// The rgb bytes of a colour times its alpha (GQR2 in, GQR7 out)
inline void psPremultiplyColourQ7Late(register void* c) {
    register f32 rg, ba;
    register u8* cc;
    register u8* cba;
    cc = (u8*)c;
    asm { psq_l rg, 0(cc), 0, 2 }
    cba = cc + 2;
    asm {
        psq_l ba, 0(cba), 0, 2
        ps_muls1 rg, rg, ba
        ps_muls1 ba, ba, ba
        psq_st rg, 0(cc), 0, 7
        psq_st ba, 0(cba), 1, 7
    }
}

// psDotRows3Store (variant)
inline void psDotRows3StoreSteps(register void* d, register const void* m, register const void* v) {
    register f32 s2, z2, p1, m2, vz, s0, z1, z0, m1, m0, vxy;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        psq_l m2, 32(m), 0, 0
        ps_mul m0, vxy, m0
        ps_mul p1, vxy, m1
        lfs vz, 8(v)
        ps_mul m2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 s0, m0, m0, m0
        ps_sum0 p1, p1, p1, p1
        ps_sum0 s2, m2, m2, m2
        lfs z1, 24(m)
        lfs z2, 40(m)
        fmadds s0, vz, z0, s0
        fmadds z1, vz, z1, p1
        fmadds z0, vz, z2, s2
    }
    ((f32*)d)[0] = s0;
    ((f32*)d)[1] = z1;
    ((f32*)d)[2] = z0;
}

// a.xyz += b.xyz, a.w untouched, a's z pair through a pointer of its own
inline void psAddVec3ToZPair(register void* a, register const void* b) {
    register f32 axy, az, bxy, bz;
    register f32* azp = (f32*)a + 2;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 0(azp), 0, 0
        psq_l bxy, 0(b), 0, 0
        psq_l bz, 8(b), 0, 0
        ps_add bxy, axy, bxy
        ps_add bz, az, bz
        psq_st bxy, 0(a), 0, 0
        stfs bz, 0(azp)
    }
}

// One s16 to one float (GQR5), advancing the caller's pointer
inline f32 psLoadS16Advance(const s16** src) {
    register const s16* p = *src;
    register f32 v;
    asm {
        psq_lu v, 0(p), 1, 5
    }
    *src = p + 1;
    return v;
}

// a - b by value over xyz, w from a, a's z pair read through a pointer of its own
template <class V> inline V psSub3AzPtr(const V& a, const V& b) {
    V t;
    register V* d = &t;
    register const V* pa = &a;
    register const V* pb = &b;
    register const f32* paz = &a.z;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(pa), 0, 0
        psq_l bxy, 0(pb), 0, 0
        psq_l az, 0(paz), 0, 0
        psq_l bz, 8(pb), 0, 0
        ps_sub rxy, axy, bxy
        ps_sub rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
    t.w = a.w;
    return t;
}

// psAddVec3 with a's z pair through a pointer of its own
inline void psAddVec3AzPtr(register void* d, register const void* a, register const void* b) {
    register const f32* az8 = (const f32*)a + 2;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 0(az8), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_add rxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_add rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
}

// d.xyz = a.xyz - b.xyz, d.w untouched, a's z pair through a pointer of its own
inline void psSubVec3AzPtr(register void* d, register const void* a, register const void* b) {
    register const f32* az8 = (const f32*)a + 2;
    register f32 axy, az, bxy, bz, rxy, rz;
    asm {
        psq_l axy, 0(a), 0, 0
        psq_l az, 0(az8), 0, 0
        psq_l bxy, 0(b), 0, 0
        ps_sub rxy, axy, bxy
        psq_l bz, 8(b), 0, 0
        ps_sub rz, az, bz
        psq_st rxy, 0(d), 0, 0
        stfs rz, 8(d)
    }
}

// psXformDir with v's z pair through a pointer of its own
template <class V> inline void psXformDirAzPtr(register V* d, register const V* v, register const void* m) {
    register const f32* vz8 = &v->z;
    register f32 vxy, vzw, m0xy, m1xy, m2xy, m0zw, m1zw, m2zw, xy0, xy, xy1, z, zw1, zw0;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l vzw, 0(vz8), 0, 0
        psq_l m0xy, 0x0(m), 0, 0
        psq_l m1xy, 0x10(m), 0, 0
        ps_muls0 xy0, m0xy, vxy
        psq_l m2xy, 0x20(m), 0, 0
        ps_madds1 xy1, m1xy, vxy, xy0
        ps_madds0 xy, m2xy, vzw, xy1
        psq_st xy, 0(d), 0, 0
        psq_l m0zw, 0x8(m), 0, 0
        psq_l m1zw, 0x18(m), 0, 0
        ps_muls0 zw0, m0zw, vxy
        psq_l m2zw, 0x28(m), 0, 0
        ps_madds1 zw1, m1zw, vxy, zw0
        ps_madds0 z, m2zw, vzw, zw1
        stfs z, 8(d)
    }
    d->w = v->w;
}

// d = (x, y, z, w) by member
template <class V> inline void psSetVec4Members(V* d, f32 x, f32 y, f32 z, f32 w) {
    d->x = x;
    d->y = y;
    d->z = z;
    d->w = w;
}

// The three columns of rows (w the caller's value), z column first
template <class V> inline void psColumnsOfRows3(V* cz, V* cy, V* cx, const V* rows, f32 w) {
    psSetVec4Members(cz, rows[0].z, rows[1].z, rows[2].z, w);
    psSetVec4Members(cy, rows[0].y, rows[1].y, rows[2].y, w);
    psSetVec4Members(cx, rows[0].x, rows[1].x, rows[2].x, w);
}

// d[0..2] = a, b, c
template <class V> inline void psCopyVec4Three(V* d, const V* a, const V* b, const V* c) {
    psCopyVec4(&d[0], a);
    psCopyVec4(&d[1], b);
    psCopyVec4(&d[2], c);
}

// d.xyz = rows^T * v
template <class V> inline void psColumnsDotRows3(register V* d, const V* rows, register const V* v) {
    register f32 z, y, x, z2, z1, z0, p2, p1, p0, w = 0.0f, vz, s0, s1, s2, vxy, m0, m1, m2;
    V cx, cy, cz;
    psColumnsOfRows3(&cz, &cy, &cx, rows, w);
    V columns[3];
    psCopyVec4Three(columns, &cx, &cy, &cz);
    register const V* m = columns;
    asm {
        psq_l vxy, 0(v), 0, 0
        psq_l m0, 0(m), 0, 0
        psq_l m1, 16(m), 0, 0
        ps_mul p0, vxy, m0
        psq_l m2, 32(m), 0, 0
        ps_mul p1, vxy, m1
        lfs vz, 8(v)
        ps_mul p2, vxy, m2
        lfs z0, 8(m)
        ps_sum0 s0, p0, p0, p0
        lfs z1, 24(m)
        ps_sum0 s1, p1, p1, p1
        lfs z2, 40(m)
        ps_sum0 s2, p2, p2, p2
        fmadds x, vz, z0, s0
        fmadds y, vz, z1, s1
        fmadds z, vz, z2, s2
        stfs x, 0(d)
        stfs y, 4(d)
        stfs z, 8(d)
    }
}

// d = s through the frame *frame: turned by the rows when mRotationSet, then moved by mTranslation
template <class F> inline void psPointToFrameWorld(register void* d, register const void* s, F* const* frame) {
    register f32 z0, z1, z2, vxy, vz, m0, m1, m2;
    ((f32*)d)[0] = ((const f32*)s)[0];
    ((f32*)d)[1] = ((const f32*)s)[1];
    vz = ((const f32*)s)[2];
    ((f32*)d)[2] = vz;
    ((f32*)d)[3] = ((const f32*)s)[3];
    if (*frame) {
        if ((*frame)->mRotationSet) {
            register const void* m = (*frame)->mRow;
            asm {
                psq_l vxy, 0(d), 0, 0
                psq_l m0, 0(m), 0, 0
                psq_l m1, 16(m), 0, 0
                psq_l m2, 32(m), 0, 0
                ps_mul m0, vxy, m0
                ps_mul m1, vxy, m1
                ps_mul m2, vxy, m2
                lfs z0, 8(m)
                ps_sum0 m0, m0, m0, m0
                ps_sum0 m1, m1, m1, m1
                lfs z1, 24(m)
                ps_sum0 m2, m2, m2, m2
                lfs z2, 40(m)
                fmadds m0, vz, z0, m0
                fmadds m1, vz, z1, m1
                fmadds m2, vz, z2, m2
            }
            ((f32*)d)[0] = m0;
            ((f32*)d)[1] = m1;
            ((f32*)d)[2] = m2;
        }
        psAddVec3(d, d, &(*frame)->mTranslation);
    }
}

#endif
