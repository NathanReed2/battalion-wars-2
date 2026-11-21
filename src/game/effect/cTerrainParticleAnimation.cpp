// The terrain particle parameters and their animation; the generator data is
// in cTerrainParticleGeneratorData.cpp.
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"

extern "C" void particleParamsSetLeadingDefaults(sVector4* v) {
    v->x = 0.0658f;
    v->y = -0.004327f;
    v->z = 0.1658f;
    v->w = -0.404327f;
}

// sets the defaults of the terrain particle parameters
extern "C" sParticleParams* particleParamsSetDefaults(sParticleParams* params) {
    particleParamsSetLeadingDefaults((sVector4*)params);
    params->u.f[4] = 0.007056f;
    params->u.f[5] = 0.0013f;
    params->u.f[6] = 0.00375f;
    params->u.f[7] = -0.0001367f;
    params->u.f[8] = 0.0042f;
    params->u.f[9] = -0.00216f;
    params->u.f[10] = 0.000127f;
    params->u.f[11] = 0.00345f;
    params->u.f[12] = 0.16f;
    params->u.f[13] = 0.29f;
    params->u.f[14] = 0.39f;
    params->u.f[15] = 0.25f;
    params->mAdvanceScale = 1.0f;
    params->mSpeedScale = 1.0f;
    return params;
}

// constructor of the terrain particle object
cTerrainParticleAnimation::cTerrainParticleAnimation() {
    particleParamsSetDefaults(&mParams);
}

// slot 0 of vtable: destructor
cTerrainParticleAnimation::~cTerrainParticleAnimation() {
}

extern "C" void particleParamsFillSineSumBuffer(cTerrainParticleAnimation* object, f32* buffer, u32 count) {
    sParticleParams* params = &object->mParams;
    f32* out = buffer;
    f32 position0 = params->u.f[0];
    f32 position1 = params->u.f[1];
    f32 position2 = params->u.f[2];
    f32 position3 = params->u.f[3];
    f32 speed0 = params->u.f[8];
    f32 speed1 = params->u.f[9];
    f32 speed2 = params->u.f[10];
    f32 speed3 = params->u.f[11];
    f32 step = params->mSpeedScale;
    speed0 *= step;
    speed1 *= step;
    speed2 *= step;
    speed3 *= step;
    f32 weight0 = params->u.f[12];
    f32 weight1 = params->u.f[13];
    f32 weight2 = params->u.f[14];
    f32 weight3 = params->u.f[15];
    for (u32 i = 0; i < count; i++) {
        u32 index0 = (u32)(512.0f * position0) & 0x1FF;
        u32 index1 = (u32)(512.0f * position1) & 0x1FF;
        u32 index2 = (u32)(512.0f * position2) & 0x1FF;
        u32 index3 = (u32)(512.0f * position3) & 0x1FF;
        position0 += speed0;
        position1 += speed1;
        position2 += speed2;
        position3 += speed3;
        *out++ = weight0 * gParticleSineTable[index0] + weight1 * gParticleSineTable[index1] + weight2 * gParticleSineTable[index2] + weight3 * gParticleSineTable[index3];
    }
}

// adds time * speed to the value and wraps it into [0, 1)
static inline void wrapAdvanceBy(f32* value, f32 speed, f32 time) {
    *value += time * speed;
    if (*value >= 1.0f) {
        *value -= 1.0f;
    }
    if (*value < 0.0f) {
        *value += 1.0f;
    }
}

extern "C" void particleParamsAdvancePositions(cTerrainParticleAnimation* object) {
    sParticleParams* params = &object->mParams;
    f32* speed = params->u.f;
    f32* position = params->u.f;
    for (int i = 0; i < 4; i++) {
        wrapAdvanceBy(position, speed[4], params->mAdvanceScale);
        speed++;
        position++;
    }
}

extern "C" void sineTableFill() {
    for (u32 i = 0; i < 512; i++) {
        gParticleSineTable[i] = mathSine(6.2831855f * (-0.9980469f * (f32)i));
    }
}

// slot 1 of vtable: copies the parameter block into the object
void cTerrainParticleAnimation::setParameters(const sParticleParams* params) {
    mParams = *params;
}

// slot 2 of vtable: as slot 1
void cTerrainParticleAnimation::updateParameters(const sParticleParams* params) {
    setParameters(params);
}

f32 gParticleSineTable[512];
