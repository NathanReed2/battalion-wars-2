// Utility functions: the segment / ray / box tests that the utility exports forward to, the empty and tiny functions,
// small helpers, the base of two worker classes and the per-thread value table.
#include "physx/NxUserAllocator.h"
#include "physx/NxThread.h"
#include "physx/NxMat33.h"
#include "physx/NxRay.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/px_libc.h"
#include "physx/sPxTlsEntry.h"
#include "physx/DebugRenderable.h"
#include "physx/SceneMembers.h"

// one component of a vector, read through an inline
static inline f32 xOf(const NxVec3& v) { return v.x; }
static inline f32 yOf(const NxVec3& v) { return v.y; }
static inline f32 zOf(const NxVec3& v) { return v.z; }

extern "C" double __fabs(double); // MSL fabs

static const u32 kSignBit = 1u << 31; // sign bit of a float
extern "C" void PxTlsRegisterThread(); // this unit
extern "C" void PxTlsUnregisterThread(); // this unit

extern "C" void setFPUPrecision24() {}
extern "C" void setFPUPrecision53() {}
extern "C" void setFPUPrecision64() {}
extern "C" void setFPURoundingChop() {}
extern "C" void setFPURoundingUp() {}
extern "C" void setFPURoundingDown() {}
extern "C" void setFPURoundingNear() {}
extern "C" void setFPUExceptions() {}

// float -> int, truncating toward zero, on the bits of *p (sign, 8 bit exponent, 24 bit mantissa); ICE's IceFPU forms (this and the two below)
extern "C" int intChop(f32* p)
{
    s32 a = *(s32*)p;
    s32 sign = a >> 31;
    s32 mantissa = (a & ((1 << 23) - 1)) | (1 << 23);
    s32 exponent = ((a & 0x7FFFFFFF) >> 23) - 127;
    s32 r = ((u32)mantissa << 8) >> (31 - exponent);
    return ((r ^ sign) - sign) & ~(exponent >> 31);
}

// float -> int, rounding down, on the bits of *p
extern "C" int intFloor(f32* p)
{
    s32 a = *(s32*)p;
    s32 sign = a >> 31;
    a &= 0x7FFFFFFF;
    s32 exponent = (a >> 23) - 127;
    s32 expsign = ~(exponent >> 31);
    s32 imask = (1 << (31 - exponent)) - 1;
    s32 mantissa = a & ((1 << 23) - 1);
    s32 r = ((u32)(mantissa | (1 << 23)) << 8) >> (31 - exponent);
    r = ((r & expsign) ^ sign) + ((!((mantissa << 8) & imask) & (expsign ^ ((a - 1) >> 31))) & sign);
    return r;
}

// float -> int, rounding up: the same on the negated value, negated
extern "C" int intCeil(f32* p)
{
    s32 a = *(s32*)p ^ kSignBit;
    s32 sign = a >> 31;
    a &= 0x7FFFFFFF;
    s32 exponent = (a >> 23) - 127;
    s32 expsign = ~(exponent >> 31);
    s32 imask = (1 << (31 - exponent)) - 1;
    s32 mantissa = a & ((1 << 23) - 1);
    s32 r = ((u32)(mantissa | (1 << 23)) << 8) >> (31 - exponent);
    r = ((r & expsign) ^ sign) + ((!((mantissa << 8) & imask) & (expsign ^ ((a - 1) >> 31))) & sign);
    return -r;
}

#define IR(x) (*(u32*)&(x)) // a float's bits (sign test, zero test)

// Region code of a point against a box: bit 0 / 1 above / below on x, 2 / 3 on y, 5 / 4 on z
static inline u32 regionCode(const NxVec3* p, const NxVec3* boxMin, const NxVec3* boxMax)
{
    u32 code = 0;
    if (p->x > boxMax->x) {
        code |= 1;
    } else if (p->x < boxMin->x) {
        code |= 2;
    }
    if (p->y > boxMax->y) {
        code |= 4;
    } else if (p->y < boxMin->y) {
        code |= 8;
    }
    if (p->z > boxMax->z) {
        code |= 0x20;
    } else if (p->z < boxMin->z) {
        code |= 0x10;
    }
    return code;
}

// Segment start -> end against the box boxMin .. boxMax: true with the point of contact in *contact
// each clip the segment's span, then the bound's offset, both coordinates
// written into *contact and tested from it
extern "C" bool PxSegmentBoxContact(const NxVec3* start, const NxVec3* end, const NxVec3* boxMin, const NxVec3* boxMax, NxVec3* contact)
{
    u32 code0 = regionCode(start, boxMin, boxMax);
    if (code0 == 0) {
        f32 z, y, x;
        x = start->x;
        y = start->y;
        z = start->z;
        contact->x = x;
        contact->y = y;
        contact->z = z;
        return true;
    }
    u32 code1 = regionCode(end, boxMin, boxMax);
    if (code1 == 0) {
        f32 z, y, x;
        x = end->x;
        y = end->y;
        z = end->z;
        contact->x = x;
        contact->y = y;
        contact->z = z;
        return true;
    }
    if (code0 & code1) {
        return false;
    }
    if (code0 & 3) {
        if (code0 & 1) {
            contact->x = boxMax->x;
        } else {
            contact->x = boxMin->x;
        }
        f32 d1 = end->x - start->x;
        f32 d2 = contact->x - start->x;
        contact->y = start->y + d2 * (end->y - start->y) / d1;
        contact->z = start->z + d2 * (end->z - start->z) / d1;
        if (contact->y <= boxMax->y && contact->y >= boxMin->y && contact->z <= boxMax->z && contact->z >= boxMin->z) {
            return true;
        }
    }
    if (code0 & 0xC) {
        if (code0 & 4) {
            contact->y = boxMax->y;
        } else {
            contact->y = boxMin->y;
        }
        f32 d1 = end->y - start->y;
        f32 d2 = contact->y - start->y;
        contact->x = start->x + d2 * (end->x - start->x) / d1;
        contact->z = start->z + d2 * (end->z - start->z) / d1;
        if (contact->x <= boxMax->x && contact->x >= boxMin->x && contact->z <= boxMax->z && contact->z >= boxMin->z) {
            return true;
        }
    }
    if (code0 & 0x30) {
        if (code0 & 0x20) {
            contact->z = boxMax->z;
        } else {
            contact->z = boxMin->z;
        }
        f32 d1 = end->z - start->z;
        f32 d2 = contact->z - start->z;
        contact->x = start->x + d2 * (end->x - start->x) / d1;
        contact->y = start->y + d2 * (end->y - start->y) / d1;
        if (contact->x <= boxMax->x && contact->x >= boxMin->x && contact->y <= boxMax->y && contact->y >= boxMin->y) {
            return true;
        }
    }
    return false;
}

// ICE's Point operators by value (SegmentOBB's setup)
static inline NxVec3 obbHalf(const NxVec3& v)
{
    return NxVec3(0.5f * v.x, 0.5f * v.y, 0.5f * v.z);
}

// NxMath::abs (::fabsf)
static inline double nxFabsD(double x) { return __fabs(x); }
static inline f32 nxFabsF(f32 x) { return (f32)nxFabsD((double)x); }
static inline f32 nxAbs(f32 a) { return nxFabsF(a); }

// ICE's Point operator| and operator^ (by value)

// Segment start -> end against an oriented box (centre, half sizes, rotation whose columns are the axes): separating axes, true when none separates
// Eberly's segment / box test.
extern "C" bool PxSegmentObbOverlap(NxVec3* start, NxVec3* end, NxVec3* boxCentre, NxVec3* halfSize, NxMat33* axes)
{
    f32 eAbs[3], tAbs[3], crossAbs[3], rhs;
    NxVec3 e = obbHalf(nxVecMinus(*end, *start));
    NxVec3 mid = obbHalf(nxVecPlus(*end, *start));
    NxVec3 T = nxVecMinus(mid, *boxCentre);
    NxVec3 ax0, ax1, ax2;
    ax0.x = axes->m[0][0];
    ax0.y = axes->m[1][0];
    ax0.z = axes->m[2][0];
    ax1.x = axes->m[0][1];
    ax1.y = axes->m[1][1];
    ax1.z = axes->m[2][1];
    ax2.x = axes->m[0][2];
    ax2.y = axes->m[1][2];
    ax2.z = axes->m[2][2];

    eAbs[0] = nxAbs(nxDot(e, ax0));
    tAbs[0] = nxAbs(nxDot(T, ax0));
    rhs = halfSize->x + eAbs[0];
    if (tAbs[0] > rhs) {
        return false;
    }
    eAbs[1] = nxAbs(nxDot(e, ax1));
    tAbs[1] = nxAbs(nxDot(T, ax1));
    rhs = halfSize->y + eAbs[1];
    if (tAbs[1] > rhs) {
        return false;
    }
    eAbs[2] = nxAbs(nxDot(e, ax2));
    tAbs[2] = nxAbs(nxDot(T, ax2));
    rhs = halfSize->z + eAbs[2];
    if (tAbs[2] > rhs) {
        return false;
    }

    NxVec3 cross = nxCross(e, T);
    crossAbs[0] = nxAbs(nxDot(cross, ax0));
    rhs = halfSize->y * eAbs[2] + halfSize->z * eAbs[1];
    if (crossAbs[0] > rhs) {
        return false;
    }
    crossAbs[1] = nxAbs(nxDot(cross, ax1));
    rhs = halfSize->x * eAbs[2] + halfSize->z * eAbs[0];
    if (crossAbs[1] > rhs) {
        return false;
    }
    crossAbs[2] = nxAbs(nxDot(cross, ax2));
    rhs = halfSize->x * eAbs[1] + halfSize->y * eAbs[0];
    return !(crossAbs[2] > rhs);
}

// Ray (origin, then direction) against an oriented box: separating axes, true when none separates
// As PxSegmentObbOverlap.
extern "C" bool PxRayObbOverlap(NxRay* line, NxVec3* boxCentre, NxVec3* halfSize, NxMat33* axes)
{
    f32 dDot[3], dAbs[3], tDot[3], tAbs[3], crossAbs[3];
    NxVec3 T = nxVecMinus(line->origin, *boxCentre);
    NxVec3 ax0, ax1, ax2;
    ax0.x = axes->m[0][0];
    ax0.y = axes->m[1][0];
    ax0.z = axes->m[2][0];
    ax1.x = axes->m[0][1];
    ax1.y = axes->m[1][1];
    ax1.z = axes->m[2][1];
    ax2.x = axes->m[0][2];
    ax2.y = axes->m[1][2];
    ax2.z = axes->m[2][2];

    dDot[0] = nxDot(line->direction, ax0);
    dAbs[0] = nxAbs(dDot[0]);
    tDot[0] = nxDot(T, ax0);
    tAbs[0] = nxAbs(tDot[0]);
    if (tAbs[0] > halfSize->x && tDot[0] * dDot[0] >= 0.0f) {
        return false;
    }
    dDot[1] = nxDot(line->direction, ax1);
    dAbs[1] = nxAbs(dDot[1]);
    tDot[1] = nxDot(T, ax1);
    tAbs[1] = nxAbs(tDot[1]);
    if (tAbs[1] > halfSize->y && tDot[1] * dDot[1] >= 0.0f) {
        return false;
    }
    dDot[2] = nxDot(line->direction, ax2);
    dAbs[2] = nxAbs(dDot[2]);
    tDot[2] = nxDot(T, ax2);
    tAbs[2] = nxAbs(tDot[2]);
    if (tAbs[2] > halfSize->z && tDot[2] * dDot[2] >= 0.0f) {
        return false;
    }

    NxVec3 cross = nxCross(line->direction, T);
    crossAbs[0] = nxAbs(nxDot(cross, ax0));
    f32 rhs = halfSize->y * dAbs[2] + halfSize->z * dAbs[1];
    if (crossAbs[0] > rhs) {
        return false;
    }
    crossAbs[1] = nxAbs(nxDot(cross, ax1));
    rhs = halfSize->x * dAbs[2] + halfSize->z * dAbs[0];
    if (crossAbs[1] > rhs) {
        return false;
    }
    crossAbs[2] = nxAbs(nxDot(cross, ax2));
    rhs = halfSize->x * dAbs[1] + halfSize->y * dAbs[0];
    return !(crossAbs[2] > rhs);
}

// Segment start -> end against the box boxMin .. boxMax: separating axes, true when none separates
// The three cross terms through one local f, as Eberly's segment / box test
extern "C" bool segmentAABBIntersect(const NxVec3* start, const NxVec3* end, const NxVec3* boxMin, const NxVec3* boxMax)
{
    NxVec3 ext, T, d, dAbs;

    d.x = end->x - start->x;
    ext.x = boxMax->x - boxMin->x;
    T.x = (end->x + start->x) - (boxMax->x + boxMin->x);
    dAbs.x = nxAbs(d.x);
    if (nxAbs(T.x) > ext.x + dAbs.x) {
        return false;
    }
    d.y = end->y - start->y;
    ext.y = boxMax->y - boxMin->y;
    T.y = (end->y + start->y) - (boxMax->y + boxMin->y);
    dAbs.y = nxAbs(d.y);
    if (nxAbs(T.y) > ext.y + dAbs.y) {
        return false;
    }
    d.z = end->z - start->z;
    ext.z = boxMax->z - boxMin->z;
    T.z = (end->z + start->z) - (boxMax->z + boxMin->z);
    dAbs.z = nxAbs(d.z);
    if (nxAbs(T.z) > ext.z + dAbs.z) {
        return false;
    }
    f32 f;
    f = d.y * T.z - d.z * T.y;
    if (nxAbs(f) > ext.y * dAbs.z + ext.z * dAbs.y) {
        return false;
    }
    f = d.z * T.x - d.x * T.z;
    if (nxAbs(f) > ext.x * dAbs.z + ext.z * dAbs.x) {
        return false;
    }
    f = d.x * T.y - d.y * T.x;
    if (nxAbs(f) > ext.x * dAbs.y + ext.y * dAbs.x) {
        return false;
    }
    return true;
}

// Ray from `start` along `heading` against the box boxMin .. boxMax by candidate planes: true with the entry point in `entry`
extern "C" bool PxRayAabbEntry(const f32* boxMin, const f32* boxMax, const f32* start, const f32* heading, f32* entry)
{
    bool inside = true;
    f32 maxT[3];
    maxT[0] = maxT[1] = maxT[2] = -1.0f;
    for (NxU32 i = 0; i < 3; i++) {
        f32 lo = boxMin[(int)i];
        f32 s = start[(int)i];
        if (s < lo) {
            entry[(int)i] = lo;
            inside = false;
            if (IR(heading[i])) {
                maxT[(int)i] = (lo - s) / heading[i];
            }
        } else if (s > boxMax[(int)i]) {
            entry[(int)i] = boxMax[(int)i];
            inside = false;
            if (IR(heading[i])) {
                maxT[(int)i] = (boxMax[(int)i] - s) / heading[i];
            }
        }
    }
    if (inside) {
        f32 z, y, x;
        x = start[0];
        y = start[1];
        z = start[2];
        entry[0] = x;
        entry[1] = y;
        entry[2] = z;
        return true;
    }
    u32 plane = 0;
    if (maxT[1] > maxT[plane]) {
        plane = 1;
    }
    if (maxT[2] > maxT[plane]) {
        plane = 2;
    }
    if (IR(maxT[plane]) & kSignBit) {
        return false;
    }
    for (NxU32 i = 0; i < 3; i++) {
        if (i != plane) {
            f32 s = start[(int)i];
            entry[(int)i] = s + heading[(int)i] * maxT[plane];  // read back below as entry[i]
            f32 boxMinI = boxMin[(int)i];
            if (entry[i] < boxMinI - 1e-5f || entry[i] > 1e-5f + boxMax[(int)i]) {
                return false;
            }
        }
    }
    return true;
}

// As PxRayAabbEntry, but 0 when the start is inside; returns the entry plane + 1 (0 = none) and the distance in *dist
extern "C" u32 PxRayAabbEntryPlane(const f32* boxMin, const f32* boxMax, const f32* start, const f32* heading, f32* entry, f32* dist)
{
    bool inside = true;
    f32 maxT[3];
    maxT[0] = maxT[1] = maxT[2] = -1.0f;
    for (NxU32 i = 0; i < 3; i++) {
        f32 lo = boxMin[(int)i];
        f32 s = start[(int)i];
        if (s < lo) {
            entry[(int)i] = lo;
            inside = false;
            if (IR(heading[i])) {
                maxT[(int)i] = (lo - s) / heading[i];
            }
        } else if (s > boxMax[(int)i]) {
            entry[(int)i] = boxMax[(int)i];
            inside = false;
            if (IR(heading[i])) {
                maxT[(int)i] = (boxMax[(int)i] - s) / heading[i];
            }
        }
    }
    if (inside) {
        return 0;
    }
    u32 plane = 0;
    if (maxT[1] > maxT[plane]) {
        plane = 1;
    }
    if (maxT[2] > maxT[plane]) {
        plane = 2;
    }
    if (IR(maxT[plane]) & kSignBit) {
        return 0;
    }
    for (NxU32 i = 0; i < 3; i++) {
        if (i != plane) {
            f32 s = start[(int)i];
            entry[(int)i] = s + heading[(int)i] * maxT[plane];  // read back below as entry[i]
            f32 boxMinI = boxMin[(int)i];
            if (entry[i] < boxMinI - 1e-5f || entry[i] > 1e-5f + boxMax[(int)i]) {
                return 0;
            }
        }
    }
    *dist = maxT[plane];
    return plane + 1;
}

// Ray (start, heading) through the slabs of the box boxMin .. boxMax: entry and exit distances in *tNear / *tFar,
// returns the entry face (axis, +3 when the direction is negative) or -1 for a miss, or for a hit with no slab entered.
extern "C" int PxRaySlabRange(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* tNear, f32* tFar)
{
    f32 origin;
    int face = -1;
    *tNear = NX_MIN_REAL;
    *tFar = 3.402823466e+38f;
    for (int i = 0; i < 3; i++) {
        if (heading[i] > -1.1920929e-7f && heading[i] < 1.1920929e-7f) {
            f32 boxMinI = boxMin[i];
            if (start[i] < boxMinI || start[i] > boxMax[i]) {
                return -1;
            }
        } else {
            f32 lo;
            f32 hi;
            f32 inverse = 1.0f / heading[i];
            origin = start[i];
            lo = boxMin[i];
            hi = boxMax[i];
            f32 t0 = inverse * (lo - origin);
            f32 t1 = inverse * (hi - origin);
            int axis = i;
            if (t0 > t1) {
                f32 swap = t0;
                t0 = t1;
                t1 = swap;
                axis = i + 3;
            }
            if (t0 > *tNear) {
                *tNear = t0;
                face = axis;
            }
            if (t1 < *tFar) {
                *tFar = t1;
            }
            if (*tNear > *tFar || *tFar < 1.1920929e-7f) {
                return -1;
            }
        }
    }
    if (*tNear > *tFar || *tFar < 1.1920929e-7f) {
        return -1;
    }
    return face;
}

NxMutex::NxMutex() {}

NxMutex::~NxMutex() {}

extern "C" bool lock__7NxMutexFv() { return true; }
extern "C" bool trylock__7NxMutexFv(u32) { return true; }
extern "C" bool unlock__7NxMutexFv(u32) { return true; }
extern "C" void __ct__6NxSyncFv(u8*) {}

NxSync::~NxSync()
{
}

extern "C" void reset__6NxSyncFv(u8*) {}
extern "C" void set__6NxSyncFv(u8*) {}
extern "C" bool wait__6NxSyncFUi(u8*, int) { return true; }

NxThread::NxThread()
{
}

NxThread::~NxThread()
{
}

extern "C" void start__8NxThreadFv() {}
extern "C" void signalQuit__8NxThreadFv(NxThread*) {}
extern "C" bool waitForQuit__8NxThreadFv(NxThread*) { return true; }
extern "C" bool quitIsSignalled__8NxThreadFv(NxThread*) { return true; }
extern "C" void quit__8NxThreadFv(NxThread*) {}

void NxThread::execute()
{
}

int NxThread::setAffinityMask()
{
    return 0;
}

// The per-thread table (sPxTlsEntry.h): entries for the threads that registered, 8 values each
sPxTlsEntry gPxTlsEntries[64];
u8 sPxTlsSlotsUsed[8]; // value n handed out
u32 sPxTlsEntryCount;   // entries in use
u8 sPxTlsReady;    // set up

extern "C" void PxTlsInit()
{
    if (sPxTlsReady == 0) {
        for (int i = 0; i < 8; i++) {
            sPxTlsSlotsUsed[i] = 0;
        }
        PxTlsRegisterThread();
        sPxTlsReady = 1;
    }
}

extern "C" void PxTlsShutdown()
{
    if (sPxTlsReady != 0) {
        PxTlsUnregisterThread();
        sPxTlsReady = 0;
    }
}

// Adds the calling thread's entry; the count raised after the entry is filled
extern "C" void PxTlsRegisterThread()
{
    OSThread* thread = OSGetCurrentThread();
    sPxTlsEntry* entry = &gPxTlsEntries[sPxTlsEntryCount];
    entry->mpThread = thread;
    for (int i = 0; i < 8; i++) {
        entry->mValues[i] = 0;
    }
    sPxTlsEntryCount++;
}

// Removes the calling thread's entry: the last entry takes its place
extern "C" void PxTlsUnregisterThread()
{
    OSThread* thread = OSGetCurrentThread();
    for (u32 i = 0; i < sPxTlsEntryCount; i++) {
        if (gPxTlsEntries[i].mpThread == thread) {
            sPxTlsEntryCount--;
            gPxTlsEntries[i] = gPxTlsEntries[sPxTlsEntryCount];
            break;
        }
    }
}

// Hands out the lowest free value number (0-7, -1 when all are taken) and clears it in every entry
extern "C" int PxTlsAllocSlot()
{
    OSGetCurrentThread();
    for (int n = 0; n < 8; n++) {
        if (sPxTlsSlotsUsed[n] == 0) {
            sPxTlsSlotsUsed[n] = 1;
            for (u32 i = 0; i < sPxTlsEntryCount; i++) {
                gPxTlsEntries[i].mValues[n] = 0;
            }
            return n;
        }
    }
    return -1;
}

// Gives value n back: cleared in every entry
extern "C" bool PxTlsFreeSlot(int n)
{
    if (sPxTlsSlotsUsed[n] != 0) {
        for (u32 i = 0; i < sPxTlsEntryCount; i++) {
            gPxTlsEntries[i].mValues[n] = 0;
        }
        sPxTlsSlotsUsed[n] = 0;
        return true;
    }
    return false;
}

// Value n of the calling thread's entry (0 without one)
extern "C" int PxTlsGetValue(int n)
{
    OSThread* thread = OSGetCurrentThread();
    for (u32 i = 0; i < sPxTlsEntryCount; i++) {
        if (gPxTlsEntries[i].mpThread == thread) {
            return gPxTlsEntries[i].mValues[n];
        }
    }
    return 0;
}

// Sets value n of the calling thread's entry
extern "C" bool PxTlsSetValue(int n, int value)
{
    OSThread* thread = OSGetCurrentThread();
    for (u32 i = 0; i < sPxTlsEntryCount; i++) {
        if (gPxTlsEntries[i].mpThread == thread) {
            gPxTlsEntries[i].mValues[n] = value;
            return true;
        }
    }
    return false;
}
