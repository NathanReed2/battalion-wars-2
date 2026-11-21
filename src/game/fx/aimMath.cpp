// Aiming helpers (turning a rotation toward a pitch or a yaw, angle wrapping), the first-fit block allocator
// (cBlockAllocator) and the recursive walks of the node trees.
#include "game/aim_math.h"
#include "game/cBlockAllocator.h"
#include "game/tree_walks.h"
#include "game/sQuaternion.h"
#include "game/sNodeTagQuery.h"
#include "game/sVector4.h"
#include "game/sFreelistSlot.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/skinning_calls.h"
#include "game/cGameFile.h"
#include "game/sprite_calls.h"
#include "game/cAnimatedModel.h"
#include "game/sVector2.h"
#include "game/msl_math_calls.h"
#include "game/fxMath.h"

static const f32 PI = 3.1415927f;
static const f32 TWO_PI = 6.2831855f;

// The rotation about the axis (ax, ay, az), which has length 1, from the sine and cosine of half its angle.
static inline void setAxisRotation(sQuaternion* q, f32 ax, f32 ay, f32 az, f32 s, f32 c) {
    q->w = c;
    q->x = s * ax;
    q->y = s * ay;
    q->z = s * az;
}

// q's forward axis (its rotation's third column).
static inline sVector4 quatForwardAxis(const sQuaternion* q) {
    f32 xz, wy, xx, yy, yz, ww, zz, wx;
    xz = q->x * q->z;
    yy = q->y * q->y;
    zz = q->z * q->z;
    ww = q->w * q->w;
    xx = q->x * q->x;
    yz = q->y * q->z;
    wx = q->w * q->x;
    wy = q->w * q->y;
    xz += xz;
    wy += wy;
    yz += yz;
    wx += wx;
    return sVector4(xz + wy, yz - wx, ww - xx - yy + zz, 0.0f);
}

// Turns q about the x axis toward the pitch `target`, by at most maxStep; returns the new pitch of its forward axis.
f32 turnPitchToward(sQuaternion* q, f32 target, f32 maxStep) {
    sVector4 forward = quatForwardAxis(q);
    sVector2 flat(forward.x, forward.z);
    f32 length = squareRoot(flat.x * flat.x + flat.y * flat.y);
    f32 pitch = (f32)atan2(-forward.y, length);
    f32 delta = target - pitch;
    if (delta) {
        bool positive = delta > 0.0f;
        if (delta < -PI) {
            delta = TWO_PI + delta;
            positive = !positive;
        }
        if (delta > PI) {
            delta -= TWO_PI;
            positive = !positive;
        }
        if (__fabsf(delta) < maxStep) {
            maxStep = __fabsf(delta);
        }
        f32 half;
        sQuaternion turn;
        if (positive) {
            half = maxStep / 2.0f;
            f32 s = (f32)sin(half);
            f32 c = (f32)cos(half);
            setAxisRotation(&turn, 1.0f, 0.0f, 0.0f, s, c);
            pitch += maxStep;
        } else {
            half = -maxStep / 2.0f;
            f32 s = (f32)sin(half);
            f32 c = (f32)cos(half);
            setAxisRotation(&turn, 1.0f, 0.0f, 0.0f, s, c);
            pitch -= maxStep;
        }
        if (pitch > TWO_PI) {
            pitch -= TWO_PI;
        }
        if (pitch < -TWO_PI) {
            pitch += TWO_PI;
        }
        *q = quaternionMultiply(turn, *q);
    }
    return pitch;
}

// Scales xyz to length 1 (to 0 when shorter than 1e-6); w is kept.
static inline void normalize(sVector4& v) {
    f32 length = fastSqrt(vecLengthSq(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// Turns q about the y axis toward the yaw `target`, by at most maxStep, without leaving [minAngle, maxAngle] the long way
// round; returns the new yaw of its forward axis (0 .. 2 pi).
f32 turnYawToward(sQuaternion* q, f32 target, f32 minAngle, f32 maxAngle, f32 maxStep) {
    f32 ww, yy, xx, wy, xz, zz;
    xx = q->x * q->x;
    xz = q->x * q->z;
    ww = q->w * q->w;
    wy = q->w * q->y;
    yy = q->y * q->y;
    zz = q->z * q->z;
    xz += xz;
    wy += wy;
    sVector4 forward(xz + wy, 0.0f, ww - xx - yy + zz, 0.0f);
    normalize(forward);
    f32 fz = forward.z;
    f32 yaw = (f32)atan2(forward.x, fz);
    f32 delta = target - yaw;
    f32 distance = __fabsf(delta);
    if (delta) {
        u32 positive = delta > 0.0f;
        if (distance > PI) {
            positive = !positive;
        }
        if (maxAngle - minAngle < 6.265732f) {
            f32 toTarget = wrapAngle(delta);
            f32 toMin = wrapAngle(minAngle - yaw);
            f32 toMax = wrapAngle(maxAngle - yaw);
            if (!(toTarget < toMin && toTarget > toMax) && !(toTarget > toMin && toTarget < toMax)) {
                if (positive == 1) {
                    if (toTarget > toMin || toTarget > toMax) {
                        positive = 0;
                    }
                } else if (toTarget < toMin || toTarget < toMax) {
                    positive = 1;
                }
            }
        }
        if (distance < maxStep) {
            maxStep = distance;
        }
        sQuaternion turn;
        if (positive) {
            f32 half = maxStep / 2.0f;
            f32 s = (f32)sin(half);
            f32 c = (f32)cos(half);
            setAxisRotation(&turn, 0.0f, 1.0f, 0.0f, s, c);
            yaw += maxStep;
        } else {
            f32 half = -maxStep / 2.0f;
            f32 s = (f32)sin(half);
            f32 c = (f32)cos(half);
            setAxisRotation(&turn, 0.0f, 1.0f, 0.0f, s, c);
            yaw -= maxStep;
        }
        *q = quaternionMultiply(turn, *q);
    }
    return wrapAngle(yaw);
}

f32 wrapAngle(f32 angle) {
    while (angle >= TWO_PI) {
        angle -= TWO_PI;
    }
    while (angle < 0.0f) {
        angle += TWO_PI;
    }
    return angle;
}

f32 wrapAngleSigned(f32 angle) {
    angle = wrapAngle(angle);
    return PI - angle >= 0.0f ? angle : angle - TWO_PI;
}

// ---- cBlockAllocator ----

bool cBlockAllocator::init(u32 blockCount, u32 start, u32 end, int heap, const char* name) {
    mUsed = 0;
    cFreelist* blocks = (cFreelist*)findFreeSlot();
    if (blocks) {
        blocks = freelistCreate(blocks, sizeof(sAllocBlock), blockCount, heap, name, 10);
    }
    mpBlocks = blocks;
    return setRange(start, end);
}

bool cBlockAllocator::setRange(u32 start, u32 end) {
    if (mpBlocks && !mpHead) {
        mpHead = (sAllocBlock*)freelistTake(mpBlocks, 0);
        if (mpHead) {
            mpHead->mpNext = 0;
            mpHead->mAddress = start;
            mpHead->mSize = end - start;
            mpHead->mFlags = 0;
            return true;
        }
        freelistDestroy(mpBlocks, 1);
    }
    return false;
}

void cBlockAllocator::destroy() {
    freelistRelease(mpBlocks, mpHead);
    if (mpBlocks) {
        freelistDestroy(mpBlocks, 1);
        mpBlocks = 0;
    }
    mpHead = 0;
    mUsed = 0;
}

u32 cBlockAllocator::allocate(u32 size) {
    for (sAllocBlock* block = mpHead; block; block = block->mpNext) {
        if (!(block->mFlags & 1) && block->mSize >= size) {
            if (block->mSize >= size) {                 // the fit is tested twice: a block of exactly size is split too
                sAllocBlock* rest = (sAllocBlock*)freelistTake(mpBlocks, 0);
                if (rest) {
                    rest->mpNext = block->mpNext;
                    block->mpNext = rest;
                    rest->mAddress = block->mAddress + size;
                    rest->mSize = block->mSize - size;
                    block->mSize = size;
                    rest->mFlags = 0;
                }
            }
            block->mFlags |= 1;
            mUsed += block->mSize;
            return block->mAddress;
        }
    }
    return -1;
}

void cBlockAllocator::freeAll() {
    sAllocBlock* block = mpHead;
    block->mFlags &= ~1;
    sAllocBlock* next;
    while (block && (next = block->mpNext) != 0) {
        block->mSize += next->mSize;
        block->mpNext = next->mpNext;
        freelistRelease(mpBlocks, next);
    }
    mUsed = 0;
}

u32 cBlockAllocator::getUsed() const {
    return mUsed;
}

// ---- walks of the node trees ----

extern "C" void treeWalk(sTreeNode* node, void (*callback)(sTreeNode*, sTreeNode*, void*), sTreeNode* parent, void* query) {
    for (sTreeNode* current = node; current; current = current->mpNext) {
        callback(current, parent, query);
        if (current->mpChild) {
            treeWalk(current->mpChild, callback, current, query);
        }
    }
}

extern "C" int treeWalkUntilNonZero(sTreeNode* node, int (*callback)(sTreeNode*, sTreeNode*, void*), sTreeNode* parent, void* query) {
    for (sTreeNode* current = node; current; current = current->mpNext) {
        if (callback(current, parent, query)) {
            return 1;
        }
        if (current->mpChild && treeWalkUntilNonZero(current->mpChild, callback, current, query)) {
            return 1;
        }
    }
    return 0;
}

extern "C" void modelNodeTreeWalk(cModelNode* node, void (*callback)(cModelNode*, cModelNode*, sNodeTagQuery*), cModelNode* parent, sNodeTagQuery* query) {
    for (cModelNode* current = node; current; current = current->mpNext) {
        callback(current, parent, query);
        if (current->mpChild) {
            modelNodeTreeWalk(current->mpChild, callback, current, query);
        }
    }
}

// constructed by the static initialiser
sVector2 kVector2Zero(0.0f, 0.0f);
