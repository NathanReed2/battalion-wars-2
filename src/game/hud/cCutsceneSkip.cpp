// The vector library (the out-of-line copies of its inline operators), two inline virtuals of the world object classes,
// and the cutscene skip vote with its static initialiser.
#include "game/sVector4.h"
#include "game/sBounds.h"
#include "game/sCapsule.h"
#include "game/cPhysicsObject.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cCutsceneSkip.h"
#include "game/fastSqrt.h"
#include "game/cHUD.h"
#include "game/cWorldObject.h"
#include "game/net/cGame.h"

extern "C" {

// sVector4's constructor, out of line
void __ct__8sVector4Fv(sVector4*) {}

sVector4 vector4Cross(const sVector4& a, const sVector4& b) {
    sVector4 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    result.w = a.w;
    return result;
}

bool boundsHasNoExtent(const sBounds* box) {
    if (box->mMax.x - box->mMin.x < 0.01f && box->mMax.y - box->mMin.y < 0.01f && box->mMax.z - box->mMin.z < 0.01f) {
        return true;
    }
    return false;
}

// the inverse's translation turned through psXformDirWAfterHigh, the direction through psXformDirWAfter
void boundsFaceAxisInMatrix(sVector4* out, const sBounds* box, const sVector4* direction, const sMatrix* m) {
    sVector4 inverse[4];
    sVector4 local;
    invertRigid(inverse, m->mRow);
    psXformDirWAfter(&local, direction, inverse);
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

// the point through a matrix (rows 0-2 and the translation row 3)
void matrixTransformPoint(const sVector4* v, const sMatrix* m, sVector4* out) {
    psXformPointXyLow(out, v, m);
}

void matrixInverseTransformPoint(const sVector4* point, const sMatrix* m, sVector4* out) {
    psMatrixInverseTransformPoint(point, m, out);
}

void vec4Copy(sVector4* dst, const sVector4* src) {
    psCopyVec4HiFirst(dst, src);
}

sVector4 vec3Sub(const sVector4& a, const sVector4& b) {
    return psSub3Fn(a, b);
}

f32 vec3SquaredLength(const sVector4* v) {
    return psLengthSq3(v);
}

f32 vec3Dot(const sVector4* a, const sVector4* b) {
    return psDot3BFirst(a, b);
}

sVector4 vec3Add(const sVector4& a, const sVector4& b) {
    return psAdd3Fn(a, b);
}

sVector4 vec4Scale(const sVector4& v, f32 s) {
    return psScale4(v, s);
}

// normalise in place; a vector shorter than 1e-6 becomes zero
sVector4* vec3Normalize(sVector4* v) {
    f32 length = vecLengthZLate(v);
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        v->x *= inverse;
        v->y *= inverse;
        v->z *= inverse;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
    return v;
}

void vec3SubInPlace(sVector4* a, const sVector4* b) {
    psSubVec3Fn(a, a, b);
}

void vec3AddInPlace(sVector4* a, const sVector4* b) {
    psAddVec3StoreZ(a, a, b);
}

// empty
void capsuleConstruct(sCapsule*) {}

f32 floatAbs(f32 x) {
    return __fabsf(x);
}

bool spheresAreOverlapping(const sVector4* a, const sVector4* b, f32* distanceSquared) {
    return psSpheresOverlap(a, b, distanceSquared);
}

}

// cWorldObject::getModel, vtable slot 63
cAnimatedModel* cWorldObject::getModel() {
    return mpModel;
}

// cWorldObject's slot 20, getBody: returns this
sProbeBody* cWorldObject::getBody() {
    return reinterpret_cast<sProbeBody*>(this);
}

cCutsceneSkip::cCutsceneSkip() {
    mState = 0;
}

// PrepareSkipCutscene
void cCutsceneSkip::prepare() {
    int i = 4;
    while (--i >= 0) {
        mSkipped[i] = 0;
    }
    mState = 1;
}

// CleanupSkipCutscene
void cCutsceneSkip::cleanup() {
    setState(0);
}

// this console's player asked to skip; the host (or an offline game) counts it, a client tells the host
void cCutsceneSkip::requestSkip(int player) {
    if (!gGame.mIsNetworkGame || gGame.isLocalPlayerFirst()) {
        markSkipped(player);
    } else {
        mSkipped[player] = 1;
        if (mState == 1) {
            setState(2);
        }
        if (gGame.mIsNetworkGame) {
            gGame.mpSession->mpPlayerUnits->sendCutsceneSkipRequest();
        }
    }
}

// a player asked to skip: state 1 when nobody did, 0 when everybody did, else 2; the host tells the others
void cCutsceneSkip::markSkipped(int player) {
    int asked = 0;
    cNetPlayerUnits* players = gGame.mpSession->mpPlayerUnits;
    int count = gGame.mNumPlayers;
    mSkipped[player] = 1;
    int i = count;
    while (--i >= 0) {
        if (mSkipped[i]) {
            asked++;
        }
    }
    int state;
    if (asked == 0) {
        state = 1;
    } else {
        state = 2;
        if (asked == count) {
            state = 0;
        }
    }
    if (state != mState) {
        setState(state);
        if (gGame.mIsNetworkGame) {
            players->sendCutsceneSkipState(state);
        }
    }
}

// the host's state arrives
void cCutsceneSkip::receiveState(int state) {
    setState(state);
    if (state == 1) {
        mSkipped[0] = 0;
    }
}

// the skip prompt of the HUD shows who is still to ask
void cCutsceneSkip::updateHud() {
    if (gGame.mIsNetworkGame) {
        cHUD* hud = hudGetByPlayerIndex(0);
        hudSkipPromptSetShowSkip(hud, 0);
        hudSkipPromptSetShowSent(hud, 0);
        if (mState == 2) {
            if (mSkipped[gGame.mpSession->getLocalPlayer()]) {
                hudSkipPromptSetShowSent(hud, 1);
            } else {
                hudSkipPromptSetShowSkip(hud, 1);
            }
        }
    }
}

void cCutsceneSkip::setState(int state) {
    if (mState == state) {
        return;
    }
    mState = state;
    updateHud();
}

cCutsceneSkip gCutsceneSkip;
