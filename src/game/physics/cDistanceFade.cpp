// The draw hook, the angle wrap and the distance fade
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sPhysDrawHook;

extern "C" void physCallDrawHook(f32* matrix, f32 radius, const u8* colour) {
    typedef void (*Draw)(f32*, f32, const u8*);
    Draw draw = (Draw)sPhysDrawHook;
    if (!draw) {
        return;
    }
    if (colour) {
        draw(matrix, radius, colour);
    } else {
        draw(matrix, radius, gProbeColour);
    }
}

// wraps an angle into [-pi, pi]
extern "C" f32 angleWrapPi(f32 angle) {
    if (angle > 3.14159274f) {
        angle -= 6.28318548f;
    }
    if (angle < -3.14159274f) {
        angle += 6.28318548f;
    }
    return angle;
}

extern "C" void fadeParamsSetDefault(sVector4* v) {
    v->x = 15.0f;
    v->y = 60.0f;
    v->z = 0.4f;
    v->w = 40.0f;
}

// constructor of the fade object (cDistanceFade.h)
cDistanceFade::cDistanceFade() {
    mFadeCoefficients[0] = 0.0f;
    mFadeCoefficients[1] = 0.0f;
    mFadeCoefficients[2] = 0.0f;
    mFadeCoefficients[3] = 0.0f;
    mFadeCoefficients[4] = 0.0f;
    mFadeCoefficients[5] = 0.0f;
    sVector4 params;
    fadeParamsSetDefault(&params);
    fadeSetDistances(mFadeCoefficients, &params.x, 1.0f, 0.0f, 120.0f);
}

// destructor of the embedded 0x18-byte object of cDestroyableObject (cDistanceFade.h)
cDistanceFade::~cDistanceFade() {
}

extern "C" void fadeSetDistances(f32* fade, const f32* params, f32 a, f32 b, f32 c) {
    f32 span;
    f32 zero;
    f32 behind;
    f32 far;
    f32 difference;
    f32 base;
    f32 near;
    f32 start;
    f32 clamped;
    f32 end;
    f32 inverse;
    f32 offset;
    f32 under;
    near = params[1];
    if (a > params[2]) {
        f32 extra = params[3] * (a - params[2]);
        near += extra;
    }
    base = params[0];
    near += b;
    behind = c - base;
    far = b + behind;
    difference = far - near;
    start = (difference >= 0.0f) ? near : far;
    zero = 0.0f;
    under = start - zero;
    clamped = (under >= 0.0f) ? start : zero;
    end = clamped + base;
    span = clamped - end;
    inverse = 1.0f / span;
    offset = -end * inverse;
    fade[1] = 0.0f;
    fade[0] = 2.0f * a;
    fade[3] = 1.0f;
    fade[4] = 0.0f;
    fade[2] = 255.0f * inverse;
    fade[5] = 255.0f * offset;
}

extern "C" int fadeComputeAlpha(const f32* fade, const f32* position, u8* alpha) {
    f32 distance = psFadeDistance(fade, position, gCurrentView->mDepthPlane);
    if (distance <= 0.0f) {
        return 0;
    }
    if (distance < 255.0f) {
        psStoreU8(alpha, distance);
    } else {
        *alpha = 255;
    }
    return 1;
}
