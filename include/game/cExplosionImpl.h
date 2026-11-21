// Small functions of other classes that cExplosion.cpp defines. Included once by cExplosion.cpp.
#ifndef GAME_CEXPLOSIONIMPL_H
#define GAME_CEXPLOSIONIMPL_H

void cPointLight::setTime(f32 time) {
    mTime = time;
}

void cPointLight::disarm() {
    mArmed = 0;
}

bool cPointLight::isPending() const {
    return mArmed && mTime != 0.0f;
}

extern "C" cWorld* getWorld() {
    return gWorld;
}

bool cOwnedDecal::releaseFor(const void* owner) {
    if (mpOwner == owner) {
        release(owner);
        return true;
    }
    return false;
}

// cProbeHit's default constructor as a function of its own
extern "C" void probeHitInit(cProbeHit* hit) {
    hit->reset(15);
}

extern "C" sVector4* probeHitGetNormal(cProbeHit* hit) {
    return &hit->mNormal;
}

// a square of side size turned by angle about centre (x / z), its corners from (half, half) round
sQuad::sQuad(f32 size, f32 angle, const sVector4* centre) {
    const sVector4* const* centreAt = &centre;
    f32 x = (*centreAt)->x;
    f32 halfDiagonal = 0.707f;
    f32 half = size * halfDiagonal;
    f32 z = (*centreAt)->z;
    sVector2 v;
    sVector2 ground(x, z);
    v.x = half;
    v.y = half;
    mCorner[3] = v;
    mCorner[0] = -v;
    v.x = -half;
    mCorner[2] = v;
    mCorner[1] = -v;
    for (u8 i = 0; i < 4; i++) {
        if (angle) {
            f32 py, px, c, s;
            s = sin(angle);
            c = cos(angle);
            px = mCorner[i].x;
            py = mCorner[i].y;
            mCorner[i].x = c * px - s * py;
            mCorner[i].y = s * px + c * py;
        }
        mCorner[i].x += ground.x;
        mCorner[i].y += ground.y;
    }
}

extern "C" void vec2Init(sVector2* vector, f32 x, f32 y) {
    vector->x = x;
    vector->y = y;
}

extern "C" cEffectManager* getEffectManager() {
    return gEffectManager;
}

#endif
