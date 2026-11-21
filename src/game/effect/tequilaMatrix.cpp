// The unit is the effect engine's matrix code: products, a colour
// blend and the quantisation registers it uses, and the identity matrix.
#include "game/fastcast.h"
#include "game/gNoObject.h"
#include "game/cGroundProbe.h"
#include "game/cEngineParticleInterface.h"
#include "game/sVector4.h"
#include "revolution/OS.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"
#include "game/kuju_ps.h"
#include "game/fxMath.h"

extern "C" {

void tequilaAxesMultiply(sTequilaAxes* out, const sTequilaAxes* a, const sTequilaAxes* b) {
    psMulAxes3x4(out, a, b);
}

// the rows' three products each, then the three zero w's
void tequilaAxesFromAngles(sTequilaAxes* out, f32 a, f32 b, f32 c) {
    f32 cosA = mathCosine(a);
    f32 sinA = mathSine(a);
    f32 cosC = mathCosine(c);
    f32 sinC = mathSine(c);
    f32 cosB = mathCosine(b);
    f32 sinB = mathSine(b);
    out->m[0][0] = cosA * cosC + sinB * (sinC * sinA);
    out->m[0][1] = cosA * sinC - cosC * (sinA * sinB);
    out->m[0][2] = -sinA * cosB;
    out->m[1][0] = -sinC * cosB;
    out->m[1][1] = cosC * cosB;
    out->m[1][2] = -sinB;
    out->m[2][0] = sinA * cosC - sinB * (sinC * cosA);
    out->m[2][1] = sinA * sinC + sinB * (cosC * cosA);
    out->m[2][2] = cosA * cosB;
    out->m[0][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[2][3] = 0.0f;
}

// the rotation by angle about the unit axis (table sine / cosine)
void tequilaAxesFromAxisAngle(sTequilaAxes* out, const f32* axis, f32 angle) {
    struct sEntry {
        f32 mSine;
        f32 mCosine;
    };
    sEntry* table = (sEntry*)((u8*)OS_CACHE_BASE + 0xC00);
    u32 index = (u32)(81.48733f * angle) & 0x1FF;
    f32 cosine;
    f32 sine = table[index].mSine;
    cosine = table[index].mCosine;
    f32 x = axis[0];
    f32 y = axis[1];
    f32 z = axis[2];
    f32 t = 1.0f - cosine;
    f32 xx = x * x;
    f32 yy = y * y;
    f32 zz = z * z;
    f32 xy = x * y;
    f32 xz = x * z;
    f32 yz = y * z;
    f32 sx = sine * x;
    f32 sy = sine * y;
    f32 sz = sine * z;
    out->m[0][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[2][3] = 0.0f;
    out->m[0][0] = 1.0f - t * (yy + zz);
    out->m[0][1] = t * xy + sz;
    out->m[0][2] = t * xz + -sy;
    out->m[1][0] = t * xy + -sz;
    out->m[1][1] = 1.0f - t * (xx + zz);
    out->m[1][2] = t * yz + sx;
    out->m[2][0] = t * xz + sy;
    out->m[2][1] = t * yz + -sx;
    out->m[2][2] = 1.0f - t * (xx + yy);
}

// an exported 0.0f no code in the unit reads
extern const f32 kTequilaMatrixZero = 0.0f;

// the rows' transposition in place: one temporary for the three swaps
static inline void tequilaRowsTranspose3x3(sVector4* m) {
    f32 t;
    t = m[0].y;
    m[0].y = m[1].x;
    m[1].x = t;
    t = m[0].z;
    m[0].z = m[2].x;
    m[2].x = t;
    t = m[1].z;
    m[1].z = m[2].y;
    m[2].y = t;
}

// the cofactors row by row, each row's w zero after its z, the elements read where they are used, the determinant
// a running sum
void tequilaRowsInvert3x3(sVector4* out, const sVector4* a) {
    sVector4 rows[3];
    rows[0].x = a[1].y * a[2].z - a[1].z * a[2].y;
    rows[0].y = -(a[1].x * a[2].z - a[1].z * a[2].x);
    rows[0].z = a[1].x * a[2].y - a[1].y * a[2].x;
    rows[0].w = 0.0f;
    rows[1].x = -(a[0].y * a[2].z - a[0].z * a[2].y);
    rows[1].y = a[0].x * a[2].z - a[0].z * a[2].x;
    rows[1].z = -(a[0].x * a[2].y - a[0].y * a[2].x);
    rows[1].w = 0.0f;
    rows[2].x = a[0].y * a[1].z - a[0].z * a[1].y;
    rows[2].y = -(a[0].x * a[1].z - a[0].z * a[1].x);
    rows[2].z = a[0].x * a[1].y - a[0].y * a[1].x;
    rows[2].w = 0.0f;
    f32 det = a[0].x * (a[1].y * a[2].z - a[1].z * a[2].y);
    det -= a[0].y * (a[1].x * a[2].z - a[1].z * a[2].x);
    det += a[0].z * (a[1].x * a[2].y - a[1].y * a[2].x);
    f32 inv = 1.0f / det;
    psCopyVec4Rows3(out, rows);
    tequilaRowsTranspose3x3(out);
    psScaleVec3Rows3InPlace(out, inv);
}

void tequilaColourBlend(u8* out, const u8* a, const u8* b, f32 t) {
    psBlendU8x4(out, a, b, t);
}

void tequilaSetQuantisationRegisters() {
    OSSetGQR6(OS_GQR_TYPE_U8, 8);
    OSSetGQR7(OS_GQR_TYPE_U8, 0x38);
}

}

// The identity of three rows and a zero vector, set by the unit's static initialiser
struct sIdentityAxes : sTequilaAxes {
    sIdentityAxes() {
        sVector4 z(0.0f, 0.0f, 1.0f, 0.0f);
        sVector4 y(0.0f, 1.0f, 0.0f, 0.0f);
        sVector4 x(1.0f, 0.0f, 0.0f, 0.0f);
        psCopyVec4(m[0], &x);
        psCopyVec4(m[1], &y);
        psCopyVec4(m[2], &z);
    }
};
__declspec(weak) sVector4 gTequilaMatrixZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
sIdentityAxes gTequilaIdentityAxes;                  // read by tequilaDraw and cTequilaParticleSystem
