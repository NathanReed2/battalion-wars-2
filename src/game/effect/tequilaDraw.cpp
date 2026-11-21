// The particle engine's drawing: the per-definition draw passes over a scene's instances, the lighting
// of an effect and the vector helpers it uses.
#include "game/tequila.h"
#include "game/tequilaCalls.h"
#include "game/cTequilaEmitter.h"
#include "game/cTequilaTimeline.h"
#include "game/cTequilaFrameOfReference.h"
#include "game/cTequilaSimpleSprite.h"
#include "game/cTequilaTrail.h"
#include "game/cTequilaMesh.h"
#include "game/cTequilaProcMesh.h"
#include "game/cViewer.h"
#include "game/sTequilaAxes.h"
#include "game/cParticleInterface.h"
#include "game/cEngineParticleInterface.h"
#include "game/sLockedCache.h"
#include "revolution/OS.h"
#include "game/sVector3.h"
#include "game/sVector4.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/sTequilaParticle.h"
#include "game/sTequilaFrame.h"
#include "game/tequilaParticleDepth.h"
#include "game/sTequilaTrail.h"
#include "game/renderPass_calls.h"
#include "game/sVector3.h"
#include "game/scalar_ops.h"
#include "game/cRenderTarget.h"
#include "game/tequilaParticleSet.h"
#include "game/cTequilaNode.h"
#include "game/tequilaMatrix.h"
#include "game/tequilaDraw.h"
#include "game/cShoreGrids.h"

static inline sLockedCache* lockedCache() {
    return (sLockedCache*)OS_CACHE_BASE;
}

// The vector steps the effects code uses:
// a point moved by an offset, a difference of two points, a row of the locked cache's rows, a point turned by rows.
static inline void translate(void* point, const void* by) {
    psAddVec3(point, point, by);
}

static inline void difference(void* d, const void* a, const void* b) {
    psSubVec3(d, a, b);
}

static inline void rotateByRows(void* point, const void* rows) {
    psDotRows3Inline(point, rows, point);
}

// What the lighting reads of an effect: the axes at the start, a strength and the result
struct sTequilaLit {
  sTequilaAxes mAxes;
  u8 pad_30[0x54];
  f32 mStrength;
  u8 pad_88[0x6C];
  f32 mLight;
};
// An effect with a position and a light value
struct sTequilaLamp {
  u8 pad_00[0x38];
  sVector3 mPosition;
  u8 pad_44[0xB0];
  f32 mLight;
};

extern cParticleInterface* gParticleInterface;

// one texture rectangle of a sprite sheet grid
struct sTequilaUvRect {
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
};
// the sprites' tables: the five grids' rectangles (16 x 16 cells down to 1 x 1). The sprite draw reaches them
// and its own three static axes through one pooled base
sTequilaUvRect gTequilaUvRectGrids[5][64];
int gTequilaSpriteUvGridsBuilt;                             // 1 once made
class cFrustum;
extern sTequilaRenderSettings gTequilaDetailSettings;             // the layer-culling settings (cParticleInterface)
extern sVector4 sZeroVec4Ribbon;                 // zero (defined below)
struct sTequilaParam;
struct sTequilaQuad;
extern "C" void tequilaDrawQuad(sTequilaNodeList*, sTequilaQuad*);                                // tequilaParticleSet
extern sTequilaAxes gTequilaIdentityAxes;             // the identity (tequilaMatrix)
extern int gTequilaAxesFrame;                      // the frame the sprites' axes were made for

// 1 / sqrt(x), 0 for tiny values (the fast square root without its last multiplication)
static inline f32 invSqrt(f32 x) {
    f32 three;
    f32 half;
    f32 estimate;
    f32 halfEstimate;
    f32 square;
    if (x <= 1.24726e-37f) {
        return 0.0f;
    }
    half = 0.5f;
    three = 3.0f;
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    halfEstimate = estimate * half;
    square = three - square * x;
    estimate = square * halfEstimate;
    return estimate >= 0.0f ? estimate : x;
}

// invSqrt for tequilaSpriteDistanceAlpha
static inline f32 invSqrtIf(f32 x) {
    f32 halfEstimate;
    f32 three;
    f32 half;
    f32 estimate;
    f32 square;
    if (x <= 1.24726e-37f) {
        return 0.0f;
    }
    half = 0.5f;
    three = 3.0f;
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    halfEstimate = estimate * half;
    square = three - square * x;
    estimate = square * halfEstimate;
    if (estimate >= 0.0f) {
        return estimate;
    }
    return x;
}

// a colour byte times a factor, saturating at 255
static inline u8 scaleByte(u8 value, f32 factor) {
    f32 scaled = (f32)value * factor;
    return scaled < 255.0f ? (u8)scaled : 255;
}

extern "C" {

int tequilaNormalizeBlendMode(int kind) {
    if (kind == 3) {
        kind = 1;
    }
    return kind;
}

// the texture rectangles of the five sprite sheet grids (16 x 16 down to 1 x 1 cells): for each grid 64
// rectangles (u, v, u + cell, v + cell), cell i at column i % cells and row i / cells; then marks the tables made
void tequilaBuildSpriteUvGrids() {
    sTequilaUvRect* rect;
    int grid;
    for (grid = 0; grid < 5; grid++) {
        rect = gTequilaUvRectGrids[grid];
        for (int i = 0; i < 64; i++) {
            f32 cell;
            int cells;
            int shift;
            switch (grid) {
            case 0:
            default:
                cell = 0.0625f;
                cells = 16;
                shift = 4;
                break;
            case 1:
                cell = 0.125f;
                cells = 8;
                shift = 3;
                break;
            case 2:
                cell = 0.25f;
                cells = 4;
                shift = 2;
                break;
            case 3:
                cell = 0.5f;
                cells = 2;
                shift = 1;
                break;
            case 4:
                cell = 1.0f;
                cells = 1;
                shift = 0;
                break;
            }
            int iBits = i & (cells - 1);
            rect->u0 = iBits * cell;
            int row = i >> shift;
            rect->v0 = row * cell;
            rect->u1 = cell + rect->u0;
            rect->v1 = cell + rect->v0;
            rect++;
        }
    }
    gTequilaSpriteUvGridsBuilt = 1;
}

// the alpha of a particle by its size against its distance to the camera (the engine's point; the
// position moved into its frame first): 255 up to a ratio of 0.3, fading to 0 at 0.5 and beyond, 0 at no distance
int tequilaSpriteDistanceAlpha(sTequilaParticle* particle) {
    int alpha = 0xFF;
    f32 distanceSquared = particleDepth(&gTequilaParticleSystem, particle);
    f32 inverse = invSqrtIf(distanceSquared);
    if (inverse > 0.0f) {
        f32 lengthC0 = particle->mSpriteRight.x * particle->mSpriteRight.x + particle->mSpriteRight.y * particle->mSpriteRight.y +
                       particle->mSpriteRight.z * particle->mSpriteRight.z;
        f32 lengthD0 = particle->mSpriteUp.x * particle->mSpriteUp.x + particle->mSpriteUp.y * particle->mSpriteUp.y +
                       particle->mSpriteUp.z * particle->mSpriteUp.z;
        f32 size = squareRoot(lengthC0 + lengthD0);
        f32 ratio = inverse * size;
        if (ratio > 0.3f) {
            if (ratio > 0.5f) {
                alpha = 0;
            } else {
                alpha = (int)(255.99f * (5.0000005f * (0.5f - ratio)));
            }
        }
    } else {
        alpha = 0;
    }
    return alpha;
}

// the light of an effect along a direction: |d . t| for its position t (turned by the parent's rows when it
// has one) times its strength into the light value, and the colour's rgb scaled by it
void tequilaComputeDirectionalLight(const sTequilaAxes* parent, sTequilaLit* lit, const sVector3* direction, u8* colour) {
    f32 along = psNegDotColumn3(lit, parent, direction);
    lit->mLight = lit->mStrength * __fabsf(along);
    psScaleColourRgbKeep(colour, __fabsf(along));
}

void tequilaScaleLightByDistance(sTequilaLamp* lamp, const sVector3* point) {
    sVector3 offset;
    f32 distanceSquared = psSubVec3LengthSqTail(&offset, point, &lamp->mPosition);
    if (distanceSquared > 1.0f) {
        lamp->mLight = lamp->mLight * squareRoot(distanceSquared);
    }
}

// draws the particles of the particle's list through their definitions
void cTequilaEmitter::drawParticle(sTequilaParticle* scene) {
    if (gParticleInterface->mbDrawParticleLists && scene->mpChildList) {
        if (scene->mSortChildren) {
            tequilaSortParticleList(scene->mpChildList);
        }
        cTequilaNode* definition;
        for (sTequilaLink* node = scene->mpChildList->mEnd.mpNext; node != &scene->mpChildList->mEnd; node = node->mpNext) {
            sTequilaParticle* instance = node->mpParticle;
            definition = instance->mpOwner;
            if (definition && tequilaNodeIsDrawnInCurrentMode(definition)) {
                definition->drawParticle(instance);
            }
        }
    }
}

// the same, leaving out the definitions of kind 0xB
void cTequilaTimeline::drawParticle(sTequilaParticle* scene) {
    if (gParticleInterface->mbDrawParticleLists && scene->mpChildList) {
        if (scene->mSortChildren) {
            tequilaSortParticleList(scene->mpChildList);
        }
        cTequilaNode* definition;
        for (sTequilaLink* node = scene->mpChildList->mEnd.mpNext; node != &scene->mpChildList->mEnd; node = node->mpNext) {
            sTequilaParticle* instance = node->mpParticle;
            definition = instance->mpOwner;
            if (definition && definition->getType() != 0xB && tequilaNodeIsDrawnInCurrentMode(definition)) {
                definition->drawParticle(instance);
            }
        }
    }
}

// the same for a frame of reference
void cTequilaFrameOfReference::drawParticle(sTequilaParticle* scene) {
    if (gParticleInterface->mbDrawParticleLists && scene->mpChildList) {
        if (scene->mSortChildren) {
            tequilaSortParticleList(scene->mpChildList);
        }
        cTequilaNode* definition;
        for (sTequilaLink* node = scene->mpChildList->mEnd.mpNext; node != &scene->mpChildList->mEnd; node = node->mpNext) {
            sTequilaParticle* instance = node->mpParticle;
            definition = instance->mpOwner;
            if (definition && tequilaNodeIsDrawnInCurrentMode(definition)) {
                definition->drawParticle(instance);
            }
        }
    }
}

// whether a particle's frame is shown: its mTimeStamp unset (-1) or not older than the engine's time - 0.1
static inline int frameShown(sTequilaFrame* frame) {
    int shown = 0;
    if (-1.0f == frame->mTimeStamp || frame->mTimeStamp >= gParticleInterface->getTime() - 0.09999f) {
        shown = 1;
    }
    return shown;
}

// whether a simple sprite's particle is drawn in this pass: it must be alive (time > 0, or -2), its frame (if
// any) not hidden (mTimeStamp -1 or at least the engine's time - 0.1), of the pass's kind (flags & 0xF) or flagged 0x40
// (else the flags & mask are returned); then its position (moved by the frame's offset) must be large enough on the
// screen (its size^2 over the squared eye distance against 1 / (320 * 320 * scale^2)) or the sprite always drawn
// (m2D): the mask bits are set and the result is the frustum test of its sphere (the locked cache's mPoint);
// else the mask bits and 0x40 are cleared
int tequilaSpriteIsVisible(cTequilaSimpleSprite* sprite, sTequilaParticle* particle, sTequilaFrame* frame, int kind, int mask,
                const sVector4* eye, const sVector4* offset) {
    if (particle->mTimeLeft > 0.0f || -2.0f == particle->mTimeLeft) {
        if (!frame || frameShown(frame)) {
            s16 flags = particle->mStep;
            if ((flags & 0xF) == kind || (flags & 0x40)) {
                sVector4 position = particle->mPosition;
                if (frame) {
                    translate(&position, offset);
                }
                sVector3 toEye;
                f32 distanceSquared = psSubVec3LengthSqTail(&toEye, eye, &position);
                if (distanceSquared == 0.0f) {
                    distanceSquared = 0.001f;
                }
                if (particle->mRadius * particle->mRadius / distanceSquared >
                        1.0f / (320.0f * (320.0f * (sprite->mfLODBias * sprite->mfLODBias))) ||
                    sprite->m2D) {
                    particle->mStep |= mask;
                    sLockedCache* cache = lockedCache();
                    cache->mPoint[0] = position.x;
                    cache->mPoint[1] = position.y;
                    cache->mPoint[2] = position.z;
                    cache->mPoint[3] = particle->mRadius;
                    if (frustumOverlapsBoundingSphere((const cFrustum*)&cache->pad_1CC8, cache->mPoint) == 0) {
                        return 0;
                    }
                    return 1;
                }
                particle->mStep = (s16)(particle->mStep & ~mask) & ~0x40;
            } else {
                return flags & mask;
            }
        }
    }
    return 0;
}

void* tequilaGetLockedCache() {
    return lockedCache();
}

// a node that a particle's parent may be owned by, with its colour range
struct sTequilaColouredNode {
  u8 pad_00[0xB8];
  cTequilaColourRange* mpColourRange;
};

// a simple sprite particle's light colour at a time: its colour range (mpColourRange, else white), times the colour
// range of its parent's node at the parent's time, lit along the direction for lighting mode 5; with a fade (mFadeCol)
// the alpha falls with the particle's time over mLife frames (eased above 30), applied to the rgb (blend 0, alpha
// then 0) or to the alpha; without, the rgb is premultiplied by the alpha unless the blend is 1
void tequilaSpriteComputeColour(cTequilaSimpleSprite* sprite, sTequilaParticle* particle, int useParent, const sTequilaAxes* parent,
                 const sVector3* direction, f32 time) {
    if (sprite->mpColourRange) {
        tequilaColourRangeEvaluate((cTequilaColourRange*)sprite->mpColourRange, lockedCache()->mColour, particle, time);
    } else {
        *(u32*)lockedCache()->mColour = 0xFFFFFFFF;
    }
    sTequilaParticle* source = particle->mpParent;
    if (source && source->mpOwner && ((sTequilaColouredNode*)source->mpOwner)->mpColourRange) {
        tequilaColourRangeEvaluate(((sTequilaColouredNode*)source->mpOwner)->mpColourRange, lockedCache()->mParentColour,
                                   source, particle->mParentPhase);
        psModulateColourQ7Late(lockedCache()->mColour, lockedCache()->mParentColour);
    }
    if (sprite->mAxisAligned == 5) {
        tequilaComputeDirectionalLight(useParent ? parent : 0, (sTequilaLit*)particle, direction, lockedCache()->mColour);
    }
    if (sprite->mFadeCol) {
        int alpha;
        if (sprite->mLife > 0) {
            int step = (int)(65536.0f * (1.0f / sprite->mLife));
            step = (step << 8) - step;
            alpha = (step * (int)particle->mTimeLeft) >> 16;
        } else {
            alpha = 0xFF;
        }
        if (alpha > 30) {
            alpha = 226 - (51076 - (alpha - 30) * (alpha - 30)) / 226;
            alpha += 30;
        }
        if (tequilaNormalizeBlendMode(sprite->mBlendMode) == 0) {
            u8 colourAlpha = lockedCache()->mColour[3];
            f32 scale = (alpha * colourAlpha) >> 8;
            particle->mLight.mColour = *(u32*)lockedCache()->mColour;
            psScaleColourRgbQ7(particle->mLight.mChannel, scale);
            particle->mLight.mChannel[3] = 0;
        } else {
            f32 scale = alpha;
            psScaleByteQ7(&lockedCache()->mColour[3], scale);
            particle->mLight.mColour = *(u32*)lockedCache()->mColour;
        }
    } else if (tequilaNormalizeBlendMode(sprite->mBlendMode) == 1) {
        particle->mLight.mColour = *(u32*)lockedCache()->mColour;
    } else {
        psPremultiplyColourQ7Late(lockedCache()->mColour);
        particle->mLight.mColour = *(u32*)lockedCache()->mColour;
        particle->mLight.mChannel[3] = 0;
    }
}

// the sprite's half axes as the particle's rows turning a and b (times the parent's axes first when it has one: the
// product in the locked cache's sprite axes)
static inline void turnByRows(sTequilaParticle* particle, int hasParent, const sTequilaAxes* parent, const sVector4* a,
                              const sVector4* b) {
    if (hasParent) {
        sVector4* rows = (sVector4*)((sLockedCache*)tequilaGetLockedCache())->mSpriteAxes;
        tequilaAxesMultiplyTailCall((sTequilaAxes*)rows, parent, (const sTequilaAxes*)particle->mRow);
        tequilaRowsTransformVector(&particle->mSpriteRight, rows, a);
        tequilaRowsTransformVector(&particle->mSpriteUp, rows, b);
    } else {
        tequilaRowsTransformVector(&particle->mSpriteRight, particle->mRow, a);
        tequilaRowsTransformVector(&particle->mSpriteUp, particle->mRow, b);
    }
}

// a simple sprite particle's two half axes by the sprite's orientation mode (mAxisAligned):
// 0 / 5 the view's right and up turned about the view axis by the sprite's angle (half a turn per unit); 1, 2 and 3
// the particle's own rows turning an xy, xz or yz pair of the angle's sine and cosine (times the parent's axes when it
// has one); 4 facing the eye about the axis (the view's right and up when it is too small to see); 6 stretched along the
// particle's y row by the sprite's length parameter, its centre moved by half of it
void tequilaSpriteComputeAxes(cTequilaSimpleSprite* sprite, sTequilaParticle* particle, const sVector4* eye, const sVector4* axis,
                 const sVector4* right, const sVector4* up, int hasParent, const sTequilaAxes* parent, f32 time) {
    switch (sprite->mAxisAligned) {
    case 0:
    case 5:
    default: {
        f32 angle = tequilaEvaluateParam(&sprite->mRotation, particle, time);
        if (angle) {
            sVector4* turn = (sVector4*)((sLockedCache*)tequilaGetLockedCache())->mSpriteAxes;
            tequilaAxesFromAxisAngle((sTequilaAxes*)turn, &axis->x, 3.1415927f * angle);
            tequilaRowsTransformVector(&particle->mSpriteRight, turn, right);
            tequilaRowsTransformVector(&particle->mSpriteUp, turn, up);
        } else {
            tequilaCopyVec4Pairs(&particle->mSpriteRight, right);
            tequilaCopyVec4Pairs(&particle->mSpriteUp, up);
        }
        break;
    }
    case 1: {
        f32 angle = tequilaEvaluateParam(&sprite->mRotation, particle, time);
        sVector4 a;
        sVector4 b;
        vec4DefaultConstructTequila(&a);
        vec4DefaultConstructTequila(&b);
        if (angle) {
            f32 sine;
            f32 cosine;
            tequilaLookupSinCos(&sine, &cosine, angle);
            tequilaVec4MakeXyz(&a, -cosine, sine, 0.0f);
            tequilaVec4MakeXyz(&b, -sine, -cosine, 0.0f);
        } else {
            tequilaVec4MakeXyz(&a, -1.0f, 0.0f, 0.0f);
            tequilaVec4MakeXyz(&b, 0.0f, -1.0f, 0.0f);
        }
        turnByRows(particle, hasParent, parent, &a, &b);
        break;
    }
    case 2: {
        f32 angle = tequilaEvaluateParam(&sprite->mRotation, particle, time);
        sVector4 a;
        sVector4 b;
        vec4DefaultConstructTequila(&a);
        vec4DefaultConstructTequila(&b);
        if (angle) {
            f32 sine;
            f32 cosine;
            tequilaLookupSinCos(&sine, &cosine, angle);
            tequilaVec4MakeXyz(&a, -cosine, 0.0f, sine);
            tequilaVec4MakeXyz(&b, -sine, 0.0f, -cosine);
        } else {
            tequilaVec4MakeXyz(&a, -1.0f, 0.0f, 0.0f);
            tequilaVec4MakeXyz(&b, 0.0f, 0.0f, -1.0f);
        }
        turnByRows(particle, hasParent, parent, &a, &b);
        break;
    }
    case 3: {
        f32 angle = tequilaEvaluateParam(&sprite->mRotation, particle, time);
        sVector4 a;
        sVector4 b;
        vec4DefaultConstructTequila(&a);
        vec4DefaultConstructTequila(&b);
        if (angle) {
            f32 sine;
            f32 cosine;
            tequilaLookupSinCos(&sine, &cosine, angle);
            tequilaVec4MakeXyz(&a, 0.0f, sine, cosine);
            tequilaVec4MakeXyz(&b, 0.0f, -cosine, sine);
        } else {
            tequilaVec4MakeXyz(&a, 0.0f, 0.0f, 1.0f);
            tequilaVec4MakeXyz(&b, 0.0f, -1.0f, 0.0f);
        }
        turnByRows(particle, hasParent, parent, &a, &b);
        break;
    }
    case 4: {
        sVector4 toEye;
        vec4DefaultConstructTequila(&toEye);
        tequilaVec3Sub(&toEye, &particle->mSpriteCentre, eye);
        if (particle->mRadius * tequilaVec3InverseLength((const sVector3*)&toEye) > 0.0625f) {
            sVector4 along;
            tequilaCopyVec4(&along, axis);
            tequilaVec3ScaleInPlace(&along, tequilaVec3Dot((const sVector3*)&toEye, (const sVector3*)&along));
            tequilaVec3Sub(&particle->mSpriteRight, &along, &toEye);
            tequilaVec3Normalise((sVector3*)&particle->mSpriteRight);
            tequilaVec3Cross(&particle->mSpriteUp, &particle->mSpriteRight, axis);
        } else {
            tequilaCopyVec4Pairs(&particle->mSpriteRight, right);
            tequilaCopyVec4Pairs(&particle->mSpriteUp, up);
        }
        break;
    }
    case 6: {
        f32 length = tequilaEvaluateParam(&sprite->mLengthParam, particle, time);
        sVector4 half;
        sVector4 y;
        tequilaRowsTransformVector(&particle->mSpriteRight, particle->mRow, tequilaVec4Make(&y, 0.0f, 1.0f, 0.0f, 0.0f));
        tequilaVec3ScaleInPlace(&particle->mSpriteRight, length);
        if (hasParent) {
            tequilaRowsTransformVector(&particle->mSpriteRight, (const sVector4*)parent, &particle->mSpriteRight);
        }
        tequilaVec3Cross(&particle->mSpriteUp, &particle->mSpriteRight, axis);
        f32 size = tequilaComputeVec3Length(&particle->mSpriteUp);
        if (size > 0.001f) {
            tequilaVec3DivideInPlace(&particle->mSpriteUp, size);
        }
        vec4DefaultConstructTequila(&half);
        tequilaVec3Scale(&half, &particle->mSpriteRight, 0.5f);
        tequilaVec3AddInPlace(&particle->mSpriteCentre, &half);
        tequilaVec3DivideInPlace(&particle->mSpriteRight, particle->mSpriteSize);
        break;
    }
    }
}

void tequilaAxesMultiplyTailCall(sTequilaAxes* result, const sTequilaAxes* a, const sTequilaAxes* b) {
    tequilaAxesMultiply(result, a, b);
}

f32 tequilaVec3InverseLength(const sVector3* v) {
    return invSqrt(psLengthSq3(v));
}

// the dot of xyz
static inline f32 vec3Dot(const sVector3* a, const sVector3* b) {
    return psDot3(a, b);
}

f32 tequilaVec3Dot(const sVector3* a, const sVector3* b) {
    return vec3Dot(a, b);
}

void tequilaVec3Normalise(sVector3* v) {
    f32 lengthSquared = psLengthSq3(v);
    if (lengthSquared > 0.0f) {
        psScaleVec3InPlace(v, invSqrt(lengthSquared));
    }
}

// v = (x, y, z, w), the arguments read first
static inline void setVector(sVector4* v, f32 x, f32 y, f32 z, f32 w) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

// the particle's point in its life, 0..1 (0 when the life is 0)
static inline f32 lifeFraction(f32 life, f32 age) {
    f32 time = 0.0f;
    if (time == life) {
        return time;
    }
    time = (life - age) / life;
    if (1.0f - time < 0.0f) {
        time = 1.0f;
    }
    return time;
}

// draws a simple sprite particle: once per engine frame the view's axes for the sprites (the view axis, right
// and up from the camera's rows) and the pass's kind and mask; a particle that passes gets its
// centre (moved into its frame and by the frame's offset), its texture rectangle (four parameters, or a cell of the
// sprite sheet), its colour and half axes scaled by its size, faded by its distance and age, and
// is drawn as one quad when it is not invisible
// The frame, eye, axes, kind and mask are the function's statics.
void cTequilaSimpleSprite::drawParticle(sTequilaParticle* particle) {
    if (!gParticleInterface->mbDrawParticleLists) {
        return;
    }
    if (!gTequilaSpriteUvGridsBuilt) {
        tequilaBuildSpriteUvGrids();
    }
    static int sFrame;            // the engine's frame number of this draw
    static sVector4* sEye;        // the eye (the interface's slot 23)
    static sVector4 sViewAxis;    // the view's axes for the sprites, made once per engine frame
    static sVector4 sViewRight;
    static sVector4 sViewUp;
    static int sPassKind;         // the frame number & 0xF
    static int sPassMask;         // 0x20 or 0x10 by the interface's slot 29
    sFrame = gTequilaParticleSystem.mFrame;
    if (sFrame != gTequilaAxesFrame) {
        sEye = gParticleInterface->getCameraPosition();
        sTequilaAxes* view = gParticleInterface->getCameraAxesByColumn();
        sVector4* axis = &sViewAxis;
        sVector4* right = &sViewRight;
        sVector4* up = &sViewUp;
        sVector4 forward(0.0f, 0.0f, 1.0f, 0.0f);
        psDotRows3XyAsm(axis, view, &forward);
        setVector(right, view->m[0][0], view->m[1][0], view->m[2][0], 0.0f);
        setVector(up, view->m[0][1], view->m[1][1], view->m[2][1], 0.0f);
        sPassKind = sFrame & 0xF;
        sPassMask = gParticleInterface->getViewIndex() == 0 ? 0x10 : 0x20;
        gTequilaAxesFrame = sFrame;
    }
    sTequilaFrame* frame = particle->mpFrame;
    int hasParent = 0;
    if (frame && frame->mpRotationSet) {
        hasParent = 1;
    }
    sVector4 offset;
    if (frame) {
        psCopyVec4(&offset, frame->mMotion.mRender);
    }
    if (!tequilaSpriteIsVisible(this, particle, frame, sPassKind, sPassMask, sEye, &offset)) {
        return;
    }
    const sVector4* rows;
    if (frame) {
        rows = frame->mRow;
    } else {
        rows = (const sVector4*)&gTequilaIdentityAxes;
    }
    particle->mSpriteSize = particle->mRadius;
    if (m2D) {
        tequilaScaleLightByDistance((sTequilaLamp*)particle, (const sVector3*)sEye);
    }
    psCopyVec4(&particle->mSpriteCentre, &particle->mPosition);
    if (mPositionFromBottom) {
        particle->mSpriteCentre.y = particle->mSpriteCentre.y + particle->mSpriteSize;
    }
    if (frame) {
        if (hasParent) {
            psDotRows3(&particle->mSpriteCentre, rows, &particle->mSpriteCentre);
        }
        sumVec3(&particle->mSpriteCentre, &particle->mSpriteCentre, &offset);
    }
    f32 life = mLife;
    f32 time = lifeFraction(life, particle->mTimeLeft);
    if (mAnimType == 3) {
        particle->mSpriteU0 = mTexUGenMin.mpNode ? tequilaEvaluateDrivenParam(&mTexUGenMin, particle, mTexUGenMin.mpNode, time)
                                           : mTexUGenMin.mfValue;
        particle->mSpriteV0 = mTexVGenMin.mpNode ? tequilaEvaluateDrivenParam(&mTexVGenMin, particle, mTexVGenMin.mpNode, time)
                                           : mTexVGenMin.mfValue;
        particle->mSpriteU1 = mTexUGenMax.mpNode ? tequilaEvaluateDrivenParam(&mTexUGenMax, particle, mTexUGenMax.mpNode, time)
                                           : mTexUGenMax.mfValue;
        particle->mSpriteV1 = mTexVGenMax.mpNode ? tequilaEvaluateDrivenParam(&mTexVGenMax, particle, mTexVGenMax.mpNode, time)
                                           : mTexVGenMax.mfValue;
    } else if (mAnimType != 0) {
        s8 cell = mTextureNumber + (s8)particle->mAnimFrame;
        sTequilaUvRect* rect = &gTequilaUvRectGrids[mTextureSize][cell];
        particle->mSpriteU0 = rect->u0;
        particle->mSpriteV0 = rect->v0;
        particle->mSpriteU1 = rect->u1;
        particle->mSpriteV1 = rect->v1;
    }
    tequilaSpriteComputeColour(this, particle, hasParent, (const sTequilaAxes*)rows, (const sVector3*)&sViewAxis, time);
    tequilaSpriteComputeAxes(this, particle, sEye, &sViewAxis, &sViewRight, &sViewUp, hasParent,
                (const sTequilaAxes*)rows, time);
    psScaleXy(&particle->mSpriteRight, &particle->mSpriteRight, particle->mSpriteSize);
    particle->mSpriteRight.z *= particle->mSpriteSize;
    psScaleXy(&particle->mSpriteUp, &particle->mSpriteUp, particle->mSpriteSize);
    particle->mSpriteUp.z *= particle->mSpriteSize;
    particle->mSpriteRight.w = particle->mSpriteUp.w = 1.0f;
    int alpha;
    if (mFadeLargeParticles) {
        alpha = tequilaSpriteDistanceAlpha(particle);
    } else {
        alpha = 0xFF;
    }
    int fade;
    if (mLength > -1.0f && mfWrappingBoxAlphaBand > 0.0f) {
        fade = tequilaSpriteBoxFade(this, particle);
    } else {
        fade = 0xFF;
    }
    if (fade < 0xFF || alpha < 0xFF) {
        u16 product = fade * alpha;
        if (tequilaNormalizeBlendMode(mBlendMode) == 1) {
            f32 scale = (product >> 8) & 0xFF;
            psScaleByteQ7(&particle->mLight.mChannel[3], scale);
        } else {
            f32 scale = (product >> 8) & 0xFF;
            psScaleColourRgbQ7(particle->mLight.mChannel, scale);
        }
    }
    if ((tequilaNormalizeBlendMode(mBlendMode) == 1 && particle->mLight.mChannel[3] != 0) ||
        (tequilaNormalizeBlendMode(mBlendMode) == 0 && (particle->mLight.mColour & 0xFFFFFF00) != 0)) {
        if (!particle->mpNextActive) {
            tequilaBeginDrawCall(mpTexture, 1, 4);
        } else {
            tequilaBeginDrawCall(mpTexture, 1, 0x20);
        }
        tequilaDrawQuad(mpTexture, (sTequilaQuad*)&particle->mSpriteCentre);
    }
}

// a difference through a one-line inline
static inline f32 differenceOf(f32 a, f32 b) {
    return a - b;
}

// a when it is not more than b, else b
static inline f32 minOf(f32 a, f32 b) {
    if (differenceOf(a, b) >= 0.0f) {
        return b;
    }
    return a;
}

// the distance from p to the nearest face of the box +-size on each axis: t* the offsets from the +size (0) and -size
// (1) faces, d* their sizes
static inline f32 boxFaceDistance(const sVector4& p, f32 size) {
    f32 dz0, dz1, tz0, tz1, dy0, dy1, ty0, ty1, dx0, dx1, tx0, tx1;
    tx1 = -size - p.x;
    tx0 = size - p.x;
    dx1 = __fabsf(tx1);
    dx0 = __fabsf(tx0);
    ty1 = -size - p.y;
    ty0 = size - p.y;
    dy1 = __fabsf(ty1);
    dy0 = __fabsf(ty0);
    tz1 = -size - p.z;
    tz0 = size - p.z;
    dz1 = __fabsf(tz1);
    dz0 = __fabsf(tz0);
    f32 nearest = minOf(dx0, dx1);
    nearest = minOf(dy1, nearest);
    nearest = minOf(dy0, nearest);
    nearest = minOf(dz1, nearest);
    nearest = minOf(dz0, nearest);
    return nearest;
}

// a sprite particle's alpha by how near it is to the faces of the sprite's box (+-mLength on each axis; the
// position taken relative to the frame of the particle it belongs to when that one is a sprite of kind 2 that does
// not wrap): 255 beyond mfWrappingBoxAlphaBand * mLength from every face, fading to 0 at a face
int tequilaSpriteBoxFade(cTequilaSimpleSprite* sprite, sTequilaParticle* particle) {
    cTequilaSimpleSprite* box = 0;
    if (particle->mpListHolder && particle->mpListHolder->mpOwner && particle->mpListHolder->mpOwner->getType() == 2) {
        box = (cTequilaSimpleSprite*)particle->mpListHolder->mpOwner;
    }
    sVector4 local;
    if (box && !box->mLife) {
        psSubVec3(&local, &particle->mPosition, &particle->mpListHolder->mpFrame->mTranslation);
    } else {
        psCopyVec4(&local, &particle->mPosition);
    }
    f32 nearest = boxFaceDistance(local, sprite->mLength);
    f32 limit = sprite->mfWrappingBoxAlphaBand * sprite->mLength;
    if (nearest < limit) {
        return (int)(255.99f * nearest / limit);
    }
    return 0xFF;
}

void tequilaSpriteEmptyHook(void*) {}

// slot 30 of the simple sprite
void cTequilaSimpleSprite::drawParticles(int) {
    if (mpTexture) {
        tequilaSpriteEmptyHook(this);
    }
}

// the colour of one segment of a trail particle: its colour range (mpColourRange) at the segment's place along
// the trail (else white), the alpha faded over the second half of the segments (mFadeTail; times the strength) or by the
// particle's age over mFadePoint frames (mType), then applied to the rgb (blend 0, alpha then 0) or kept as the alpha
void tequilaTrailSegmentColour(cTequilaTrail* trail, int segment, sTequilaParticle* particle, u8* colour, f32 strength) {
    int count = *(int*)particle->mpUserData;
    if (trail->mpColourRange) {
        f32 segmentAsFloat = (f32)segment;
        tequilaColourRangeEvaluate((cTequilaColourRange*)trail->mpColourRange, colour, particle, segmentAsFloat / (f32)count);
    } else {
        *(u32*)colour = 0xFFFFFFFF;
    }
    int alpha;
    if (!trail->mType) {
        int half;
        if (!trail->mFadeTail || segment < (half = count / 2)) {
            alpha = 0xFF;
        } else {
            int faded = 0xFF - (segment - half) * 285 / half;
            if (faded < 0) {
                faded = 0;
            }
            alpha = (faded * (int)(255.0f * strength)) >> 8;
        }
    } else {
        f32 age = particle->mTimeLeft;
        if (age < -1.0f || age > trail->mFadePoint) {
            alpha = 0xFF;
        } else {
            alpha = (int)(255.0f * (age / trail->mFadePoint));
        }
    }
    alpha = (alpha * colour[3]) >> 8;
    if (tequilaNormalizeBlendMode(trail->mBlendMode) == 0) {
        f32 scale = alpha;
        psScaleColourRgbQ7(colour, scale);
        colour[3] = 0;
    } else {
        colour[3] = alpha;
    }
}

// a vector times a scalar
static inline void scale(void* v, f32 s) {
    psScaleVec3InPlace(v, s);
}

// tequilaVec3Normalise's steps as the trail's draw has them
static inline void normalise(void* v) {
    f32 lengthSquared = psLengthSq3(v);
    if (lengthSquared > 0.0f) {
        scale(v, invSqrt(lengthSquared));
    }
}

// d = a x b, the three components computed before any is stored (d may be a or b)
static inline void cross(sVector4* d, const sVector4* a, const sVector4* b) {
    f32 x = a->y * b->z - a->z * b->y;
    f32 y = a->z * b->x - a->x * b->z;
    f32 z = a->x * b->y - a->y * b->x;
    d->x = x;
    d->y = y;
    d->z = z;
}

// whether a and b have the same xyz
static inline int sameVec3(const sVector4* a, const sVector4* b) {
    int same = 0;
    if (a->x == b->x && a->y == b->y && a->z == b->z) {
        same = 1;
    }
    return same;
}

// the trail's segment ring (none without user data)
static inline sTequilaTrailSegment* trailSegmentsOf(const sTequilaParticle* particle) {
    if (!particle || !particle->mpUserData) {
        return 0;
    }
    return ((sTequilaTrailData*)particle->mpUserData)->mSegments;
}

// draws a trail particle as one strip: nothing unless it has two segments and its head segment is live and
// large enough on the screen (its widest width over the eye distance against the settings' 30, or 0.1 without them);
// the screen size also gives a step mask (2^n - 1, n up to 5) that thins the segments drawn; from the head back each
// live segment is joined to the one before by four vertices: both sides of the previous and of this segment (their
// side vector the cross of the trail and the view, or the stored direction, times the width tapering from mfStartWidth
// the head to mfWidth, and the age over mLife frames when mWidthWithLife), coloured by tequilaTrailSegmentColour, with u running from mfUStart
// to mfUEnd and v from the particle's cell; a gap in the trail restarts the strip by repeating a vertex
void cTequilaTrail::drawParticle(sTequilaParticle* particle) {
    sTequilaStripVertex vertex;
    sVector4 headPosition;
    sVector3 toEye;
    sVector4 previousPosition;
    sVector4 previousSide;
    sVector4 side;
    sVector4 position;
    sVector4 along;
    sVector4 view;
    sVector4 shift;
    sTequilaTrailSegment* segments;
    sTequilaTrailSegment* segment;
    sVector4* eye;
    int i, index, joined, previousIndex, drawn, last, mask, restart;
    if (!mpTexture) {
        return;
    }
    if (!particle->mpUserData) {
        return;
    }
    if (((sTequilaTrailData*)particle->mpUserData)->mCount < 2) {
        return;
    }
    eye = gParticleInterface->getCameraPosition();
    segments = trailSegmentsOf(particle);
    sTequilaTrailSegment* head = &segments[particle->mHeadIndex];
    f32 size;
    if (head->mActive) {
        headPosition = head->mPosition;
        f32 distanceSquared = psSubVec3LengthSqTail(&toEye, eye, &headPosition);
        f32 widest = mfWidth > mfStartWidth ? mfWidth : mfStartWidth;
        if (distanceSquared == 0.0f) {
            distanceSquared = 0.001f;
        }
        size = 102400.0f * (widest * widest / distanceSquared);
        if (size < (gTequilaDetailSettings.mEnabled ? 30.0f : 0.1f)) {
            return;
        }
    } else {
        return;
    }
    joined = 0;
    previousIndex = 0;
    previousSide = sZeroVec4Ribbon;
    index = particle->mStep;
    int steps = (int)(gTequilaDetailSettings.mScale / size);
    f32 previousWidth = 0.0f;
    if (steps > 5) {
        steps = 5;
    }
    drawn = 0;
    last = -1;
    mask = (1 << steps) - 1;
    f32 uStep;
    f32 u0;
    f32 u1;
    if (mTrailTile) {
        u0 = mfUStart;
        u1 = mfUEnd;
        uStep = 0.0f;
    } else {
        u0 = mfUStart;
        f32 spans = (f32)(((sTequilaTrailData*)particle->mpUserData)->mCount - 1);
        if (spans - 1.0f < 0.0f) {
            spans = 1.0f;
        }
        uStep = (mfUEnd - u0) / spans;
        u1 = uStep + u0;
    }
    int cell = (int)particle->mAnimFrame;
    f32 v0 = (f32)cell * mfInvYFrameNum;
    f32 v1 = (f32)(cell + 1) * mfInvYFrameNum;
    if (gParticleInterface->mbDrawParticleLists) {
        tequilaBeginDrawCall(mpTexture, 0, particle->mCount * 4 + 2);
    }
    sTequilaStripVertex* out = &vertex;
    for (i = 0; i < particle->mCount; i++) {
        segment = &segments[index];
        if (!segment->mActive) {
            psCopyVec4(&previousSide, &sZeroVec4Ribbon);
            joined = 0;
        } else if (!joined || i == particle->mCount - 1
                   || !segments[index == 0 ? particle->mCount - 1 : index - 1].mActive || !(index & mask)) {
            // a joined inner segment after an active one is drawn only on the step mask
            position = segment->mPosition;
            if (mType || i == 0 || mNumPoints < 4) {
                sTequilaFrame* frame = particle->mpFrame;
                if (frame) {
                    difference(&shift, frame->mMotion.mRender, &frame->mTranslation);
                    difference(&position, &position, &shift);
                }
            }
            if (!joined) {
                if (segment->mHasSide) {
                    psCopyVec4(&side, &segment->mSide);
                } else {
                    psCopyVec4(&side, &sZeroVec4Ribbon);
                }
            } else {
                restart = 0;
                if (previousIndex != last) {
                    if (drawn) {
                        tequilaAddStripVertex(mpTexture, out);
                    }
                    restart = 1;
                    drawn = 1;
                }
                last = i;
                if (segment->mHasSide) {
                    psCopyVec4(&side, &segment->mSide);
                } else {
                    psSubVec3(&along, &previousPosition, &segment->mPosition);
                    if (!mFlat) {
                        psSubVec3(&view, &segment->mPosition, eye);
                    } else {
                        setVector(&view, 0.0f, 0.0f, -1.0f, 0.0f);
                    }
                    cross(&side, &along, &view);
                    normalise(&side);
                }
                f32 t = (f32)i / (f32)(particle->mCount - 1);
                f32 width = segment->mfSize;
                width *= t * mfWidth + (1.0f - t) * mfStartWidth;
                if (mWidthWithLife) {
                    width *= particle->mTimeLeft / (f32)mLife;
                }
                psScaleVec3InPlace(&side, width);
                if (!mTaperStart && sameVec3(&previousSide, &sZeroVec4Ribbon)) {
                    psCopyVec4(&previousSide, &side);
                }
                tequilaTrailSegmentColour(this, previousIndex, particle, lockedCache()->mColour, previousWidth);
                f32 u = uStep * (f32)(i - 1);
                vertex.mColour = *(u32*)lockedCache()->mColour;
                vertex.mPosition[0] = previousPosition.x + previousSide.x;
                vertex.mPosition[1] = previousPosition.y + previousSide.y;
                vertex.mPosition[2] = previousPosition.z + previousSide.z;
                vertex.mUv[0] = u0 + u;
                vertex.mUv[1] = v0;
                tequilaAddStripVertex(mpTexture, out);
                if (restart) {
                    tequilaAddStripVertex(mpTexture, out);
                }
                vertex.mColour = *(u32*)lockedCache()->mColour;
                vertex.mPosition[0] = previousPosition.x - previousSide.x;
                vertex.mPosition[1] = previousPosition.y - previousSide.y;
                vertex.mPosition[2] = previousPosition.z - previousSide.z;
                vertex.mUv[0] = u0 + u;
                vertex.mUv[1] = v1;
                tequilaAddStripVertex(mpTexture, out);
                tequilaTrailSegmentColour(this, i, particle, lockedCache()->mColour, segment->mfSize);
                vertex.mColour = *(u32*)lockedCache()->mColour;
                vertex.mPosition[0] = position.x + side.x;
                vertex.mPosition[1] = position.y + side.y;
                vertex.mPosition[2] = position.z + side.z;
                vertex.mUv[0] = u1 + u;
                vertex.mUv[1] = v0;
                tequilaAddStripVertex(mpTexture, out);
                vertex.mColour = *(u32*)lockedCache()->mColour;
                vertex.mPosition[0] = position.x - side.x;
                vertex.mPosition[1] = position.y - side.y;
                vertex.mPosition[2] = position.z - side.z;
                vertex.mUv[0] = u1 + u;
                vertex.mUv[1] = v1;
                tequilaAddStripVertex(mpTexture, out);
            }
            psCopyVec4(&previousPosition, &position);
            previousIndex = i;
            joined = 1;
            psCopyVec4(&previousSide, &side);
            previousWidth = segment->mfSize;
        }
        if (--index < 0) {
            index = particle->mCount - 1;
        }
    }
    if (drawn) {
        tequilaAddStripVertex(mpTexture, out);
    }
    if (particle->mpFrame) {
        particle->mpFrame->mCount = 0;
    }
}

// a matrix row copied
static inline void copyRow(sVector4* dst, const sVector4* src) {
    psCopyVec4(dst, src);
}

// a point moved back by an offset
static inline void subInPlace(sVector4* a, const sVector4* b) {
    psSubVec3From(a, b);
}

// three rows as one object (copied float by float)
struct sTequilaRows {
    sVector4 mRow[3];
};

// draws a mesh particle: its model (the particle's mpLinked, else the node's) at the particle's place and rows
// when it is large enough on the screen (its size over the eye distance against 2); the model's own point turned by the
// rows is taken off the place for mAutoCentre, and a frame of reference turns (when it has rotation) and moves both.
void cTequilaMesh::drawParticle(sTequilaParticle* particle) {
    sTequilaRows axes;
    sTequilaRows passed;
    sVector4 position;
    sVector4 toEye;
    sVector4 at;
    sVector4 rotated;
    cTequilaModel* model = particle->mpLinked ? (cTequilaModel*)particle->mpLinked : mpMesh;
    if (!model) {
        return;
    }
    position = particle->mPosition;
    if (particle->mpFrame) {
        translate(&position, &particle->mpFrame->mTranslation);
    }
    sVector4* eye = gParticleInterface->getCameraPosition();
    f32 distanceSquared = psSubVec3LengthSqTail(&toEye, eye, &position);
    if (distanceSquared == 0.0f) {
        distanceSquared = 0.001f;
    }
    if (102400.0f * ((particle->mRadius * particle->mRadius) / distanceSquared) < 2.0f) {
        return;
    }
    at = particle->mPosition;
    copyRow(&axes.mRow[0], &particle->mRow[0]);
    copyRow(&axes.mRow[1], &particle->mRow[1]);
    copyRow(&axes.mRow[2], &particle->mRow[2]);
    if (mAutoCentre) {
        psDotRows3(&rotated, &axes, model->getCenter());
        subInPlace(&at, &rotated);
    }
    if (particle->mpFrame) {
        if (particle->mpFrame->mpRotationSet) {
            psDotRows3At16Store(&at, particle->mpFrame, &at);
            tequilaAxesMultiply((sTequilaAxes*)&axes, (const sTequilaAxes*)&axes,
                                (const sTequilaAxes*)particle->mpFrame->mRow);
        }
        sumVec3(&at, &at, particle->mpFrame->mMotion.mRender);
    }
    passed.mRow[0] = axes.mRow[0];
    passed.mRow[1] = axes.mRow[1];
    passed.mRow[2] = axes.mRow[2];
    model->draw(&at, (const sTequilaAxes*)&passed, particle);
}

// a parameter's value for a particle at a time: its driving node's, else its constant
static inline f32 paramAt(sTequilaParam* param, sTequilaParticle* particle, f32 time) {
    return param->mpNode ? tequilaEvaluateDrivenParam(param, particle, param->mpNode, time) : param->mfValue;
}

// draws a procedural mesh particle of kind 0, a tube: rings (mCylinderNumPtsAxial, fewer for a small or settings-limited one)
// up its height (mCylinderLength, from the centre when mCylinderCentre) with the radius mCylinderRadius2 times the profile mCylinderRadius along it,
// each of mCylinderNumPtsRadial sides round (the sine table), turned by the rows and moved to the centre, coloured by the colour
// ranges mpColourRange2 (at the particle's time) and mpColourRange (along it) and drawn ring to ring as strips; nothing outside the view
void tequilaDrawTube(cTequilaProcMesh* mesh, sTequilaParticle* particle, const sVector4* centre, const sVector4* rows) {
    sTequilaStripVertex* vertex;
    int rings;
    struct sEntry {
        f32 mSine;
        f32 mCosine;
    };
    sVector4 sphere;
    sVector4 toEye;
    sVector4 point;
    f32 life = mesh->mLife;
    f32 time = lifeFraction(life, particle->mTimeLeft);
    f32 height = paramAt(&mesh->mCylinderLength, particle, time);
    f32 radius = paramAt(&mesh->mCylinderRadius2, particle, time);
    f32 middle = paramAt(&mesh->mCylinderRadius, particle, 0.5f);
    f32 across = __fabsf(radius * middle);
    f32 along = __fabsf(height);
    f32 extent = 0.5f * (across + along);
    sphere.x = centre->x;
    sphere.y = centre->y;
    sphere.z = centre->z;
    sphere.w = extent;
    if (!frustumClassifySphere(&gCurrentView->mFrustum, &sphere)) {
        return;
    }
    sVector4* eye = gParticleInterface->getCameraPosition();
    f32 distanceSquared = psSubVec3LengthSqTail(&toEye, eye, centre);
    rings = mesh->mCylinderNumPtsAxial;
    int sides = mesh->mCylinderNumPtsRadial;
    if (distanceSquared == 0.0f) {
        distanceSquared = 0.001f;
    }
    sTequilaRenderSettings* settings = &gTequilaDetailSettings;
    f32 ratio = 102400.0f * ((extent * extent) / distanceSquared);
    if (settings->mEnabled) {
        rings = 4;
        sides = 4;
    } else if (ratio < settings->mBox.mCylinderLowDetailRatio) {
        if (rings > 4) {
            rings /= 3;
            if (rings < 4) {
                rings = 4;
            }
        }
        if (sides > 4) {
            sides /= 3;
            if (sides < 4) {
                sides = 4;
            }
        }
    } else if (ratio < settings->mBox.mCylinderMediumDetailRatio) {
        if (rings > 4) {
            rings /= 2;
            if (rings < 4) {
                rings = 4;
            }
        }
        if (sides > 4) {
            sides /= 2;
            if (sides < 4) {
                sides = 4;
            }
        }
    }
    f32 uScale = paramAt(&mesh->mTileU, particle, time);
    f32 vScale = paramAt(&mesh->mTileV, particle, time);
    f32 uOffset = paramAt(&mesh->mScrollU, particle, time);
    f32 vOffset = paramAt(&mesh->mScrollV, particle, time);
    if (mesh->mpColourRange2) {
        tequilaColourRangeEvaluate((cTequilaColourRange*)mesh->mpColourRange2, lockedCache()->mColour, particle, time);
    } else {
        *(u32*)lockedCache()->mColour = 0xFFFFFFFF;
    }
    int capacity = gParticleInterface->getStripVertexCapacity();
    sTequilaStripVertex* current = (sTequilaStripVertex*)gParticleInterface->mpStripVerticesA;
    sTequilaStripVertex* previous = (sTequilaStripVertex*)gParticleInterface->mpStripVerticesB;
    if (sides >= capacity - 1) {
        sides = capacity - 2;
    }
    f32 ringStep = 1.0f / (f32)(rings - 1);
    f32 sideStep = 1.0f / (f32)sides;
    int ring;
    int side;
    for (ring = 0; ring < rings; ring++) {
        f32 v = (f32)ring * ringStep;
        f32 y = height * v;
        if (mesh->mCylinderCentre) {
            y -= 0.5f * height;
        }
        f32 texV = v * vScale + vOffset;
        f32 around = radius * paramAt(&mesh->mCylinderRadius, particle, v);
        u32 colour;
        if (mesh->mpColourRange) {
            tequilaColourRangeEvaluate((cTequilaColourRange*)mesh->mpColourRange, lockedCache()->mParentColour, particle, v);
            psModulateColourQ7Late(lockedCache()->mParentColour, lockedCache()->mColour);
            lockedCache()->mParentColour[3] = 0xFF;
            colour = *(u32*)lockedCache()->mParentColour;
        } else {
            lockedCache()->mColour[3] = 0xFF;
            colour = *(u32*)lockedCache()->mColour;
        }
        for (side = 0; side < sides + 1; side++) {
            vertex = &current[side];
            f32 u = (f32)side * sideStep;
            sEntry* entry = &((sEntry*)((u8*)(0xE000 << 16) + 0xC00))[(u32)(81.48733f * (2.0f * (3.1415927f * u))) & 0x1FF];
            point.x = entry->mSine * around;
            point.y = y;
            f32 cosine = entry->mCosine;
            point.z = cosine * around;
            rotateByRows(&point, rows);
            translate(&point, centre);
            vertex->mPosition[0] = point.x;
            vertex->mPosition[1] = point.y;
            vertex->mPosition[2] = point.z;
            vertex->mUv[1] = u * uScale + uOffset;
            vertex->mUv[0] = texV;
            vertex->mColour = colour;
        }
        if (ring > 0) {
            tequilaBeginDrawCall(mesh->mpTexture, 0, (sides + 1) * 4 + 2);
            sTequilaStripVertex* below = previous;
            sTequilaStripVertex* above = current;
            for (int k = 0; k < sides + 1; k++) {
                if (k == 0) {
                    tequilaAddStripVertex(mesh->mpTexture, below);
                }
                tequilaAddStripVertex(mesh->mpTexture, below);
                tequilaAddStripVertex(mesh->mpTexture, above);
                if (k == sides) {
                    tequilaAddStripVertex(mesh->mpTexture, above);
                }
                below++;
                above++;
            }
        }
        sTequilaStripVertex* swap = current;
        current = previous;
        previous = swap;
    }
}

// draws a procedural mesh particle of kind 1, a sphere: rings (mSphereNumPtsAx) from latitude mSphereLatitudeStart to mSphereLatitudeEnd
// (degrees, from the south pole) and sides (mSphereNumPtsRad) from longitude mSphereLongitudeStart to mSphereLongitudeEnd, fewer for a small or
// settings-limited one, of the radius mSphereRadiusTime round the centre, turned by the rows, coloured by the colour ranges
// mpColourRange2 (at the particle's time) and mpColourRange (along the latitude) and drawn ring to ring as strips; nothing outside the
// view
void tequilaDrawSphere(cTequilaProcMesh* mesh, sTequilaParticle* particle, const sVector4* centre, const sVector4* rows) {
    sTequilaStripVertex* below;
    sTequilaStripVertex* above;
    sTequilaStripVertex* vertex;
    int side;
    struct sEntry {
        f32 mSine;
        f32 mCosine;
    };
    sVector4 toEye;
    sVector4 point;
    f32 life = mesh->mLife;
    f32 time = lifeFraction(life, particle->mTimeLeft);
    f32 radius = paramAt(&mesh->mSphereRadiusTime, particle, time);
    sLockedCache* cache = lockedCache();
    cache->mPoint[0] = centre->x;
    cache->mPoint[1] = centre->y;
    cache->mPoint[2] = centre->z;
    cache->mPoint[3] = radius;
    if (!frustumClassifySphere((const cFrustum*)&cache->pad_1CC8, (const sVector4*)cache->mPoint)) {
        return;
    }
    sVector4* eye = gParticleInterface->getCameraPosition();
    f32 distanceSquared = psSubVec3LengthSqTail(&toEye, eye, centre);
    int rings = mesh->mSphereNumPtsAx;
    int sides = mesh->mSphereNumPtsRad;
    if (distanceSquared == 0.0f) {
        distanceSquared = 0.001f;
    }
    sTequilaRenderSettings* settings = &gTequilaDetailSettings;
    f32 ratio = 102400.0f * ((radius * radius) / distanceSquared);
    if (settings->mEnabled) {
        rings = 4;
        sides = 4;
    } else if (ratio < settings->mBox.mSphereLowDetailRatio) {
        if (rings > 4) {
            rings /= 3;
            if (rings < 4) {
                rings = 4;
            }
        }
        if (sides > 4) {
            sides /= 3;
            if (sides < 4) {
                sides = 4;
            }
        }
    }
    if (ratio < settings->mBox.mSphereMediumDetailRatio) {
        if (rings > 4) {
            rings /= 2;
            if (rings < 4) {
                rings = 4;
            }
        }
        if (sides > 4) {
            sides /= 2;
            if (sides < 4) {
                sides = 4;
            }
        }
    }
    f32 ringStep = 1.0f / (f32)rings;
    f32 sideStep = 1.0f / (f32)sides;
    f32 longitudeStart;
    f32 latitude;
    f32 longitude;
    f32 latitudeStep;
    f32 longitudeStep;
    f32 texV;
    latitude = 0.017453292f * paramAt(&mesh->mSphereLatitudeStart, particle, time) - 1.5707964f;
    f32 latitudeEnd = 0.017453292f * paramAt(&mesh->mSphereLatitudeEnd, particle, time) - 1.5707964f;
    longitudeStart = 0.017453292f * paramAt(&mesh->mSphereLongitudeStart, particle, time);
    f32 longitudeEnd = 0.017453292f * paramAt(&mesh->mSphereLongitudeEnd, particle, time);
    latitudeStep = ringStep * (latitudeEnd - latitude);
    longitudeStep = sideStep * (longitudeEnd - longitudeStart);
    f32 uScale = paramAt(&mesh->mTileU, particle, time);
    f32 vScale = paramAt(&mesh->mTileV, particle, time);
    f32 uOffset = paramAt(&mesh->mScrollU, particle, time);
    f32 vOffset = paramAt(&mesh->mScrollV, particle, time);
    if (mesh->mpColourRange2) {
        tequilaColourRangeEvaluate((cTequilaColourRange*)mesh->mpColourRange2, lockedCache()->mColour, particle, time);
    } else {
        *(u32*)lockedCache()->mColour = 0xFFFFFFFF;
    }
    int capacity = gParticleInterface->getStripVertexCapacity();
    int ring;
    sTequilaStripVertex* current;
    sTequilaStripVertex* previous;
    current = (sTequilaStripVertex*)gParticleInterface->mpStripVerticesA;
    previous = (sTequilaStripVertex*)gParticleInterface->mpStripVerticesB;
    if (sides >= capacity - 1) {
        sides = capacity - 2;
    }
    for (ring = 0; ring < rings + 1; ring++) {
        f32 v = (f32)ring * ringStep;
        texV = v * vScale + vOffset;
        sEntry* band = &((sEntry*)((u8*)(0xE000 << 16) + 0xC00))[(u32)(81.48733f * latitude) & 0x1FF];
        f32 around;
        f32 height = radius * band->mSine;
        f32 cosine = band->mCosine;
        around = radius * cosine;
        u32 colour;
        if (mesh->mpColourRange) {
            tequilaColourRangeEvaluate((cTequilaColourRange*)mesh->mpColourRange, lockedCache()->mParentColour, particle, v);
            psModulateColourQ7Late(lockedCache()->mParentColour, lockedCache()->mColour);
            lockedCache()->mParentColour[3] = 0xFF;
            colour = *(u32*)lockedCache()->mParentColour;
        } else {
            lockedCache()->mColour[3] = 0xFF;
            colour = *(u32*)lockedCache()->mColour;
        }
        longitude = longitudeStart;
        for (side = 0; side < sides + 1; side++) {
            vertex = &current[side];
            f32 u = (f32)side * sideStep;
            sEntry* entry = &((sEntry*)((u8*)(0xE000 << 16) + 0xC00))[(u32)(81.48733f * longitude) & 0x1FF];
            longitude += longitudeStep;
            point.x = entry->mCosine * around;
            point.y = -entry->mSine * around;
            point.z = height;
            rotateByRows(&point, rows);
            translate(&point, centre);
            vertex->mPosition[0] = point.x;
            vertex->mPosition[1] = point.y;
            vertex->mPosition[2] = point.z;
            vertex->mUv[1] = u * uScale + uOffset;
            vertex->mUv[0] = texV;
            vertex->mColour = colour;
        }
        if (ring > 0) {
            sTequilaNodeList* list = mesh->mpTexture;
            below = previous;
            above = current;
            for (int k = 0; k < sides + 1; k++) {
                tequilaBeginDrawCall(list, 0, (sides + 1) * 4 + 2);
                if (k == 0) {
                    tequilaAddStripVertex(list, below);
                }
                tequilaAddStripVertex(list, below);
                tequilaAddStripVertex(list, above);
                if (k == sides) {
                    tequilaAddStripVertex(list, above);
                }
                below++;
                above++;
            }
        }
        latitude += latitudeStep;
        sTequilaStripVertex* swap = current;
        current = previous;
        previous = swap;
    }
}

}

// the locked cache's place and rows of a procedural mesh particle
static inline sVector4* cacheCentre() {
    return (sVector4*)lockedCache()->pad_1C30;
}

static inline sVector4* cacheRows() {
    return (sVector4*)lockedCache()->mSpriteAxes;
}

// the three rows in one inline
static inline void storeRows(sVector4* rows, const sVector4* src) {
    psCopyPairs(&rows[0].z, &rows[0].x, &src[0].z, &src[0].x);
    psCopyPairs(&rows[1].z, &rows[1].x, &src[1].z, &src[1].x);
    psCopyPairs(&rows[2].z, &rows[2].x, &src[2].z, &src[2].x);
}

// draws a procedural mesh particle: the effect's seed (gearRatio), the particle's place and rows into the locked
// cache (turned and moved by its frame of reference), then the mesh of its kind (mType: 0 a tube, 1 a sphere)
void cTequilaProcMesh::drawParticle(sTequilaParticle* particle) {
    if (!mpTexture) {
        return;
    }
    gTequilaRandomSeed = mSeed;
    psCopyPairs(&cacheCentre()->z, &cacheCentre()->x, &particle->mPosition.z, &particle->mPosition.x);
    storeRows(cacheRows(), particle->mRow);
    sTequilaFrame* frame = particle->mpFrame;
    if (frame) {
        if (frame->mpRotationSet) {
            psDotRows3StoreCz(cacheCentre(), frame->mRow, cacheCentre());
            tequilaAxesMultiply((sTequilaAxes*)cacheRows(), (const sTequilaAxes*)cacheRows(), (const sTequilaAxes*)frame->mRow);
        }
        psAddVec3ToPairsCz(cacheCentre(), (const sVector4*)frame->mMotion.mRender);
    }
    switch (mType) {
    case 0:
        tequilaDrawTube(this, particle, cacheCentre(), cacheRows());
        break;
    case 1:
        tequilaDrawSphere(this, particle, cacheCentre(), cacheRows());
        break;
    }
}

sVector4 sZeroVec4Ribbon(0.0f, 0.0f, 0.0f, 0.0f);
