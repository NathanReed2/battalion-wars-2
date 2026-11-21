// The engine core, second half: 2D vector helpers, the fade object list, the views ("Viewers") with their projection and
// screen mapping, the GX id counters and the effects state.
#include "game/version.h"
#include "game/sTexture.h"
#include "game/engine_core_calls.h"
#include "game/cViewer.h"
#include "game/cFlatDecal.h"
#include "game/cShoreEffectsState.h"
#include "game/cShoreGrids.h"
#include "game/cHeightField.h"
#include "game/cKeptDecal.h"
#include "game/cFrustum.h"
#include "game/sFreelistSlot.h"
#include "revolution/GX.h"
#include "revolution/MTX.h"
#include "game/sU8Color.h"
#include "game/sVector4.h"
#include "game/sPairVec4.h"
#include "game/cWorld.h"
#include "game/cMatrix4x4.h"
#include "game/net/sVec2.h"
#include "game/cGameFile.h"
#include "game/sprite_calls.h"
#include "game/sDrawFlags.h"
#include "game/sGraphicsState.h"
#include "game/msl_math_calls.h"
#include "game/cProbeHit.h"
#include "game/fastSqrt.h"
#include "game/sQuad.h"
#include "game/sVector2.h"
#include "game/physics_calls.h"
#include "game/collision_box_calls.h"
#include "game/sWaterHit.h"
#include "game/engine_unit_calls.h"
#include "game/cPhysicsObject.h"
#include "game/texture_layer_calls.h"
#include "game/cScreenCopyTarget.h"
#include "game/sVector3.h"
#include "game/cBezierDecal.h"
#include "game/cPlayerAim.h"
#include "game/cCamera.h"
#include "game/cRenderTarget.h"
#include "game/cBatchArrayPool.h"
#include "game/sHeapArena.h"
#include "game/drawState.h"
#include "game/video.h"
#include "game/cDestroyableObject.h"
#include "game/engineConstants.h"
#include "game/textureLayer.h"
#include "game/cCutsceneSkip.h"

extern u32 gRetracesPerFrame;                // frames per update
extern f32 gVideoFrameSeconds;                // seconds per frame
extern u32 gFrameCounter;                // frame counter
extern s32 gDrawLayerCount;                // number of draw layers
extern f32 gScreenSize[4];                 // the screen size (video)
u32 gRenderFlags = 0x8003;                // render flags: 0x8000 reflects objects
f32 gShoreTextureRepeat = 8.0f; // 8: the shore's texture repeat
// the height field's wave coefficients, defined in heightFieldWaves (read only here)
extern const f32 gWaterSimTimeStep;
extern const f32 gWaterSimCellSize;
extern const f32 gWaterSimDamping;
extern const f32 gWaterSimWaveSpeed;
extern const f32 gWaterSimNeighbourSkew;
extern const f32 gWaterSimNeighbourWeight;

// the GX id tables
s32 gTevStageIds[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
s32 gTexGenIds[8] = {0, 1, 2, 3, 4, 5, 6, 7};
s32 gIndTexStageIds[4] = {0, 1, 2, 3};
s32 gTexMtxIds[10] = {0x1E, 0x21, 0x24, 0x27, 0x2A, 0x2D, 0x30, 0x33, 0x36, 0x39};
s32 gPtTexMtxIds[20] = {0x40, 0x43, 0x46, 0x49, 0x4C, 0x4F, 0x52, 0x55, 0x58, 0x5B,
                        0x5E, 0x61, 0x64, 0x67, 0x6A, 0x6D, 0x70, 0x73, 0x76, 0x79};
s32 gIndTexMtxIds[4] = {1, 2, 3, 0};
s32 gTexMapIds[8] = {0, 1, 2, 3, 4, 5, 6, 7};

cShoreEffectsState gShoreEffectsState;
cShoreGrids gShoreGrids;
f32 gShoreGridPoints[466][3];                   // the shore grids' points: the 4 x 4 grid of the small patch, then the 20 x 20 grid of the large one
f32 gShoreGridTexCoords[466][2];                   // their texture coordinates

u8 gWideScreen;                          // wide screen
u8 gShoreFlatDepthFade;
extern cViewer* gCurrentView;
extern cFreelist* sViewerFreelist;
extern cHeightField* sShoreHeightField;
extern u32 sShoreSmallPatchIndexCount;
extern u16* sShoreSmallPatchIndices;
extern u32 sShoreLargePatchIndexCount;
extern u16* sShoreLargePatchIndices;
extern cWorld* gWorldInstance;
extern sTexture* gAlphaDistFadeRampTexture;              // the texture "AlphaDistFadeRamp" (drawState)

extern "C" {

void probeHitInit(cProbeHit* hit);                                      // cExplosion
sVector4* probeHitGetNormal(cProbeHit* hit);                            // cExplosion
void __ct__8sVector2Fv(sVector2* v);                                    // cGroundVehicleController
void effectsStateLoadScreenCopyMtx(cShoreEffectsState* state, Mtx m);
void DCTouchRange(void* addr, u32 nBytes);                             // OSCache.c

struct cProbeHitCut : cProbeHit {
    cProbeHitCut() : cProbeHit(kUnset) { initCut(); }
    void initCut() {
        psCopyVec4Pairs(mPosition, &gOrigin);
        mPosition.y = -1.0f;
        psCopyVec4(&mNormal, &gAxisY);
        psCutPad(this);
        cProbeHit* h = this;
        h->mCellX = 0;
        h->mCellZ = 0;
        h->mColour[0] = gProbeColour[0];
        h->mColour[1] = gProbeColour[1];
        h->mColour[2] = gProbeColour[2];
        h->mColour[3] = gProbeColour[3];
        h->mpObject = 0;
        h->mMask = 15;
        h->mFlags = 0;
    }
};

// a decal of sprite over quad: the ground under the quad's centre and its four corners (mask 3); 0 when one of
// them misses or the centre is on a surface with flag 0x10, else decalCreateWithFlatnessTest's result
int decalCreateOnGround(void* owner, cWorld* world, u32 sprite, const sQuad* quad, const void* colour, u8 flags) {
    cProbeHitCut hits[4];
    f32 x = 0.25f * (quad->mCorner[0].x + quad->mCorner[1].x + quad->mCorner[2].x + quad->mCorner[3].x);
    f32 z = 0.25f * (quad->mCorner[0].y + quad->mCorner[1].y + quad->mCorner[2].y + quad->mCorner[3].y);
    cProbeHit centre;
    f32 xz[2];
    xz[0] = x;
    xz[1] = z;
    centre.mMask = 3;
    worldProbeTerrainAt(world, xz, &centre);
    if (!centre.isHit() || (centre.mFlags & 0x10)) {
        return 0;
    }
    for (u32 i = 0; i < 4; i++) {
        hits[i].mMask = 3;
        worldProbeTerrainAt(world, &quad->mCorner[i].x, &hits[i]);
        if (!hits[i].isHit()) {
            return 0;
        }
    }
    return decalCreateIfFlat(owner, &centre, hits, colour, flags, world, sprite, quad, 0, 0, 0);
}

// a cProbeHit's room for its out-of-line constructor (probeHitInit)
struct sProbeHitRoom {
    u32 mWords[12];
};

// places a flat decal of sprite over quad on the ground hits of its centre and four corners: the decal goes
// down whole (decalCreate) unless the ground is too uneven, when places it piece by piece instead: a corner
// normal against the running product of the normals below 0.85, or the corners' and (for a long quad) four more points'
// heights along the mean normal spreading by more than the tolerance (0.5; for a quad over 2 across 0.05, or 0.3 for a)
int decalCreateIfFlat(void* owner, cProbeHit* centre, cProbeHit* corners, const void* colour, u8 flags, cWorld* world,
                u32 sprite, const sQuad* quad, u8 a, u8 b, u32 c) {
    sProbeHitRoom hitRoom;
    sWaterHit water;
    sProbeHitRoom hitRoom2;
    sWaterHit water2;
    sVector4 product;
    sVector4 normal;
    sVector4 middle;
    sVector4 point;
    sVec2 midA;
    sVec2 midB;
    sVector2 xz;
    sVec2 midC;
    sVec2 midD;
    sVector2 xz2;
    f32 base, low, high, diagonal, side, tolerance;
    vec4CopyByFloats(&product, probeHitGetNormal(centre));
    __ct__8sVector4Fv(&normal);
    __ct__8sVector4Fv(&middle);
    const sVec2* corner = (const sVec2*)quad->mCorner;
    sVec2 across = vec2Sub(&corner[0], &corner[2]);
    diagonal = vec2SquaredLength(&across);
    sVec2 along = vec2Sub(&corner[0], &corner[1]);
    side = vec2SquaredLength(&along);
    if (mathMax(diagonal, side) > 2.0f) {
        if (a) {
            tolerance = 0.3f;
        } else {
            tolerance = 0.05f;
        }
    } else {
        tolerance = 0.5f;
    }
    for (u32 i = 0; i < 4; i++) {
        sVector4* cornerNormal = probeHitGetNormal(&corners[i]);
        product.x *= cornerNormal->x;
        product.y *= cornerNormal->y;
        product.z *= cornerNormal->z;
        if (product.x + product.y + product.z < 0.85f) {
            return bezierDecalCreateOnGround(owner, world, sprite, quad, colour, flags);
        }
    }
    vec4Copy(&normal, probeHitGetNormal(centre));
    vec4Copy(&middle, probeHitGetPosition(centre));
    for (u32 i = 0; i < 4; i++) {
        vec3AddInPlace(&normal, probeHitGetNormal(&corners[i]));
        vec3AddInPlace(&middle, probeHitGetPosition(&corners[i]));
    }
    vec3Normalize(&normal);
    vec4ScaleInPlace(&middle, 0.2f);
    base = vec4DotXyz(&middle, &normal);
    high = vec4DotXyz(probeHitGetPosition(corners), &normal) - base;
    low = high;
    for (u32 i = 1; i < 4; i++) {
        f32 height = vec4DotXyz(probeHitGetPosition(&corners[i]), &normal) - base;
        low = mathMin(low, height);
        high = mathMax(high, height);
        if (high - low > tolerance) {
            return bezierDecalCreateOnGround(owner, world, sprite, quad, colour, flags);
        }
    }
    f32 limit = 4.0f;
    __ct__8sVector4Fv(&point);
    if (!a && diagonal > limit * limit) {
        vec2CopyShore(&midA, &vec2Scale(&vec2Add(&corner[0], &corner[1]), 0.5f));
        vec2CopyShore(&midB, &vec2Scale(&vec2Add(&corner[2], &corner[3]), 0.5f));
        __ct__8sVector2Fv(&xz);
        probeHitInit(((cProbeHit*)&hitRoom));
        ((cProbeHit*)&hitRoom)->setMask(1);
        vec4DefaultConstruct(&water.mPosition);
        vec2Copy((sVec2*)&xz, &vec2Add(&vec2Scale(&midA, 0.75f), &vec2Scale(&midB, 0.25f)));
        worldProbeTerrainAt(world, &xz.x, ((cProbeHit*)&hitRoom));
        waterFillHitAtPoint(world, (sVectorXZ*)&xz, &water);
        if (probeHitIsHit(((cProbeHit*)&hitRoom))) {
            if (probeHitGetPosition(((cProbeHit*)&hitRoom))->y < water.mPosition.y) {
                vec4Copy(&point, &water.mPosition);
            } else {
                vec4Copy(&point, probeHitGetPosition(((cProbeHit*)&hitRoom)));
            }
        }
        if (probeHitIsHit(((cProbeHit*)&hitRoom))) {
            f32 height = vec4DotXyz(&point, &normal) - base;
            low = mathMin(low, height);
            high = mathMax(high, height);
            if (high - low > tolerance) {
                return bezierDecalCreateOnGround(owner, world, sprite, quad, colour, flags);
            }
        }
        vec2Copy((sVec2*)&xz, &vec2Add(&vec2Scale(&midA, 0.25f), &vec2Scale(&midB, 0.75f)));
        worldProbeTerrainAt(world, &xz.x, ((cProbeHit*)&hitRoom));
        waterFillHitAtPoint(world, (sVectorXZ*)&xz, &water);
        if (probeHitIsHit(((cProbeHit*)&hitRoom))) {
            if (probeHitGetPosition(((cProbeHit*)&hitRoom))->y < water.mPosition.y) {
                vec4Copy(&point, &water.mPosition);
            } else {
                vec4Copy(&point, probeHitGetPosition(((cProbeHit*)&hitRoom)));
            }
        }
        if (probeHitIsHit(((cProbeHit*)&hitRoom))) {
            f32 height = vec4DotXyz(&point, &normal) - base;
            low = mathMin(low, height);
            high = mathMax(high, height);
            if (high - low > tolerance) {
                return bezierDecalCreateOnGround(owner, world, sprite, quad, colour, flags);
            }
        }
    }
    if (side > 2500.0f) {
        vec2CopyShore(&midC, &vec2Scale(&vec2Add(&corner[0], &corner[2]), 0.5f));
        vec2CopyShore(&midD, &vec2Scale(&vec2Add(&corner[1], &corner[3]), 0.5f));
        __ct__8sVector2Fv(&xz2);
        probeHitInit(((cProbeHit*)&hitRoom2));
        ((cProbeHit*)&hitRoom2)->setMask(1);
        vec4DefaultConstruct(&water2.mPosition);
        vec2Copy((sVec2*)&xz2, &vec2Add(&vec2Scale(&midC, 0.75f), &vec2Scale(&midD, 0.25f)));
        worldProbeTerrainAt(world, &xz2.x, ((cProbeHit*)&hitRoom2));
        waterFillHitAtPoint(world, (sVectorXZ*)&xz2, &water2);
        if (probeHitIsHit(((cProbeHit*)&hitRoom2))) {
            if (probeHitGetPosition(((cProbeHit*)&hitRoom2))->y < water2.mPosition.y) {
                vec4Copy(&point, &water2.mPosition);
            } else {
                vec4Copy(&point, probeHitGetPosition(((cProbeHit*)&hitRoom2)));
            }
        }
        if (probeHitIsHit(((cProbeHit*)&hitRoom2))) {
            f32 height = vec4DotXyz(&point, &normal) - base;
            low = mathMin(low, height);
            high = mathMax(high, height);
            if (high - low > tolerance) {
                return bezierDecalCreateOnGround(owner, world, sprite, quad, colour, flags);
            }
        }
        vec2Copy((sVec2*)&xz2, &vec2Add(&vec2Scale(&midC, 0.25f), &vec2Scale(&midD, 0.75f)));
        worldProbeTerrainAt(world, &xz2.x, ((cProbeHit*)&hitRoom2));
        waterFillHitAtPoint(world, (sVectorXZ*)&xz2, &water2);
        if (probeHitIsHit(((cProbeHit*)&hitRoom2))) {
            if (probeHitGetPosition(((cProbeHit*)&hitRoom2))->y < water2.mPosition.y) {
                vec4Copy(&point, &water2.mPosition);
            } else {
                vec4Copy(&point, probeHitGetPosition(((cProbeHit*)&hitRoom2)));
            }
        }
        if (probeHitIsHit(((cProbeHit*)&hitRoom2))) {
            f32 height = vec4DotXyz(&point, &normal) - base;
            low = mathMin(low, height);
            high = mathMax(high, height);
            if (high - low > tolerance) {
                return bezierDecalCreateOnGround(owner, world, sprite, quad, colour, flags);
            }
        }
    }
    return (int)decalCreate((u32)owner, sprite, (const sTextRect*)colour, flags, (const sDecalPoint*)corners,
                            (const sDecalPlane*)centre, b, c);
}

f32 vec2SquaredLength(const sVec2* v) {
    return v->x * v->x + v->y * v->y;
}

sVec2 vec2Scale(const sVec2* v, f32 s) {
    sVec2 result;
    result.x = v->x * s;
    result.y = v->y * s;
    return result;
}

sVec2 vec2Add(const sVec2* a, const sVec2* b) {
    sVec2 result;
    result.x = a->x + b->x;
    result.y = a->y + b->y;
    return result;
}

// copy
void vec2CopyShore(sVec2* to, const sVec2* from) {
    to->x = from->x;
    to->y = from->y;
}

// the cross product of two vectors passed by value (w from a)
static inline sVector4 crossOf(const sPairVec4& a, const sPairVec4& b) {
    sVector4 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    result.w = a.w;
    return result;
}

// a decal of sprite on the four points corners (their xz the quad): hits at the points and at their middle
// (flags 3), with the given normals (four corners, then the middle) or the plane's normal through points 2, 3 and 0;
// placed whole (decalCreate) when flat, else through the flatness test
// the plane normal: across / along built from psSub3's results, w read from hits[2]
struct cProbeHitPointCut : cProbeHit {
    cProbeHitPointCut() : cProbeHit(kUnset) { initCut(); }
    static void copyWhole(sVector4* dst, const sVector4* src) { psCopyVec4(dst, src); }
    void setPosition(const sVector4* p) { copyWhole(&mPosition, p); }
    void initCut() {
        psCopyVec4Pairs(mPosition, &gOrigin);
        mPosition.y = -1.0f;
        psCutPad(this);
        psCopyVec4(&mNormal, &gAxisY);
        cProbeHit* h = this;
        h->mCellX = 0;
        h->mCellZ = 0;
        h->mColour[0] = gProbeColour[0];
        h->mColour[1] = gProbeColour[1];
        h->mColour[2] = gProbeColour[2];
        h->mColour[3] = gProbeColour[3];
        h->mpObject = 0;
        h->mMask = 15;
        h->mFlags = 0;
    }
};

cKeptDecal* decalCreateOnPoints(void* owner, cWorld* world, u16 sprite, const sMatrix* corners, const f32* uv, u8 flags,
                    const sVector4* normals, u8 lifted, u8 flat, u8 b, u32 c) {
    cProbeHitPointCut hits[4];
    cProbeHit centre;
    sVector2 quad[4];
    hits[2].setPosition(&corners->mRow[2]);
    hits[3].setPosition(&corners->mRow[3]);
    hits[0].setPosition(&corners->mRow[0]);
    hits[1].setPosition(&corners->mRow[1]);
    centre.mPosition.x = 0.25f * (corners->mRow[0].x + corners->mRow[1].x + corners->mRow[2].x + corners->mRow[3].x);
    centre.mPosition.y = 0.25f * (corners->mRow[0].y + corners->mRow[1].y + corners->mRow[2].y + corners->mRow[3].y);
    centre.mPosition.z = 0.25f * (corners->mRow[0].z + corners->mRow[1].z + corners->mRow[2].z + corners->mRow[3].z);
    if (normals) {
        psCopyVec4(&hits[0].mNormal, &normals[0]);
        psCopyVec4(&hits[1].mNormal, &normals[1]);
        psCopyVec4(&hits[2].mNormal, &normals[2]);
        psCopyVec4(&hits[3].mNormal, &normals[3]);
        psCopyVec4(&centre.mNormal, &normals[4]);
    } else {
        sPairVec4 across = psSub3(hits[2].mPosition, hits[3].mPosition);
        sPairVec4 along = psSub3(hits[2].mPosition, hits[0].mPosition);
        copyPairs(&centre.mNormal, crossOf(across, along));
        f32 length = vecLength(&centre.mNormal);
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            centre.mNormal.x *= inverse;
            centre.mNormal.y *= inverse;
            centre.mNormal.z *= inverse;
        } else {
            centre.mNormal.x = centre.mNormal.y = centre.mNormal.z = 0.0f;
        }
        psCopyVec4(&hits[2].mNormal, &centre.mNormal);
        psCopyVec4(&hits[3].mNormal, &centre.mNormal);
        psCopyVec4(&hits[0].mNormal, &centre.mNormal);
        psCopyVec4(&hits[1].mNormal, &centre.mNormal);
    }
    centre.mFlags |= 3;
    hits[2].mFlags |= 3;
    hits[3].mFlags |= 3;
    hits[0].mFlags |= 3;
    hits[1].mFlags |= 3;
    for (int i = 0; i < 4; i++) {
        quad[i].x = corners->mRow[i].x;
        quad[i].y = corners->mRow[i].z;
    }
    if (flat) {
        return (cKeptDecal*)decalCreate((u32)owner, sprite, (const sTextRect*)uv, flags, (const sDecalPoint*)hits,
                                    (const sDecalPlane*)&centre, b, c);
    }
    return (cKeptDecal*)decalCreateIfFlat(owner, &centre, hits, uv, flags, world, sprite, (const sQuad*)quad, lifted, b, c);
}

void decalListPushFront(cFlatDecal* decal, cFlatDecal** head, cFlatDecal** tail) {
    decal->mpNext = *head;
    decal->mpPrev = 0;
    if (*head) {
        (*head)->mpPrev = decal;
    }
    *head = decal;
    if (!*tail) {
        *tail = decal;
    }
}

void linkedListUnlinkNode(cDecal* decal, void* headSlot, void* tailSlot) {
    cDecal** head = (cDecal**)headSlot;
    cDecal** tail = (cDecal**)tailSlot;
    int position = (*head == decal) | ((*tail == decal) << 1);
    switch (position) {
    case 0:
    default:
        decal->mpPrev->mpNext = decal->mpNext;
        decal->mpNext->mpPrev = decal->mpPrev;
        break;
    case 2: {
        cDecal* previous = decal->mpPrev;
        *tail = previous;
        previous->mpNext = 0;
        break;
    }
    case 1: {
        cDecal* next = decal->mpNext;
        *head = next;
        next->mpPrev = 0;
        break;
    }
    case 3:
        *head = 0;
        *tail = 0;
        break;
    }
    decal->mpNext = 0;
    decal->mpPrev = 0;
}

int decalSetColourOfOwner(cKeptDecal* decal, void* owner, const u8* colour) {
    if (decal->mpOwner == owner) {
        f32 rate = gVideoFrameSeconds * (f32)gRetracesPerFrame;
        f32 elapsed = (f32)(gFrameCounter - decal->mStamp);
        f32 seconds = elapsed * rate;
        decal->mColour = *(const sU8Color*)colour;
        if (!decal->mTimed || seconds < decal->mFadeStart) {
            decal->setColour(colour);
        }
        return 1;
    }
    return 0;
}

int decalStartTimedColour(cKeptDecal* decal, void* owner, const f32* range) {
    if (decal->mpOwner == owner) {
        decal->mStamp = gFrameCounter;
        decal->mTimed = 1;
        decal->mFadeStart = range[0];
        decal->mFadeEnd = range[1];
        return 1;
    }
    return 0;
}

}

// operator new / delete of the "Viewers" freelist
void* cViewer::operator new(u32) {
    return freelistTake(sViewerFreelist, 0);
}

void cViewer::operator delete(void* view) {
    freelistRelease(sViewerFreelist, view);
}

extern "C" {

cFreelist* viewGetFreelist() {
    return sViewerFreelist;
}

// the zero guard as a ternary
void rangeComputeScaleOffset(const f32* from, const f32* to, f32* scale, f32* offset) {
    f32 range = from[1] - from[0];
    range = range == 0.0f ? 1e-10f : range;
    f32 factor = (to[1] - to[0]) / range;
    *scale = factor;
    *offset = -from[0] * factor + to[0];
}

// the plane facing back along the view's forward axis through the point distance ahead of its position:
// the normal, normalised (0 under 1e-6), and w = normal . point
void viewGetPlaneAhead(cViewer* view, sVector4* plane, f32 distance) {
    sVector4 at;
    const sVector4* frame = (const sVector4*)((u8*)view + 0x2E0);
    sVector4 normal = psNeg3Pairs(frame[0]);
    psCopyVec4(plane, &normal);
    plane->w = 1.0f;
    f32 length = psSqrtNewton(psLengthSq3(plane));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        plane->x *= inverse;
        plane->y *= inverse;
        plane->z *= inverse;
    } else {
        plane->z = 0.0f;
        plane->y = 0.0f;
        plane->x = 0.0f;
    }
    sVector4 point = psAdd3(frame[1], psScale4(frame[0], distance));
    psCopyVec4(&at, &point);
    plane->w = psDot3(plane, &at);
}

void matrixMultiply(cMatrix4x4* out, const cMatrix4x4* a, const cMatrix4x4* b);

// the view's projection: the screen scales (mFovTangent: the half-angle tangent of the field of view mFieldOfView over the
// view's scale, on a 16:9 TV widened by 4/3 to 16:9, and by 640 / the TV's width for mbScaleToTvWidth), the zoom, the screen matrix
// (mScreenMatrix) with its depth range, the projection (perspective from mFovTangent and the near / far planes mNearClip / mFarClip,
// the GX copy with mGXFarClip; or the orthographic volume) and its transpose (mProjection), the scaled screen matrix (mScaledScreenMatrix)
// and the fog and water depth ranges
void viewUpdateProjection(cViewer* view) {
    f32 screen;
    f32 nearZ;
    static sVector2 sDepthRange(-1.0f, 1.0f);
    static sVector2 sFogRange(255.0f, 0.0f);
    static sVector2 sNearRange(1.0f, 0.0f);
    sVec2 to;
    sVec2 from;
    sVec2 limits;
    sVec2 size;
    f32 scale;
    f32 offset;
    f32 factor;
    if (view->mbScaleToTvWidth) {
        factor = 640.0f / (f32)gRenderMode->viWidth;
    } else {
        factor = 1.0f;
    }
    factor *= 1.1111112f;
    f32 wide = 1.7777778f;
    f32 normal;
    f32 aspect = gScreenSizeCopy[0] / gScreenSizeCopy[1];
    normal = 1.3333334f;
    f32 scaleX = view->mScaleX;
    screen = scaleX * factor;
    f32 tv = videoGetWideScreen() ? wide : normal;
    memset(view->mScaledScreenMatrix, 0, sizeof(view->mScaledScreenMatrix));
    memset(view->mScreenMatrix, 0, sizeof(view->mScreenMatrix));
    f32 tangent = (f32)tan(0.5f * view->mFieldOfView);
    view->mFovTangent[0] = (tv / normal) * tangent / screen;
    view->mFovTangent[1] = tangent / (view->mScaleY * normal);
    size = view->mSize;
    f32 half = 0.5f * size.x / tangent;
    view->mFovTangent[2] = view->mFovTangent[0] * (size.x / size.x);
    view->mFovTangent[3] = view->mFovTangent[1] * (size.y / size.y);
    view->mRadiusScaleX = half * screen / (tv / normal);
    view->mRadiusScaleY = view->mScaleY * (half * (normal / aspect));
    viewSetZoom(view, viewZoomFromFov(view, view->mFieldOfView));
    from.x = 1.0f / view->mNearClip;
    from.y = 1.0f / view->mFarClip;
    to.y = 1.0f;
    to.x = (f32)(u32)gDrawLayerCount;
    rangeComputeScaleOffset(&from.x, &to.x, &scale, &offset);
    f32 one = 1.0f;
    view->mScreenMatrix[0][0] = view->mRadiusScaleX;
    view->mScreenMatrix[2][0] = 2048.0f;
    view->mScreenMatrix[1][1] = -view->mRadiusScaleY;
    view->mScreenMatrix[2][1] = 2048.0f;
    view->mScreenMatrix[2][2] = offset;
    view->mScreenMatrix[3][2] = scale;
    view->mScreenMatrix[2][3] = one;
    view->mScreenMatrix[3][3] = 0.0f;
    view->mScreenExtent[0] = 2048.0f;
    view->mScreenExtent[1] = 2048.0f;
    view->mDepthScale = scale;
    view->mFogScale = 0.0f;
    view->mFogExtent[0] = 2048.0f;
    view->mFogExtent[1] = 2048.0f;
    view->mDepthBias = offset;
    view->mFogOffset = 0.0f;
    psSetIdentity44Keep(view->mProjectionTransposed, one);
    if (view->mPerspective) {
        f32 gxFar = view->mGXFarClip;
        nearZ = view->mNearClip;
        f32 gxq = nearZ / (gxFar - nearZ);
        f32 gxDepth = -gxq;
        view->mProjectionTransposed[0][0] = -1.0f / view->mFovTangent[0];
        view->mProjectionTransposed[1][1] = one / view->mFovTangent[1];
        view->mProjectionTransposed[2][2] = gxDepth;
        view->mProjectionTransposed[2][3] = -1.0f;
        view->mProjectionTransposed[3][2] = gxDepth * gxFar;
        view->mProjectionTransposed[3][3] = 0.0f;
        view->mGXProjection[0][0] = view->mProjectionTransposed[0][0];
        view->mGXProjection[0][1] = view->mProjectionTransposed[1][0];
        view->mGXProjection[0][2] = view->mProjectionTransposed[2][0];
        view->mGXProjection[0][3] = view->mProjectionTransposed[3][0];
        view->mGXProjection[1][0] = view->mProjectionTransposed[0][1];
        view->mGXProjection[1][1] = view->mProjectionTransposed[1][1];
        view->mGXProjection[1][2] = view->mProjectionTransposed[2][1];
        view->mGXProjection[1][3] = view->mProjectionTransposed[3][1];
        view->mGXProjection[2][0] = view->mProjectionTransposed[0][2];
        view->mGXProjection[2][1] = view->mProjectionTransposed[1][2];
        view->mGXProjection[2][2] = view->mProjectionTransposed[2][2];
        view->mGXProjection[2][3] = view->mProjectionTransposed[3][2];
        view->mGXProjection[3][0] = view->mProjectionTransposed[0][3];
        view->mGXProjection[3][1] = view->mProjectionTransposed[1][3];
        view->mGXProjection[3][2] = view->mProjectionTransposed[2][3];
        view->mGXProjection[3][3] = view->mProjectionTransposed[3][3];
        view->mProjectionTransposed[0][0] = -1.0f / view->mFovTangent[0];
        view->mProjectionTransposed[1][1] = one / view->mFovTangent[1];
        view->mProjectionTransposed[2][2] = -(nearZ / (view->getFarClip() - nearZ));
        view->mProjectionTransposed[2][3] = -1.0f;
        view->mProjectionTransposed[3][2] = -(nearZ / (view->getFarClip() - nearZ)) * view->getFarClip();
        view->mProjectionTransposed[3][3] = 0.0f;
        view->mProjection[0][0] = view->mProjectionTransposed[0][0];
        view->mProjection[0][1] = view->mProjectionTransposed[1][0];
        view->mProjection[0][2] = view->mProjectionTransposed[2][0];
        view->mProjection[0][3] = view->mProjectionTransposed[3][0];
        view->mProjection[1][0] = view->mProjectionTransposed[0][1];
        view->mProjection[1][1] = view->mProjectionTransposed[1][1];
        view->mProjection[1][2] = view->mProjectionTransposed[2][1];
        view->mProjection[1][3] = view->mProjectionTransposed[3][1];
        view->mProjection[2][0] = view->mProjectionTransposed[0][2];
        view->mProjection[2][1] = view->mProjectionTransposed[1][2];
        view->mProjection[2][2] = view->mProjectionTransposed[2][2];
        view->mProjection[2][3] = view->mProjectionTransposed[3][2];
        view->mProjection[3][0] = view->mProjectionTransposed[0][3];
        view->mProjection[3][1] = view->mProjectionTransposed[1][3];
        view->mProjection[3][2] = view->mProjectionTransposed[2][3];
        view->mProjection[3][3] = view->mProjectionTransposed[3][3];
    } else {
        C_MTXOrtho(view->mProjection, view->mOrtho[0], view->mOrtho[1], view->mOrtho[2], view->mOrtho[3],
                   view->mOrtho[4], view->mOrtho[5]);
        memcpy(view->mGXProjection, view->mProjection, sizeof(view->mProjection));
        view->mProjectionTransposed[0][0] = view->mProjection[0][0];
        view->mProjectionTransposed[1][0] = view->mProjection[0][1];
        view->mProjectionTransposed[2][0] = view->mProjection[0][2];
        view->mProjectionTransposed[3][0] = view->mProjection[0][3];
        view->mProjectionTransposed[0][1] = view->mProjection[1][0];
        view->mProjectionTransposed[1][1] = view->mProjection[1][1];
        view->mProjectionTransposed[2][1] = view->mProjection[1][2];
        view->mProjectionTransposed[3][1] = view->mProjection[1][3];
        view->mProjectionTransposed[0][2] = view->mProjection[2][0];
        view->mProjectionTransposed[1][2] = view->mProjection[2][1];
        view->mProjectionTransposed[2][2] = view->mProjection[2][2];
        view->mProjectionTransposed[3][2] = view->mProjection[2][3];
        view->mProjectionTransposed[0][3] = view->mProjection[3][0];
        view->mProjectionTransposed[1][3] = view->mProjection[3][1];
        view->mProjectionTransposed[2][3] = view->mProjection[3][2];
        view->mProjectionTransposed[3][3] = view->mProjection[3][3];
    }
    rangeComputeScaleOffset(&view->mNearClip, &sDepthRange.x, &scale, &offset);
    f32 screenX = 0.00048828125f * view->mScreenMatrix[0][0];
    f32 screenY = 0.00048828125f * view->mScreenMatrix[1][1];
    view->mScaledScreenMatrix[0][0] = screenX;
    view->mScaledScreenMatrix[1][1] = screenY;
    view->mScaledScreenMatrix[2][2] = scale;
    view->mScaledScreenMatrix[3][2] = offset;
    view->mScaledScreenMatrix[2][3] = 1.0f;
    view->mScaledScreenMatrix[3][3] = 0.0f;
    view->mScreenScaleX = screenX;
    view->mScreenScaleY = -screenY;
    limits.x = view->mAlphaDistance;
    f32 farLimit = view->mFarClip - 24.0f;
    f32 nearLimit = 1.0f + view->mAlphaDistance;
    f32 nearLimitMinusFarLimit = nearLimit - farLimit;
    limits.y = nearLimitMinusFarLimit >= 0.0f ? nearLimit : farLimit;
    rangeComputeScaleOffset(&limits.x, &sNearRange.x, &view->mFarRangeScale, &view->mFarRangeOffset);
    limits.x = view->mFogStart;
    limits.y = view->mFogEnd;
    rangeComputeScaleOffset(&limits.x, &sFogRange.x, &view->mFogScale, &view->mFogOffset);
}

cViewer* gCurrentView;                 // the current view
cFreelist* sViewerFreelist;                    // "Viewers"
cHeightField* sShoreHeightField;
u32 sShoreSmallPatchIndexCount;                           // the index count of the small shore patch (3 steps)
u16* sShoreSmallPatchIndices;                          // its strip indices
u32 sShoreLargePatchIndexCount;                           // the large patch's (19 steps)
u16* sShoreLargePatchIndices;

// the matrices that follow the attach point: the camera matrix (the attach axes as columns, the position
// taken back through them as row 3), its products, its third column, both frustums, the near
// and fog planes, the texture matrix of the attach axes at half scale, and the two water texture matrices
void viewUpdateAttachMatrices(cViewer* view) {
    f32 (*camera)[4] = view->mCameraMatrix;
    camera[0][0] = view->mAttach.mRight.x;
    camera[0][1] = view->mAttach.mUp.x;
    camera[0][2] = view->mAttach.mForward.x;
    camera[0][3] = 0.0f;
    camera[1][0] = view->mAttach.mRight.y;
    camera[1][1] = view->mAttach.mUp.y;
    camera[1][2] = view->mAttach.mForward.y;
    camera[1][3] = 0.0f;
    camera[2][0] = view->mAttach.mRight.z;
    camera[2][1] = view->mAttach.mUp.z;
    camera[2][2] = view->mAttach.mForward.z;
    camera[2][3] = 0.0f;
    f32 z = psXformDirXyRowsZ(camera[3], &view->mAttach.mPosition, camera);
    camera[3][3] = view->mAttach.mPosition.w;
    camera[3][0] = -camera[3][0];
    camera[3][1] = -camera[3][1];
    camera[3][2] = -z;
    matrixMultiply((cMatrix4x4*)((u8*)view + 0xC0), (cMatrix4x4*)view, (cMatrix4x4*)((u8*)view + 0x40));
    matrixMultiply((cMatrix4x4*)((u8*)view + 0x100), (cMatrix4x4*)view, (cMatrix4x4*)((u8*)view + 0x80));
    view->mDepthPlane[0] = camera[0][2];
    view->mDepthPlane[1] = camera[1][2];
    view->mDepthPlane[2] = camera[2][2];
    view->mDepthPlane[3] = camera[3][2];
    f32 water = gWorldInstance ? gWorldInstance->mWaterLevel : 0.0f;
    frustumBuildFromCamera(&view->mFrustum, (cMatrix4x4*)&view->mAttach, &view->mNearClip, view->mFovTangent,
                           view->mbMirroredAtWater, water);
    frustumBuildFromCamera(&view->mFrustum2, (cMatrix4x4*)&view->mAttach, &view->mNearClip, view->mFovTangent,
                           view->mbMirroredAtWater, water);
    viewGetPlaneAhead(view, (sVector4*)((u8*)view + 0x550), view->mFogStart);
    viewGetPlaneAhead(view, (sVector4*)view->mPlane, view->mAlphaDistance);
    sVector4* texture = (sVector4*)((u8*)view + 0x270);
    sVector4 right = psScale4XyFirst(view->mAttach.mRight, 0.5f);
    sVector4 up = psScale4(view->mAttach.mUp, 0.5f);
    sVector4 forward = psScale4XyFirst(view->mAttach.mForward, 0.5f);
    psCopyVec4(&texture[0], &right);
    psCopyVec4(&texture[1], &up);
    psCopyVec4(&texture[2], &forward);
    texture[3].x = 0.5f;
    texture[3].y = 0.5f;
    texture[3].z = 0.0f;
    texture[3].w = 1.0f;
    viewSetWaterTexMatrix(view, 0x76);
    waterLoadSurfaceTexMtx(view, 0x73);
}

void viewSetPerspective(cViewer* view, u8 perspective) {
    view->mPerspective = perspective;
}

void viewSetOrthographicVolume(cViewer* view, const f32* volume) {
    view->mOrtho[0] = volume[0];
    view->mOrtho[1] = volume[1];
    view->mOrtho[2] = volume[2];
    view->mOrtho[3] = volume[3];
    view->mOrtho[4] = volume[4];
    view->mOrtho[5] = volume[5];
    viewSetPerspective(view, 0);
}

// makes the view GX's: the viewport and scissor, the fog, the camera matrix looking along the attach point's
// forward axis (mirrored about the water level for the reflection pass), the projection, and the lights again
// the water level read into a local before the product
void viewApplyToGX(cViewer* view) {
    GXSetViewport(view->mViewportX, view->mViewportY, view->mWidth, view->mHeight, 0.0f, 1.0f);
    GXSetScissor(view->mViewportX, view->mViewportY, view->mScissorWidth, view->mScissorHeight);
    drawStateSetFogMode(1);
    Vec up;
    Vec position;
    Vec forward;
    Vec target;
    up.x = view->mAttach.mUp.x;
    position.x = view->mAttach.mPosition.x;
    forward.x = view->mAttach.mForward.x;
    up.y = view->mAttach.mUp.y;
    position.y = view->mAttach.mPosition.y;
    forward.y = view->mAttach.mForward.y;
    up.z = view->mAttach.mUp.z;
    position.z = view->mAttach.mPosition.z;
    forward.z = view->mAttach.mForward.z;
    target.x = position.x + forward.x;
    target.y = position.y + forward.y;
    target.z = position.z + forward.z;
    C_MTXLookAt(view->mViewMatrix, &position, &up, &target);
    if (view->mbMirroredAtWater == 1) {
        Mtx m;
        f32 level = gWorldInstance->mWaterLevel;
    PSMTXTrans(m, 0.0f, 2.0f * level, 0.0f);
        PSMTXConcat(view->mViewMatrix, m, view->mViewMatrix);
        PSMTXScale(m, 1.0f, -1.0f, 1.0f);
        PSMTXConcat(view->mViewMatrix, m, view->mViewMatrix);
    }
    viewSetGXProjection(view);
    lightsMarkPositionDirty();
}

void viewSetGXProjection(cViewer* view) {
    if (view->mPerspective) {
        GXSetProjection(view->mGXProjection, GX_PERSPECTIVE);
    } else {
        GXSetProjection(view->mGXProjection, GX_ORTHOGRAPHIC);
    }
}

void viewUpdateMatrices(cViewer* view) {
    viewUpdateProjection(view);
    viewUpdateAttachMatrices(view);
}

void viewZoomTakeMin(cViewer* view, f32 zoom) {
    if (view->mZoom > zoom) {
        viewSetZoom(view, zoom);
    }
}

f32 viewZoomFromFov(cViewer*, f32 fov) {
    f32 half = (f32)tan(0.5f * fov);
    return (f32)tan(0.5235988f) / half;
}

void viewSetZoom(cViewer* view, f32 zoom) {
    view->mZoom = zoom;
    view->mZoomInverse = 1.0f / zoom;
}

void viewMakeCurrent(cViewer* view) {
    viewUpdateProjection(view);
    viewUpdateAttachMatrices(view);
    gCurrentView = view;
    viewApplyToGX(view);
}

void viewClearCurrent(cViewer*) {
    gCurrentView = 0;
}

extern u8 gColourUpdateEnabled;                     // the colour update last set (gxSetColorUpdateCached)
extern u8 gAlphaUpdateCached;               // the alpha update last set

// clears the view's rectangle to colour (kept as its clear colour) by a 2D fill with depth, alpha test and blend
// off and every channel written, then puts the draw state back; layout maps the x edges to the layout's
void viewClearRect(cViewer* view, const u8* colour, int, int layout) {
    view->mClearColour[0] = colour[0];
    view->mClearColour[1] = colour[1];
    view->mClearColour[2] = colour[2];
    view->mClearColour[3] = colour[3];
    bool depthTest = gDrawFlags.mFlag6;
    bool depthUpdate = gDrawFlags.mFlag7;
    u8 colourUpdate;
    u8 alphaUpdate;
    int alphaTest = gAlphaTestMode;
    u8 alphaFunction = gAlphaCompareReference;
    colourUpdate = gColourUpdateEnabled;
    alphaUpdate = gAlphaUpdateCached;
    u16 blend = gGraphicsState.mBlendMode;
    u16 type = blend & 3;
    u16 source = (blend >> 2) & 7;
    u16 destination = (blend >> 5) & 7;
    u16 logicOp = (blend >> 8) & 0xF;
    drawStateSetDepthTest(0);
    drawStateSetDepthUpdate(0);
    if (gAlphaTestMode || gAlphaCompareReference) {
        gxSetAlphaCompareMode(0, 0);
    }
    drawStateSetBlendMode(4);
    gxSetColorUpdateCached(1);
    gxSetAlphaUpdateCached(1);
    if (gGraphicsState.mDstAlphaEnable || gGraphicsState.mDstAlpha) {
        gGraphicsState.mDstAlphaEnable = 0;
        gGraphicsState.mDstAlpha = 0;
        GXSetDstAlpha(GX_FALSE, 0);
    }
    s16 topLeft[2];
    s16 bottomRight[2];
    topLeft[0] = view->mViewportX;
    topLeft[1] = view->mViewportY;
    bottomRight[0] = topLeft[0] + (s16)view->mScissorWidth;
    bottomRight[1] = topLeft[1] + (s16)view->mScissorHeight;
    if (layout) {
        topLeft[0] = videoScreenXToLayoutX(topLeft[0]);
        bottomRight[0] = 0.5f + videoScreenXToLayoutX(bottomRight[0]);
    }
    draw2dFillRect(topLeft, bottomRight, 1, colour);
    drawStateSetDepthTest(depthTest);
    drawStateSetDepthUpdate(depthUpdate);
    if (alphaTest != gAlphaTestMode || gAlphaCompareReference != alphaFunction) {
        gxSetAlphaCompareMode(alphaTest, alphaFunction);
    }
    u16 key = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != key) {
        gGraphicsState.mBlendMode = key;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
    gxSetColorUpdateCached(colourUpdate);
    gxSetAlphaUpdateCached(alphaUpdate);
}

void viewSetClearColour(cViewer* view, const void* colour) {
    gxInvalidateCaches();
    GXColor clear = *(const GXColor*)colour;
    view->mClearColour[0] = clear.r;
    view->mClearColour[1] = clear.g;
    view->mClearColour[2] = clear.b;
    view->mClearColour[3] = clear.a;
    GXSetCopyClear(clear, 0xFFFFFF);
}

}

// the view; its two frustums are constructed first
cViewer::cViewer(const sVec2* size, const sVec2* origin) {
    mRangeScale = 1.0f;
    mSavedRangeScale = 1.0f;
    viewInit(this, size, origin);
}

extern "C" {

void PSMTX44Identity(Mtx44 m);

// the view's first state: the clip rectangle and viewport at origin of size, the fog and depth ranges, the
// field of view, zoom 1, identity matrices and attach point, its number in the "Viewers" freelist, then the projection
void viewInit(cViewer* view, const sVec2* size, const sVec2* origin) {
    view->mbScaleToTvWidth = 1;
    view->mPerspective = 1;
    view->mbMirroredAtWater = 0;
    view->mLodBias = 0.0f;
    viewSetClipRect(view, size, origin);
    view->mViewportX = origin->x;
    view->mViewportY = origin->y;
    view->mScissorWidth = size->x;
    view->mScissorHeight = size->y;
    view->mNearClip = 1.0f;
    view->mFarClip = 500.0f;
    view->mGXFarClip = 1000.0f;
    view->mFogStart = 0.33333334f * view->mFarClip;
    view->mFogEnd = view->mFarClip;
    view->mAlphaDistance = 0.9f * view->mFarClip;
    view->mFieldOfView = 1.0471976f;
    view->mScaleX = 1.0f;
    view->mScaleY = 1.0f;
    viewSetZoom(view, 1.0f);
    view->mRangeBias = 0.0f;
    PSMTXIdentity(view->mViewMatrix);
    PSMTX44Identity(view->mProjection);
    PSMTX44Identity(view->mGXProjection);
    view->mbIn2D = 0;
    view->mbDrawingMap = 0;
    view->mPosMtxSlot = 3;
    view->mId = (u32)((u8*)view - sViewerFreelist->mpElements) / sViewerFreelist->mElementSize;
    psSetIdentity44OneZero((u8*)view + 0x00);
    psSetIdentity44OneZero((u8*)view + 0x40);
    psSetIdentity44OneZero((u8*)view + 0x80);
    psSetIdentity44OneZero((u8*)view + 0xC0);
    psSetIdentity44OneZero((u8*)view + 0x100);
    psSetIdentity44OneZero(&view->mAttach);
    viewUpdateProjection(view);
    viewUpdateAttachMatrices(view);
    view->mSlot = 0;
    view->mSaveHeld = 0;
}

}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 operator*(const sVec2& v, f32 factor) {
    sVec2 product;
    product.x = v.x * factor;
    product.y = v.y * factor;
    return product;
}

extern "C" {

// the clip rectangle between two screen corners
void viewSetClipRectFromCorners(cViewer* view, const s16* topLeft, const s16* bottomRight) {
    sVec2 low;
    low.x = topLeft[0];
    low.y = topLeft[1];
    sVec2 high;
    high.x = bottomRight[0];
    high.y = bottomRight[1];
    sVec2 size = high - low;
    sVec2 centre = (low + high) * 0.5f;
    viewSetClipRect(view, &size, &low);
    viewApplyToGX(view);
}

// the clip rectangle's corners
void viewGetClipRectCorners(cViewer* view, s16* topLeft, s16* bottomRight) {
    sVec2 low = view->mCentre - view->mSize * 0.5f;
    sVec2 high = view->mCentre + view->mSize * 0.5f;
    topLeft[0] = low.x;
    f32 lowY = low.y;
    topLeft[1] = lowY;
    bottomRight[0] = high.x;
    f32 highY = high.y;
    bottomRight[1] = highY;
}

// the clip rectangle at origin of size, kept on the screen and at least one pixel across
void viewSetClipRect(cViewer* view, const sVec2* size, const sVec2* origin) {
    sVec2 extent = *size;
    sVec2 low = *origin;
    if (low.x < 0.0f) {
        low.x = 0.0f;
    }
    if (low.y < 0.0f) {
        low.y = 0.0f;
    }
    if (low.x + extent.x > gScreenSize[0]) {
        extent.x = gScreenSize[0] - low.x;
    }
    if (low.y + extent.y > gScreenSize[1]) {
        extent.y = gScreenSize[1] - low.y;
    }
    if (extent.x < 1.0f) {
        if (low.x > 1.0f) {
            low.x -= 1.0f;
        }
        extent.x += 1.0f;
    }
    if (extent.y < 1.0f) {
        if (low.y > 1.0f) {
            low.y -= 1.0f;
        }
        extent.y += 1.0f;
    }
    view->mSize = extent;
    view->mCentre = low + extent * 0.5f;
}

}

// the deleting form
cViewer::~cViewer() {
}

extern "C" {

extern "C" {

// a point to the screen through the view's projection rows: x and y from the clip rectangle's middle,
// y doubled for a 320-wide view and halved for a 240-high one, the depth from 1 / w; returns 1 / w
// The view is __restrict
f32 viewProjectPointToScreen(cViewer* __restrict view, sVector4* point) {
    point->w = 1.0f;
    sVector4 clip;
    psXformPoint(&clip, point, (u8*)view + 0x100);
    f32 width = view->mWidth;
    f32 height = view->mHeight;
    if (clip.w == 0) {
        clip.w = 1e-4f;
    }
    f32 inverse = 1.0f / clip.w;
    point->x = 0.5f * width + 2048.0f * (clip.x * inverse);
    if (240.0f == view->mHeight) {
        point->y = 0.5f * height + 0.5f * (2048.0f * (clip.y * inverse));
    } else if (320.0f == view->mWidth) {
        point->y = 0.5f * height + 2.0f * (2048.0f * (clip.y * inverse));
    } else {
        point->y = 0.5f * height + 2048.0f * (clip.y * inverse);
    }
    point->z = inverse * view->mDepthScale + view->mDepthBias;
    point->w = 1.0f;
    return inverse;
}

}

extern "C" {

extern s32 gFogMode;                    // the fog mode last set (drawStateSetFogMode)

// the view drawn in 2D (orthographic over the clip rectangle widened to the TV's width, the first colour channel
// unlit, no fog, the identity position matrix in slot mPosMtxSlot) or in 3D again (fog, no clipping, its projection, matrix 0)
void viewSet2D(cViewer* view, u32 flat) {
    if (view->mbIn2D != flat) {
        view->mbIn2D = flat;
        if (flat) {
            if (gGraphicsState.mChan[0].mCtrl != 0x8006 || gGraphicsState.mChan[2].mCtrl != 0x8006) {
                gGraphicsState.mChan[0].mCtrl = 0x8006;
                gGraphicsState.mChan[2].mCtrl = 0x8006;
                GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
            }
            if (gFogMode != 0) {
                drawStateSetFogMode(0);
            }
            GXSetScissor(view->mViewportX, view->mViewportY, view->mScissorWidth, view->mScissorHeight);
            Mtx44 projection;
            s32 margin = (gRenderMode->viWidth - 640) / 2;
            C_MTXOrtho(projection, 0.0f, view->mHeight, -margin, view->mWidth + margin, 0.0f, -16384.0f);   // the far plane
            GXSetProjection(projection, GX_ORTHOGRAPHIC);
            Mtx position;
            PSMTXIdentity(position);
            GXLoadPosMtxImm(position, view->mPosMtxSlot);
            GXSetCurrentMtx(view->mPosMtxSlot);
        } else {
            if (gFogMode != 1) {
                drawStateSetFogMode(1);
            }
            if (gGraphicsState.mClipMode) {
                gGraphicsState.mClipMode = 0;
                GXSetClipMode(GX_CLIP_ENABLE);
            }
            viewSetGXProjection(view);
            GXSetCurrentMtx(0);
        }
    }
}

}

extern "C" {

// texture matrix id for the water: s runs along the view's forward axis from mAlphaDistance to mFarClip (1 at the far
// end), t over height from the water level down to the floor
void viewSetWaterTexMatrix(cViewer* view, u32 id) {
    f32 range;
    Mtx m;
    f32 near = view->mFarClip;
    range = near - view->mAlphaDistance;
    if (range == 0.0f) {
        range = 1e-10f;
    }
    f32 scale = -1.0f / range;
    f32 along = psDot3(&view->mAttach.mPosition, &view->mAttach.mForward);
    f32 w = scale * -(along + near);
    m[0][0] = view->mAttach.mForward.x * scale;
    m[0][1] = view->mAttach.mForward.y * scale;
    m[0][2] = view->mAttach.mForward.z * scale;
    m[0][3] = w;
    f32 top = gWorldInstance ? gWorldInstance->mWaterLevel : 42.5f;
    f32 bottom = gWorldInstance ? gWorldInstance->mSeabedHeight : 34.0f;
    if (view->mbMirroredAtWater == 1) {
        top += 0.02f;
        bottom = top - 0.01f;
    }
    f32 depth = -1.0f / (bottom - top);
    f32 offset = -bottom * depth;
    m[1][0] = 0.0f;
    m[1][2] = 0.0f;
    if (view->mbMirroredAtWater == 1 || !gShoreFlatDepthFade) {
        m[1][1] = depth;
        m[1][3] = offset;
    } else {
        m[1][1] = 0.0f;
        m[1][3] = 0.3f;
    }
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 0.0f;
    m[2][3] = 1.0f;
    GXLoadTexMtxImm(m, id, (GXMtxType)0);
}

}

void waterLoadSurfaceTexMtx(void*, u32 id) {
    f32 level;
    if (gWorldInstance) {
        level = gWorldInstance->mWaterLevel;
    } else {
        level = 42.5f;
    }
    f32 matrix[3][4];
    matrix[0][0] = 0.0f;
    matrix[0][1] = 1.0f;
    matrix[0][2] = 0.0f;
    matrix[0][3] = 0.5f + -level;
    matrix[1][0] = 0.0f;
    matrix[1][1] = 0.0f;
    matrix[1][2] = 0.0f;
    matrix[1][3] = 0.0f;
    matrix[2][0] = 0.0f;
    matrix[2][1] = 0.0f;
    matrix[2][2] = 0.0f;
    matrix[2][3] = 1.0f;
    GXLoadTexMtxImm(matrix, id, GX_MTX_3x4);
}

extern "C" {

// the screen rectangle (left, top, right, bottom) of a sphere (centre xyz, radius w) through the view's projection
// rows: 0 across when w is 0; returns 1
int viewGetSphereScreenRect(cViewer* __restrict view, const sVector4* sphere, f32* rect) {
    sVector4 clip;
    psXformPoint(&clip, sphere, (u8*)view + 0x100);
    f32 width = view->mWidth;
    f32 height = view->mHeight;
    f32 inverse = 0.0f == clip.w ? 0.0f : 1.0f / clip.w;
    sVec2 centre;
    centre.x = 0.5f * width + 2048.0f * (clip.x * inverse);
    centre.y = 0.5f * height + 2048.0f * (clip.y * inverse);
    sVec2 extent;
    extent.x = view->mRadiusScaleX * (sphere->w * inverse);
    extent.y = view->mRadiusScaleY * (sphere->w * inverse);
    sVec2 low = centre - extent;
    sVec2 high = centre + extent;
    rect[0] = low.x;
    rect[1] = low.y;
    rect[2] = high.x;
    rect[3] = high.y;
    return 1;
}

}

void screenGetCorners(s16* topLeft, s16* bottomRight) {
    u32 width = (u16)gScreenSizeCopy[0];
    u32 height = (u16)gScreenSizeCopy[1];
    topLeft[0] = -((gRenderMode->viWidth - width) >> 1);
    topLeft[1] = 0;
    bottomRight[0] = width + ((gRenderMode->viWidth - width) >> 1);
    bottomRight[1] = height;
}

f32 videoLayoutXToScreenX(f32 x) {
    u32 pixels = gRenderMode->viWidth;
    f32 width = (f32)pixels;
    return 640.0f * x / width + 0.5f * (width - 640.0f);
}

#if BUILD_VERSION >= BW2_EU
// EU: a width (no centring offset) in the 640-wide layout's units, as the screen-space functions scale it
f32 videoLayoutWidthToScreenWidth(f32 width) {
    u32 pixels = gRenderMode->viWidth;
    return width * (640.0f / (f32)pixels);
}
#endif

// (x - (viWidth - 640) / 2) * viWidth / 640, the inverse of the layout-to-screen mapping
f32 videoScreenXToLayoutX(f32 x) {
    u32 pixels = gRenderMode->viWidth;
    f32 width = (f32)pixels;
    f32 offset = x - 0.5f * (width - 640.0f);
    return offset * width / 640.0f;
}

void viewSaveFogValues(cViewer* view) {
    view->mSaved[0] = view->mNearClip;
    view->mSaved[1] = view->mFarClip;
    view->mSaved[4] = view->mAlphaDistance;
    view->mSaved[2] = view->mFogStart;
    view->mSaved[3] = view->mFogEnd;
    view->mSaved[5] = view->mGXFarClip;
}

void viewScaleFogValues(cViewer* view, f32 factor) {
    view->mFarClip = view->mFarClip * factor;
    view->mAlphaDistance = view->mAlphaDistance * factor;
    view->mFogStart = view->mFogStart * factor;
    view->mFogEnd = view->mFogEnd * factor;
    view->mGXFarClip = view->mGXFarClip * factor;
    view->mRangeScale = factor;
}

void viewRestoreFogValues(cViewer* view) {
    view->mNearClip = view->mSaved[0];
    view->mFarClip = view->mSaved[1];
    view->mAlphaDistance = view->mSaved[4];
    view->mFogStart = view->mSaved[2];
    view->mFogEnd = view->mSaved[3];
    view->mGXFarClip = view->mSaved[5];
    view->mRangeScale = view->mSavedRangeScale;
    view->mSaveHeld = 0;
}

int viewCreateFreelist(u32 count) {
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x630, count, 0, "Viewers", 10);
    }
    sViewerFreelist = freelist;
    if (freelist) {
        return 1;
    }
    return 0;
}

void viewDelete(cViewer* view) {
    delete view;
}

void viewDeleteAll() {
    if (sViewerFreelist) {
        freelistForEach(sViewerFreelist, (cFreelistVisitor)viewDelete, 0);
        freelistDestroy(sViewerFreelist, 1);
        sViewerFreelist = 0;
    }
}

void viewMakeRayFromScreenPoint(cViewer* view, const sVec2* screen, sVector4* ray) {
    frustumMakeRayFromScreenPoint(&view->mFrustum, screen, ray);
}

// the shore's set-up: the height field, the strip indices of a 3-step patch and of a
// 19-step patch, the 4 x 4 grid of the small patch's points (64 apart, times 1/3) and the 20 x 20 grid of the large one
// (times 1/19) with their texture coordinates (the same grid times 8), then the effects state
void shoreInit() {
    sShoreHeightField = (cHeightField*)heapAlloc(0x8220, gCurrentMemoryFrame, 10);
    memset(sShoreHeightField, 0, 0x8220);
    heightFieldSetUp(sShoreHeightField);
    sShoreSmallPatchIndexCount = patchCountStripIndices(3);
    sShoreSmallPatchIndices = (u16*)heapAlloc(sShoreSmallPatchIndexCount * 2, gCurrentMemoryFrame, 10);
    patchBuildStripIndices(sShoreSmallPatchIndices, 3);
    for (u32 row = 0; row < 4; row++) {
        for (u32 column = 0; column < 4; column++) {
            u32 i = row * 4 + column;
            gShoreGridPoints[i][0] = 0.33333334f * (f32)(column * 64);
            gShoreGridPoints[i][1] = 0.0f;
            gShoreGridPoints[i][2] = 0.33333334f * (f32)(row * 64);
            gShoreGridTexCoords[i][0] = gShoreTextureRepeat * (0.33333334f * (f32)column);
            gShoreGridTexCoords[i][1] = gShoreTextureRepeat * (0.33333334f * (f32)row);
        }
    }
    sShoreLargePatchIndexCount = patchCountStripIndices(19);
    sShoreLargePatchIndices = (u16*)heapAlloc(sShoreLargePatchIndexCount * 2, gCurrentMemoryFrame, 10);
    patchBuildStripIndices(sShoreLargePatchIndices, 19);
    for (u32 row = 0; row < 20; row++) {
        for (u32 column = 0; column < 20; column++) {
            u32 i = 16 + row * 20 + column;
            gShoreGridPoints[i][0] = 0.05263158f * (f32)(column * 64);
            gShoreGridPoints[i][1] = 0.0f;
            gShoreGridPoints[i][2] = 0.05263158f * (f32)(row * 64);
            gShoreGridTexCoords[i][0] = gShoreTextureRepeat * (0.05263158f * (f32)column);
            gShoreGridTexCoords[i][1] = gShoreTextureRepeat * (0.05263158f * (f32)row);
        }
    }
    effectsStateCreateRamp(&gShoreEffectsState);
}

void shoreReleaseResources() {
    shoreClearChunkData(&gShoreGrids);
    effectsStateReleaseTexture(&gShoreEffectsState);
    if (sShoreHeightField) {
        heightFieldReleaseTexture(sShoreHeightField);
        sShoreHeightField = 0;
    }
}

void heightFieldUpdateAndInvalidateTextures(int update, f32 strength) {
    cHeightField* field = sShoreHeightField;
    if (field) {
        heightFieldUpdate(field, update, strength);
        GXInvalidateTexAll();
    }
}

// draws the shore when the height field exists: the effects state cleared and marked, the texture's filters and
// wrap set, one TEV stage with the register colour, no culling, the blend (1, 4, 5, 5), the state's passes (the screen
// copy, the two scrolling passes, the positional, texture and distance-fade passes with the six strengths), the point and texture arrays of the shore grids, no destination alpha, the alpha
// compare (always), then depth test and update on
void shoreBeginDraw(void*, sTexture* texture, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f) {
    if (!sShoreHeightField) {
        return;
    }
    texMtxStateClear(&gShoreEffectsState);
    textureSetMinFilter(texture, 1);
    textureSetMagFilter(texture, 1);
    textureSetWrapModesIfChanged(texture, 0, 0);
    gShoreEffectsState.mbActive = 1;
    GXSetCurrentMtx(0);
    textureClearBoundSlots();
    spriteResetDrawState();
    tevSetUpSingleStage();
    if (gGraphicsState.mChan[0].mCtrl != 0x8000 || gGraphicsState.mChan[2].mCtrl != 0x8000) {
        gGraphicsState.mChan[0].mCtrl = 0x8000;
        gGraphicsState.mChan[2].mCtrl = 0x8000;
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    if (gGraphicsState.mCull) {
        gGraphicsState.mCull = 0;
        GXSetCullMode(GX_CULL_NONE);
    }
    if (gGraphicsState.mBlendMode != 0x5B1) {
        gGraphicsState.mBlendMode = 0x5B1;
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    effectsStateAddScreenCopyPass(&gShoreEffectsState);
    effectsStateAddScrollingPass1(&gShoreEffectsState, e, f);
    effectsStateAddScrollingPass2(&gShoreEffectsState, texture, b);
    effectsStateAddPositionalPass(&gShoreEffectsState, c, d);
    effectsStateAddTexturePass(&gShoreEffectsState, texture, a);
    effectsStateAddDistanceFadePass(&gShoreEffectsState);
    texMtxStateApplyCounters(&gShoreEffectsState);
    gxSetVtxDescCached(3, 0, 0, 3, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_POS, gShoreGridPoints, 12);
    GXSetArray(GX_VA_TEX0, gShoreGridTexCoords, 8);
    GXSetCurrentMtx(0);
    if (gGraphicsState.mDstAlphaEnable != 1 || gGraphicsState.mDstAlpha) {
        gGraphicsState.mDstAlphaEnable = 1;
        gGraphicsState.mDstAlpha = 0;
        GXSetDstAlpha(GX_TRUE, 0);
    }
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    if ((int)*(u8*)&gAlphaTestMode != 5 || gAlphaCompareReference) {   // the mode byte as an int
        gxSetAlphaCompareMode(5, 0);
    }
    gxResetMaterialColor();
    drawStateSetDepthTest(1);
    drawStateSetDepthUpdate(1);
}

void gxResetToDirectTev() {
    if (gShoreEffectsState.mbActive) {
        gxSetTexMatrixOffset(&kVec2Zero.x, 1.0f);
        u32 bit;
        for (s32 stage = 0; stage < gShoreEffectsState.mIds.mTevStages; stage++) {
            bit = 1u << stage;
            if (!(gGraphicsState.mDirectMask & bit)) {
                GXSetTevDirect((GXTevStageID)stage);
                gGraphicsState.mDirectMask |= bit;
            }
        }
        if (gGraphicsState.mNumIndStages) {
            gGraphicsState.mNumIndStages = 0;
            GXSetNumIndStages(0);
        }
        if (gGraphicsState.mZCompLoc != 1) {
            gGraphicsState.mZCompLoc = 1;
            GXSetZCompLoc(1);
        }
        GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z16, 0);
        textureClearBoundSlots();
        spriteResetDrawState();
    }
}

}

// whether p lies within the box's xz (min to max) widened by mx and mz
static inline int insideXZ(const sVec2* p, const sVector4* min, const sVector4* max, f32 mx, f32 mz) {
    int inside = 0;
    if (p->x < max->x + mx && p->x > min->x - mx && p->y < max->z + mz && p->y > min->z - mz) {
        inside = 1;
    }
    return inside;
}

// a fan of six points of the small grid
static inline void sendFan(u16 a, u16 b, u16 c, u16 d, u16 e, u16 f) {
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT6, 6);
    GXPosition1x16(a);
    GXTexCoord1x16(a);
    GXPosition1x16(b);
    GXTexCoord1x16(b);
    GXPosition1x16(c);
    GXTexCoord1x16(c);
    GXPosition1x16(d);
    GXTexCoord1x16(d);
    GXPosition1x16(e);
    GXTexCoord1x16(e);
    GXPosition1x16(f);
    GXTexCoord1x16(f);
}

// draws one 64 x 64 shore tile at position when the effects state is on and the tile's box is in the view: the
// tile's matrix and texture matrices, then by the eye's distance to its middle: the 20 x 20 grid within 96, the 4 x 4
// grid when the eye is over the tile (32 around), a fan towards the side the eye is beside (96 to the side), else one quad
void shoreDrawTile(const sVector4* position) {
    sVector4 box[2];
    box[0].z = -1.0f;
    box[1].z = 1.0f;
    box[0].y = -1.0f;
    box[0].x = -1.0f;
    box[1].y = 1.0f;
    box[1].x = 1.0f;
    box[1].w = 1.0f;
    box[0].w = 1.0f;
    if (!gShoreEffectsState.mbActive) {
        return;
    }
    sVec2 middle;
    psCopyVec4Pairs(box[0], position);
    psCopyVec4Pairs(box[1], position);
    box[1].x += 64.0f;
    box[1].z += 64.0f;
    middle.x = 32.0f + position->x;
    middle.y = 32.0f + position->z;
    int side = frustumClassifyBox(&gCurrentView->mFrustum, box);
    if ((u32)(side - 1) > 1) {
        return;
    }
    Mtx m;
    PSMTXTrans(m, position->x, position->y, position->z);
    PSMTXConcat(gCurrentView->mViewMatrix, m, m);
    GXLoadPosMtxImm(m, 0);
    effectsStateLoadScreenCopyMtx(&gShoreEffectsState, m);
    texMtxStateLoadScrolling1(&gShoreEffectsState, &box[0].x);
    texMtxStateLoadScrolling2(&gShoreEffectsState, &box[0].x);
    texMtxStateLoadPositional(&gShoreEffectsState, &position->x);
    effectsStateLoadDistanceFadeMtx(&gShoreEffectsState, position);
    sVec2 eye;
    f32 x = gCurrentView->mAttach.mPosition.x;
    f32 z = gCurrentView->mAttach.mPosition.z;
    eye.x = x;
    eye.y = z;
    f32 dz = z - middle.y;
    f32 dx = x - middle.x;
    if ((f32)sqrt(dx * dx + dz * dz) < 96.0f) {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, (u16)sShoreLargePatchIndexCount);
        for (int i = 0; i < sShoreLargePatchIndexCount; i++) {
            u16 index = sShoreLargePatchIndices[i] + 16;
            GXPosition1x16(index);
            GXTexCoord1x16(index);
        }
    } else if (insideXZ(&eye, &box[0], &box[1], 32.0f, 32.0f)) {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, (u16)sShoreSmallPatchIndexCount);
        for (int i = 0; i < sShoreSmallPatchIndexCount; i++) {
            u16 index = sShoreSmallPatchIndices[i];
            GXPosition1x16(index);
            GXTexCoord1x16(index);
        }
    } else if (eye.x += 96.0f, insideXZ(&eye, &box[0], &box[1], 0.0f, 32.0f)) {
        sendFan(3, 0, 4, 8, 12, 15);
    } else if (eye.x -= 192.0f, insideXZ(&eye, &box[0], &box[1], 0.0f, 32.0f)) {
        sendFan(0, 3, 7, 11, 15, 12);
    } else if (eye.x += 96.0f, eye.y += 96.0f, insideXZ(&eye, &box[0], &box[1], 32.0f, 0.0f)) {
        sendFan(12, 0, 1, 2, 3, 15);
    } else if (eye.y -= 192.0f, insideXZ(&eye, &box[0], &box[1], 32.0f, 0.0f)) {
        sendFan(0, 12, 13, 14, 15, 3);
    } else {
        GXBegin(GX_QUADS, GX_VTXFMT6, 4);
        GXPosition1x16(0);
        GXTexCoord1x16(0);
        GXPosition1x16(3);
        GXTexCoord1x16(3);
        GXPosition1x16(15);
        GXTexCoord1x16(15);
        GXPosition1x16(12);
        GXTexCoord1x16(12);
    }
}

cShoreEffectsState::cShoreEffectsState() {
    mpFresnelTexture = 0;
    mpFresnelPixels = 0;
}

cShoreEffectsState::~cShoreEffectsState() {
}

extern "C" {

// makes the effects state's ramp texture ("FresnelRamp", 256 x 4 I8, its buffer 32-aligned from the heap) and
// its sprite (any failure releases them): each texel of a row is 255 (x / 255)^4, stored in the I8 tiles of 8 x 4
void effectsStateCreateRamp(cShoreEffectsState* state) {
    sTexture* texture = new sTexture;
    state->mpFresnelTexture = texture;
    if (!texture) {
        effectsStateReleaseTexture(state);
        return;
    }
    u32 size = textureGetBufferSize(256, 4, 1, 0, 0);
    heapAlignTop(0x20, gCurrentMemoryFrame, 10);
    state->mpFresnelPixels = (u32)heapAlloc(size, gCurrentMemoryFrame, 10);
    if (!textureSetUp((sTexture*)state->mpFresnelTexture, "FresnelRamp", 256, 4, 1, 1, (void*)state->mpFresnelPixels, 3, 0, 0)) {
        effectsStateReleaseTexture(state);
        return;
    }
    void* sprite = spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, state->mpFresnelTexture);
    }
    state->mpFresnelSprite = (u32)sprite;
    if (!sprite) {
        effectsStateReleaseTexture(state);
        return;
    }
    for (u32 y = 0; y < 4; y++) {
        for (u32 x = 0; x < 256; x++) {
            f32 t = (f32)x / 255.0f;
            ((u8*)state->mpFresnelPixels)[(y >> 2) * 0x400 + (y & 3) * 8 + (x & 7) + (x >> 3) * 32] = (u8)(255.0f * (t * t * t * t));
        }
    }
    textureSetWrapModesIfChanged((sTexture*)state->mpFresnelTexture, 0, 0);
}

void effectsStateReleaseTexture(cShoreEffectsState* state) {
    if (state->mpFresnelTexture) {
        gxWaitForDrawDone();
    }
    if (state->mpFresnelTexture) {
        delete (sTexture*)state->mpFresnelTexture;
        state->mpFresnelSprite = 0;
        state->mpFresnelTexture = 0;
    }
    if (state->mpFresnelPixels) {
        state->mpFresnelPixels = 0;
    }
}

// the GX state shadow (gGraphicsState): each setter calls GX only when the packed value differs, as indirectCapturePass's
static inline void setTexCoordGen(u32 id, u32 type, u32 source, u32 matrix, u32 normalize, u32 postMatrix) {
    u32 packed = type | (source << 4) | (matrix << 9) | (normalize << 17) | (postMatrix << 18);
    if (gGraphicsState.mTexCoordGen[id] != packed) {
        gGraphicsState.mTexCoordGen[id] = packed;
        GXSetTexCoordGen2((GXTexCoordID)id, (GXTexGenType)type, (GXTexGenSrc)source, matrix, normalize, postMatrix);
    }
}

static inline void setIndTexOrder(u32 stage, s32 texCoord, s32 texMap) {
    sIndTexOrderCache& order = gGraphicsState.mIndTexOrder[stage];
    if (order.mTexCoord != texCoord || order.mTexMap != texMap) {
        order.mTexCoord = texCoord;
        order.mTexMap = texMap;
        GXSetIndTexOrder((GXIndTexStageID)stage, (GXTexCoordID)texCoord, (GXTexMapID)texMap);
    }
}

// a matrix on the stack differs from the shadow's every time: set without the compare
static inline void loadIndTexMtx(u32 id, const f32 (*offset)[3], s8 scaleExp) {
    sIndTexMtxCache& mtx = gGraphicsState.mIndTexMtx[id - 1];
    mtx.mOffset = offset;
    mtx.mScaleExp = scaleExp;
    GXSetIndTexMtx((GXIndTexMtxID)id, offset, scaleExp);
}

static inline void setTevIndirect(u32 stage, u32 indStage, u32 format, u32 bias, u32 matrix, u32 wrapS, u32 wrapT,
                                  u32 addPrev, u32 utcLod, u32 alphaSel) {
    gGraphicsState.mDirectMask &= ~(1 << stage);
    GXSetTevIndirect((GXTevStageID)stage, (GXIndTexStageID)indStage, (GXIndTexFormat)format, (GXIndTexBiasSel)bias,
                     (GXIndTexMtxID)matrix, (GXIndTexWrap)wrapS, (GXIndTexWrap)wrapT, addPrev, utcLod,
                     (GXIndTexAlphaSel)alphaSel);
}

static inline void setTevOrder(u32 stage, u32 texCoord, u32 texMap, u32 colour) {
    u32 packed = texCoord | (texMap << 8) | (colour << 17);
    if (gGraphicsState.mStage[stage].mTevOrder != packed) {
        gGraphicsState.mStage[stage].mTevOrder = packed;
        GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)texCoord, (GXTexMapID)texMap, (GXChannelID)colour);
    }
}

static inline void setTevColorIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevColorIn != packed) {
        gGraphicsState.mStage[stage].mTevColorIn = packed;
        GXSetTevColorIn((GXTevStageID)stage, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

static inline void setTevAlphaIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevAlphaIn != packed) {
        gGraphicsState.mStage[stage].mTevAlphaIn = packed;
        GXSetTevAlphaIn((GXTevStageID)stage, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

static inline void setTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = op | (bias << 4) | (scale << 6) | (clamp << 9) | (outReg << 10);
    if (gGraphicsState.mStage[stage].mTevColorOp != packed) {
        gGraphicsState.mStage[stage].mTevColorOp = packed;
        GXSetTevColorOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

static inline void setTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = op | (bias << 4) | (scale << 6) | (clamp << 9) | (outReg << 10);
    if (gGraphicsState.mStage[stage].mTevAlphaOp != packed) {
        gGraphicsState.mStage[stage].mTevAlphaOp = packed;
        GXSetTevAlphaOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

static inline void setTevKColor(u32 id, const GXColor& colour) {
    u32 packed = *(u32*)&colour;
    if (packed != gGraphicsState.mTevKColor[id]) {
        gGraphicsState.mTevKColor[id] = packed;
        GXSetTevKColor((GXTevKColorID)id, colour);
    }
}

void texMtxStateClear(cShoreEffectsState* state) {
    state->mbScreenCopyPass = 0;
    state->mScrolling1 = 0;
    state->mPositional = 0;
    state->mbDistanceFadePass = 0;
    state->mbTexturePass = 0;
    state->mScrolling2 = 0;
    state->mbActive = 0;
    gxIdCountersClear(&state->mIds);
}

void texMtxStateApplyCounters(cShoreEffectsState* state) {
    gxIdCountersApplyToGX(&state->mIds);
}

// the screen-copy pass: a stage that passes the screen copy (cScreenCopyTarget's texture) through, with the
// texture coordinate from the position by the matrix mMtx0
void effectsStateAddScreenCopyPass(cShoreEffectsState* state) {
    state->mbScreenCopyPass = 1;
    u32 stage = gxIdCountersNextTevStage(&state->mIds);
    u32 coord = gxIdCountersNextTexGen(&state->mIds);
    state->mMtx0 = gxIdCountersNextTexMtx(&state->mIds);
    state->mTexMap0 = gxIdCountersNextTexMap(&state->mIds);
    GXLoadTexObj(&cScreenCopyTarget::getTexture()->mTexObj, (GXTexMapID)state->mTexMap0);
    setTexCoordGen(coord, GX_TG_MTX3x4, GX_TG_POS, state->mMtx0, 0, 0x7D);
    setTevColorIn(stage, 15, 15, 15, 15);
    setTevAlphaIn(stage, 7, 7, 7, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    setTevOrder(stage, coord, state->mTexMap0, 4);
}

// the screen-copy pass's matrix for a model matrix: the view's GX projection scaled to texture space (x by
// 1/2, y by -1/2, or by -height / 960 when the copy is taller than 480) and offset by 1/2, times model
// the copy's height converted as a cast rvalue of the texture's member
void effectsStateLoadScreenCopyMtx(cShoreEffectsState* state, Mtx model) {
    if (state->mbScreenCopyPass) {
        Mtx projection;
        Mtx m;
        PSMTXCopy(gCurrentView->mGXProjection, projection);
        projection[0][0] *= 0.5f;
        projection[0][1] = 0.0f;
        projection[0][2] = -0.5f;
        projection[0][3] = 0.0f;
        projection[1][0] = 0.0f;
        if (cScreenCopyTarget::getTexture()->mHeight > 480) {
            sTexture* texture = cScreenCopyTarget::getTexture();
            projection[1][1] *= -0.5f * (f32)(u16)texture->mHeight / 480.0f;
        } else {
            projection[1][1] *= -0.5f;
        }
        projection[1][2] = -0.5f;
        projection[1][3] = 0.0f;
        projection[2][0] = 0.0f;
        projection[2][1] = 0.0f;
        projection[2][2] = -1.0f;
        projection[2][3] = 0.0f;
        PSMTXConcat(projection, model, m);
        GXLoadTexMtxImm(m, state->mMtx0, GX_MTX_3x4);
    }
}

// the first scrolling pass: the height field's texture through an indirect stage (its matrix scaled by
// offset) bends the coordinate of the screen copy's map; the coordinate scrolls by mMtx1
void effectsStateAddScrollingPass1(cShoreEffectsState* state, f32 scale, f32 offset) {
    state->mScrolling1 = 1;
    u32 stage = gxIdCountersNextTevStage(&state->mIds);
    u32 coord = gxIdCountersNextTexGen(&state->mIds);
    state->mMtx1 = gxIdCountersNextTexMtx(&state->mIds);
    u32 map = gxIdCountersNextTexMap(&state->mIds);
    u32 indStage = gxIdCountersNextIndStage(&state->mIds);
    u32 indMtx = gxIdCountersNextIndMtx(&state->mIds);
    state->mScale1 = scale;
    GXLoadTexObj((GXTexObj*)sShoreHeightField->mpTexObj, (GXTexMapID)map);
    f32 bend[2][3] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    bend[0][0] = offset;
    bend[1][1] = offset;
    loadIndTexMtx(indMtx, bend, 0);
    setIndTexOrder(indStage, coord, map);
    GXSetIndTexCoordScale((GXIndTexStageID)indStage, GX_ITS_1, GX_ITS_1);
    setTevIndirect(stage, indStage, 0, 3, indMtx, 6, 6, 1, 0, 0);
    f32 matrix[2][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    matrix[0][0] = state->mScale1;
    matrix[1][1] = state->mScale1;
    GXLoadTexMtxImm(matrix, state->mMtx1, GX_MTX_2x4);
    setTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, state->mMtx1, 0, 0x7D);
    setTevColorIn(stage, 15, 15, 15, 8);
    setTevAlphaIn(stage, 7, 7, 7, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    setTevOrder(stage, coord, state->mTexMap0, 4);
}

// the first scrolling pass's matrix: the scale, moved by the tile's x / z in 1/64 units
void texMtxStateLoadScrolling1(cShoreEffectsState* state, f32* position) {
    if (state->mScrolling1) {
        f32 x = position[0];
        f32 scroll = 0.015625f;
        x *= scroll;
        x *= state->mScale1;
        f32 z = position[2] * scroll;
        f32 z2 = z * state->mScale1;
        f32 matrix[2][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        matrix[0][0] = state->mScale1;
        matrix[0][3] = x;
        matrix[1][1] = state->mScale1;
        matrix[1][3] = z2;
        GXLoadTexMtxImm(matrix, state->mMtx1, GX_MTX_2x4);
    }
}

// the second scrolling pass: texture bent by the height field's texture through an indirect stage (its matrix
// the texture's size / 255, each at most 0.999), the coordinate scrolling by mMtx3
void effectsStateAddScrollingPass2(cShoreEffectsState* state, sTexture* texture, f32 scale) {
    state->mScrolling2 = 1;
    u32 stage = gxIdCountersNextTevStage(&state->mIds);
    state->mTexGen3 = gxIdCountersNextTexGen(&state->mIds);
    state->mMtx3 = gxIdCountersNextTexMtx(&state->mIds);
    state->mTexMap3 = gxIdCountersNextTexMap(&state->mIds);
    u32 map = gxIdCountersNextTexMap(&state->mIds);
    u32 indStage = gxIdCountersNextIndStage(&state->mIds);
    u32 indMtx = gxIdCountersNextIndMtx(&state->mIds);
    state->mScale3 = scale;
    textureBindToSlot(texture, state->mTexMap3);
    GXLoadTexObj((GXTexObj*)sShoreHeightField->mpTexObj, (GXTexMapID)map);
    f32 one = 1.0f;
    f32 x = one * ((f32)(u16)texture->mWidth / 255.0f);
    x = x - one >= 0.0f ? 0.999f : x;
    f32 y = one * ((f32)(u16)texture->mHeight / 255.0f);
    y = y - one >= 0.0f ? 0.999f : y;
    f32 bend[2][3];
    bend[0][0] = x;
    bend[0][1] = 0.0f;
    bend[0][2] = 0.0f;
    bend[1][0] = 0.0f;
    bend[1][2] = 0.0f;
    bend[1][1] = y;
    loadIndTexMtx(indMtx, bend, 0);
    setIndTexOrder(indStage, state->mTexGen3, map);
    GXSetIndTexCoordScale((GXIndTexStageID)indStage, GX_ITS_1, GX_ITS_1);
    setTevIndirect(stage, indStage, 0, 0, indMtx, 6, 6, 0, 0, 0);
    setTevOrder(stage, state->mTexGen3, state->mTexMap3, 4);
    f32 matrix[2][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    matrix[0][0] = state->mScale3;
    matrix[1][1] = state->mScale3;
    GXLoadTexMtxImm(matrix, state->mMtx3, GX_MTX_2x4);
    setTexCoordGen(state->mTexGen3, GX_TG_MTX2x4, GX_TG_TEX0, state->mMtx3, 0, 0x7D);
    setTevColorIn(stage, 0, 15, 15, 15);
    setTevAlphaIn(stage, 7, 7, 7, 4);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
}

// the second scrolling pass's matrix (as texMtxStateLoadScrolling1)
void texMtxStateLoadScrolling2(cShoreEffectsState* state, f32* position) {
    if (state->mScrolling2) {
        f32 x = position[0];
        f32 scroll = 0.015625f;
        x *= scroll;
        x *= state->mScale3;
        f32 z = position[2] * scroll;
        f32 z2 = z * state->mScale3;
        f32 matrix[2][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        matrix[0][0] = state->mScale3;
        matrix[0][3] = x;
        matrix[1][1] = state->mScale3;
        matrix[1][3] = z2;
        GXLoadTexMtxImm(matrix, state->mMtx3, GX_MTX_2x4);
    }
}

// the positional pass: the effects state's ramp (effectsStateCreateRamp) by the coordinate from the position:
// mMtx2 moves it to the eye, the post matrix picks the ramp by a and b
void effectsStateAddPositionalPass(cShoreEffectsState* state, f32 a, f32 b) {
    state->mPositional = 1;
    u32 stage = gxIdCountersNextTevStage(&state->mIds);
    u32 coord = gxIdCountersNextTexGen(&state->mIds);
    state->mMtx2 = gxIdCountersNextTexMtx(&state->mIds);
    u32 map = gxIdCountersNextTexMap(&state->mIds);
    u32 post = gxIdCountersNextPtTexMtx(&state->mIds);
    cViewer* view = gCurrentView;
    f32 eye[3][4] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    eye[0][3] = -view->mAttach.mPosition.x;
    eye[1][3] = -view->mAttach.mPosition.y;
    eye[2][3] = -view->mAttach.mPosition.z;
    GXLoadTexMtxImm(eye, state->mMtx2, GX_MTX_3x4);
    f32 ramp[3][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    ramp[0][1] = b;
    ramp[0][3] = b + a;
    GXLoadTexMtxImm(ramp, post, GX_MTX_3x4);
    setTexCoordGen(coord, GX_TG_MTX3x4, GX_TG_POS, state->mMtx2, 1, post);
    GXLoadTexObj(&((sTexture*)state->mpFresnelTexture)->mTexObj, (GXTexMapID)map);
    setTevColorIn(stage, 0, 15, 15, 15);
    setTevAlphaIn(stage, 7, 0, 4, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    setTevOrder(stage, coord, map, 4);
}

void texMtxStateLoadPositional(cShoreEffectsState* state, const f32* position) {
    if (state->mPositional) {
        f32 matrix[3][4] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
        cViewer* view = gCurrentView;
        matrix[0][3] = position[0] - view->mAttach.mPosition.x;
        matrix[1][3] = position[1] - view->mAttach.mPosition.y;
        matrix[2][3] = position[2] - view->mAttach.mPosition.z;
        GXLoadTexMtxImm(matrix, state->mMtx2, GX_MTX_3x4);
    }
}

// the texture pass: texture by a fixed coordinate blended in by alpha (konstant 3's alpha), on
// the second scrolling pass's coordinate and map
void effectsStateAddTexturePass(cShoreEffectsState* state, sTexture* texture, f32 alpha) {
    state->mbTexturePass = 1;
    u32 stage = gxIdCountersNextTevStage(&state->mIds);
    u32 coord = gxIdCountersNextTexGen(&state->mIds);
    GXLoadTexObj(&texture->mTexObj, (GXTexMapID)gxIdCountersNextTexMap(&state->mIds));
    GXColor colour;
    *(u32*)&colour = 0;
    colour.a = (u8)(255.0f * alpha);
    setTevKColor(3, colour);
    GXSetTevKAlphaSel((GXTevStageID)stage, GX_TEV_KASEL_K3_A);
    setTevOrder(stage, state->mTexGen3, state->mTexMap3, 4);
    setTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    setTevColorIn(stage, 8, 0, 1, 15);
    setTevAlphaIn(stage, 7, 7, 7, 6);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
}

// the distance-fade pass: the alpha distance-fade ramp (gAlphaDistFadeRampTexture) by the coordinate from the position
// through mMtx4
void effectsStateAddDistanceFadePass(cShoreEffectsState* state) {
    state->mbDistanceFadePass = 1;
    u32 stage = gxIdCountersNextTevStage(&state->mIds);
    u32 coord = gxIdCountersNextTexGen(&state->mIds);
    state->mMtx4 = gxIdCountersNextTexMtx(&state->mIds);
    u32 map = gxIdCountersNextTexMap(&state->mIds);
    setTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_POS, state->mMtx4, 0, 0x7D);
    textureBindToSlot(gAlphaDistFadeRampTexture, state->mIds.mTexMaps - 1);
    setTevColorIn(stage, 15, 15, 15, 0);
    setTevAlphaIn(stage, 7, 0, 4, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    setTevOrder(stage, coord, map, 4);
}

// the distance-fade pass's matrix for a tile at position: s = (the depth along the eye's forward axis of a
// point - its depth at the tile) / -(far - fog start), loaded into mMtx4
void effectsStateLoadDistanceFadeMtx(cShoreEffectsState* state, const sVector4* position) {
    if (state->mbDistanceFadePass) {
        cViewer* view = gCurrentView;
        sVector4 offset = psSub3(view->mAttach.mPosition, *position);
        f32 scale = -1.0f / (view->mFarClip - view->mAlphaDistance);
        f32 depth = psDot3Pair(psLoadPair(&offset), offset.z, &view->mAttach.mForward);
        depth += view->mFarClip;
        f32 shift = scale * -depth;
        f32 matrix[2][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
        matrix[0][0] = view->mAttach.mForward.x * scale;
        matrix[0][1] = view->mAttach.mForward.y * scale;
        matrix[0][2] = view->mAttach.mForward.z * scale;
        matrix[0][3] = shift;
        GXLoadTexMtxImm(matrix, state->mMtx4, GX_MTX_2x4);
    }
}

void gxIdCountersClear(sGXIdCounters* ids) {
    ids->mTexGens = 0;
    ids->mTevStages = 0;
    ids->mIndStages = 0;
    ids->mTexMtx = 0;
    ids->mIndMtx = 0;
    ids->mTexMaps = 0;
    ids->mPtTexMtx = 0;
    ids->mTevRegs = 0;
}

void gxIdCountersApplyToGX(sGXIdCounters* ids) {
    u8 texGens = ids->mTexGens;
    if (gGraphicsState.mNumTexGens != texGens) {
        gGraphicsState.mNumTexGens = texGens;
        GXSetNumTexGens(texGens);
    }
    u8 tevStages = ids->mTevStages;
    if (gGraphicsState.mNumTevStages != tevStages) {
        gGraphicsState.mNumTevStages = tevStages;
        GXSetNumTevStages(tevStages);
    }
    u8 indStages = ids->mIndStages;
    if (gGraphicsState.mNumIndStages != indStages) {
        gGraphicsState.mNumIndStages = indStages;
        GXSetNumIndStages(indStages);
    }
}

s32 gxIdCountersNextTevStage(sGXIdCounters* ids) {
    return gTevStageIds[ids->mTevStages++];
}

s32 gxIdCountersNextTexGen(sGXIdCounters* ids) {
    return gTexGenIds[ids->mTexGens++];
}

s32 gxIdCountersNextIndStage(sGXIdCounters* ids) {
    return gIndTexStageIds[ids->mIndStages++];
}

s32 gxIdCountersNextTexMtx(sGXIdCounters* ids) {
    return gTexMtxIds[ids->mTexMtx++];
}

s32 gxIdCountersNextPtTexMtx(sGXIdCounters* ids) {
    return gPtTexMtxIds[ids->mPtTexMtx++];
}

s32 gxIdCountersNextIndMtx(sGXIdCounters* ids) {
    return gIndTexMtxIds[ids->mIndMtx++];
}

s32 gxIdCountersNextTexMap(sGXIdCounters* ids) {
    return gTexMapIds[ids->mTexMaps++];
}

// sets up the height field: grid A first (B the other), 40 sources every 5 steps adding 1, both grids and the
// sources cleared, then its texture "Water Normal Map" (64 x 64, format 3, mipmaps to 5 levels), the texture's sprite
// and its texture object (any failure releases them)
void heightFieldSetUp(cHeightField* field) {
    field->mBuffer = 0;
    field->mpGridA = field->mGrids[field->mBuffer];
    field->mpGridB = field->mGrids[1 - field->mBuffer];
    field->mCount = 40;
    field->mPeriod = 5;
    field->mIncrement = 1.0f;
    memset(field->mGrids, 0, sizeof(field->mGrids));
    memset(field->mSources, 0, 40 * sizeof(sRippleSource));
    sTexture* texture = new sTexture;
    field->mpTexture = texture;
    if (!texture) {
        heightFieldReleaseTexture(field);
        return;
    }
    u32 size = textureGetBufferSize(64, 64, 3, 1, 5);
    heapAlignTop(0x20, gCurrentMemoryFrame, 10);
    field->mpTexBuffer = heapAlloc(size, gCurrentMemoryFrame, 10);
    if (!textureSetUp((sTexture*)field->mpTexture, "Water Normal Map", 64, 64, 3, 5, field->mpTexBuffer, 3, 0, 0)) {
        heightFieldReleaseTexture(field);
        return;
    }
    void* sprite = spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, field->mpTexture);
    }
    field->mpSprite = (u32)sprite;
    if (!sprite) {
        heightFieldReleaseTexture(field);
        return;
    }
    memset(field->mpTexBuffer, 0, size);
    DCInvalidateRange(field->mpTexBuffer, size);
    field->mpTexObj = &((sTexture*)field->mpTexture)->mTexObj;
    GXInitTexObj((GXTexObj*)field->mpTexObj, field->mpTexBuffer, 64, 64, (GXTexFmt)3, GX_REPEAT, GX_REPEAT, GX_TRUE);
    GXInitTexObjLOD((GXTexObj*)field->mpTexObj, GX_LIN_MIP_LIN, GX_LINEAR, 0.0f, 4.0f, 0.0f, GX_TRUE, GX_TRUE, GX_ANISO_1);
}

void heightFieldReleaseTexture(cHeightField* field) {
    if (field->mpTexture) {
        gxWaitForDrawDone();
    }
    if (field->mpTexture) {
        delete (sTexture*)field->mpTexture;
        field->mpTexture = 0;
        field->mpSprite = 0;
    }
    if (field->mpTexBuffer) {
        field->mpTexBuffer = 0;
    }
}

void heightFieldApplySources(cHeightField* field) {
    for (u32 i = 0; i != field->mCount; i++) {
        if (field->mSources[i].mTimer > field->mPeriod) {
            gRandomSeed = gRandomSeed * 1664525 + 1013904223;
            field->mSources[i].mX = (gRandomSeed >> 4) & 0x3F;
            gRandomSeed = gRandomSeed * 1664525 + 1013904223;
            field->mSources[i].mY = (gRandomSeed >> 4) & 0x3F;
            gRandomSeed = gRandomSeed * 1664525 + 1013904223;
            field->mSources[i].mTimer = (gRandomSeed >> 4) % field->mPeriod;
        }
        field->mSources[i].mTimer--;
        field->mpGridB[field->mSources[i].mX + (field->mSources[i].mY << 6)] += field->mIncrement;
    }
}

// one step of the height field's wave equation into grid B: each cell from its four neighbours in grid A (the
// rows above and below weighted (1 + skew) and (1 - skew) times the weight, wrapping at 64), its own height and B's
// previous value, with the coefficients of the time step, cell size, damping and speed
void heightFieldStepWaves(cHeightField* field) {
    f32 centre = (4.0f - gWaterSimTimeStep * (gWaterSimTimeStep * (8.0f * gWaterSimWaveSpeed * gWaterSimWaveSpeed)) / (gWaterSimCellSize * gWaterSimCellSize)) / (gWaterSimDamping * gWaterSimTimeStep + 2.0f);
    f32 previous = (gWaterSimDamping * gWaterSimTimeStep - 2.0f) / (gWaterSimDamping * gWaterSimTimeStep + 2.0f);
    f32 neighbour = (gWaterSimTimeStep * (gWaterSimTimeStep * (2.0f * gWaterSimWaveSpeed * gWaterSimWaveSpeed)) / (gWaterSimCellSize * gWaterSimCellSize)) / (gWaterSimDamping * gWaterSimTimeStep + 2.0f);
    static f32 sUp = (1.0f + gWaterSimNeighbourSkew) * gWaterSimNeighbourWeight;
    static f32 sDown = (1.0f - gWaterSimNeighbourSkew) * gWaterSimNeighbourWeight;
    for (u32 y = 0; y < 64; y++) {
        u32 row = y * 64;
        u32 below = (y - 1) & 63;
        u32 above = (y + 1) & 63;
        f32 here = field->mpGridA[row + 63];
        f32 right = field->mpGridA[row];
        for (u32 x = 0; x < 64; x++) {
            f32 left = here;
            here = right;
            right = field->mpGridA[row + ((x + 1) & 63)];
            field->mpGridB[row + x] = neighbour * ((sUp * field->mpGridA[above * 64 + x] + (right + left)) + sDown * field->mpGridA[below * 64 + x]) + (centre * here + previous * field->mpGridB[row + x]);
        }
    }
}

u32 gShoreGridsUnused;                           // not referenced
cWorld* gWorldInstance;

// one texel of the height field's normal map (IA8 in tiles of 4 x 4) from the height differences across x and z: the
// normal (dx, -strength, dz) normalised by the reciprocal square root estimate, the products x * y and y * z mapped
// -1..1 to 1..255
struct sNormalPair {
    f32 x, y, z;
};

static inline void normalTexel(u8* texels, u32 size, u32 x, u32 y, f32 dz, f32 dx, f32 strength, f32 down) {
    f32 r = psRsqrte(strength * strength + dx * dx + dz * dz);
    sNormalPair xy;
    xy.x = dx * r;
    xy.y = down * r;
    sNormalPair yz;
    yz.x = xy.y;
    yz.y = dz * r;
    sNormalPair bytes;
    bytes.x = xy.x * xy.y;
    bytes.x *= 127.0f;
    bytes.x += 128.0f;
    bytes.y = yz.x * yz.y;
    bytes.y *= 127.0f;
    bytes.y += 128.0f;
    u8 hi = (u8)bytes.y;
    u8 lo = (u8)bytes.x;
    u8* texel = texels + (((y >> 2) * (size >> 2) + (x >> 2)) * 16 + (y & 3) * 4 + (x & 3)) * 2;
    texel[0] = lo;
    texel[1] = hi;
}

// the height field's normal map level of size x size from heights into texels: the slope across x and z of each
// height (wrapping at the edges: the first and last rows, then the first and last columns, then the inside row by row with
// the cache touched ahead and flushed behind)
void heightFieldBuildNormalLevel(cHeightField* field, u32 size, f32* __restrict heights, void* buffer, f32 strength) {
    u8* texels = (u8*)buffer;
    u32 mask = field->sizeMask(size);
    for (u32 x = 0; x != size; x++) {
        f64 down = -(f64)strength;
        u32 left = (x - 1) & mask;
        u32 right = (x + 1) & mask;
        normalTexel(texels, size, x, 0,
                    heights[size * ((0 - 1) & mask) + (x & mask)] - heights[size * (1 & mask) + (x & mask)],
                    heights[right] - heights[left], strength, down);
        normalTexel(texels, size, x, mask,
                    heights[size * ((size - 2) & mask) + (x & mask)] - heights[size * (size & mask) + (x & mask)],
                    heights[size * ((size - 1) & mask) + right] - heights[size * ((size - 1) & mask) + left],
                    strength, down);
    }
    u32 m = mask;
    for (u32 y = 1; y != size - 1; y++) {
        f64 down = -(f64)strength;
        u32 row = (y & (size - 1)) * size;
        u32 below = ((y + 1) & (size - 1)) * size;
        u32 above = ((y - 1) & (size - 1)) * size;
        normalTexel(texels, size, 0, y, heights[above] - heights[below],
                    heights[row + (1 & mask)] - heights[row + mask], strength, down);
        normalTexel(texels, size, mask, y, heights[above + ((size - 1) & mask)] - heights[below + ((size - 1) & mask)],
                    heights[row + (size & m)] - heights[row + ((size - 2) & m)], strength, down);
    }
    DCTouchRange(heights, size * 16);
    if (size >= 8) {
        __vec2x32float__ ss = psPair00(strength * strength, strength * strength);
        __vec2x32float__ downs = psPair00(-strength, -strength);
        __vec2x32float__ scale = psPair00(127.0f, 127.0f);
        __vec2x32float__ bias = psPair00(128.0f, 128.0f);
        for (u32 y = 1; y != size - 1; y++) {
            u32 tile;
            const f32* left;
            const f32* right;
            const f32* above;
            u8* a;
            const f32* below;
            u8* b;
            u8* c;
            u8* d;
            u32 n;
            left = heights + y * size - 1;
            right = heights + y * size + 1;
            above = heights + (y - 1) * size;
            tile = (y >> 2) * (size >> 2);
            below = heights + (y + 1) * size;
            a = texels + (1 + (y & 3) * 4 + tile * 16) * 2;
            b = texels + (2 + (y & 3) * 4 + tile * 16) * 2;
            c = texels + (3 + (y & 3) * 4 + tile * 16) * 2;
            d = texels + ((y & 3) * 4 + (tile + 1) * 16) * 2;
            n = (size - 2) >> 2;
            do {
                psNormalTexelPairs(left, right, above, below, ss, downs, scale, bias, a, b, c, d);
                c += 32;
                d += 32;
                left += 4;
                right += 4;
                above += 4;
                below += 4;
                a += 32;
                b += 32;
            } while (--n);
            psNormalTexelPair(left, right, above, below, ss, downs, scale, bias, a, b);
            DCFlushRangeNoSync(heights + (y - 1) * size, size * 4);
            DCTouchRange(heights + (y + 3) * size, size * 4);
        }
    }
}

// the height field texture's smaller levels: each level averages 2 x 2 heights of the one before (grid B, then
// the last level's averages, in two buffers taken in turns) and turns it into the texture's next level; the 4 x 4
// level is flat (0x80)
void heightFieldBuildNormalMips(cHeightField* field, f32 strength) {
    f32 levels[2][0x1000];
    u32 size;
    u32 buffer;
    u32 half;
    u8* texels;
    f32* source;
    f32* level;
    f32* out;
    u32 row;
    f32* a;
    f32* b;
    source = field->mpGridB;
    texels = (u8*)field->mpTexBuffer;
    size = 64;
    buffer = 0;
    for (;;) {
        texels += size * size * 2;
        half = size >> 1;
        if (half <= 4) {
            for (u32 i = 0; i < 32; i++) {
                texels[i] = 0x80;
            }
            return;
        }
        level = levels[buffer];
        out = level;
        DCTouchRange(source, size * 16);
        for (row = 0; row != half; row++) {
            a = source;
            b = source + size;
            for (u32 column = 0; column != half; column++) {
                f32 bY = b[1];
                f32 bX = b[0];
                f32 bYPlusAXPlusAY = bY + (a[0] + a[1]);
                *out++ = 0.25f * (bX + bYPlusAXPlusAY);
                a += 2;
                b += 2;
            }
            DCFlushRangeNoSync(source, size * 8);
            DCTouchRange(source + size * 2, size * 8);
            source += size * 2;
        }
        heightFieldBuildNormalLevel(field, half, level, texels, strength);
        source = level;
        size = half;
        buffer = 1 - buffer;
    }
}

void heightFieldUpdate(cHeightField* field, int update, f32 strength) {
    if (update) {
        heightFieldApplySources(field);
        heightFieldStepWaves(field);
        heightFieldBuildNormalLevel(field, 0x40, field->mpGridB, field->mpTexBuffer, strength);
        heightFieldBuildNormalMips(field, strength);
    }
    DCFlushRange(field->mpTexBuffer, GXGetTexBufferSize(0x40, 0x40, 3, 1, 5));
    s32 previous = field->mBuffer;
    s32 current = 1 - previous;
    s32 other = 1 - current;
    field->mBuffer = current;
    field->mpGridA = field->mGrids[current];
    field->mpGridB = field->mGrids[other];
}

}

cShoreGrids::cShoreGrids() {
    mpShoreChunk = 0;
}

cShoreGrids::~cShoreGrids() {
}

extern "C" {

void shoreSetChunkData(void* shore, void* data) {
    ((cShoreGrids*)shore)->mpShoreChunk = data;
}

void shoreClearChunkData(cShoreGrids* shore) {
    shore->mpShoreChunk = 0;
}

// begins the shore's draw when its data is there: the view's fog scaled by fog (saved first), the vertex format
// 6 (position, colour, one coordinate), one stage of the vertex colour times texture (or the colour alone), its alpha by
// the distance-fade ramp in a second stage, additive blend, no culling, depth test on and update off
void shoreSetGxState(cShoreGrids* shore, sTexture* texture, f32 fog, int) {
    if (shore->mpShoreChunk) {
        cViewer* view = gCurrentView;
        viewSaveFogValues(view);
        viewScaleFogValues(view, fog);
        viewUpdateAttachMatrices(view);
        gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetCurrentMtx(0);
        sGXIdCounters ids;
        gxIdCountersClear(&ids);
        textureClearBoundSlots();
        spriteResetDrawState();
        tevSetUpSingleStage();
        if (gGraphicsState.mChan[0].mCtrl != 0x8004 || gGraphicsState.mChan[2].mCtrl != 0x8004) {
            gGraphicsState.mChan[0].mCtrl = 0x8004;
            gGraphicsState.mChan[2].mCtrl = 0x8004;
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        }
        if (gGraphicsState.mCull) {
            gGraphicsState.mCull = 0;
            GXSetCullMode(GX_CULL_NONE);
        }
        if (gGraphicsState.mBlendMode != 0x531) {
            gGraphicsState.mBlendMode = 0x531;
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
        }
        u32 stage = gxIdCountersNextTevStage(&ids);
        if (texture) {
            u32 coord = gxIdCountersNextTexGen(&ids);
            u32 map = gxIdCountersNextTexMap(&ids);
            textureBindToSlot(texture, map);
            setTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
            setTevColorIn(stage, 15, 8, 10, 15);
            setTevAlphaIn(stage, 7, 4, 5, 7);
            setTevOrder(stage, coord, map, 4);
            textureSetWrapModesIfChanged(texture, 1, 0);
        } else {
            setTevColorIn(stage, 15, 15, 15, 10);
            setTevAlphaIn(stage, 7, 7, 7, 5);
            setTevOrder(stage, 0xFF, 0xFF, 4);
        }
        setTevColorOp(stage, 0, 0, 0, 1, 0);
        setTevAlphaOp(stage, 0, 0, 0, 1, 0);
        u32 fade = gxIdCountersNextTevStage(&ids);
        u32 coord = gxIdCountersNextTexGen(&ids);
        shore->mMtx1C = gxIdCountersNextTexMtx(&ids);
        u32 map = gxIdCountersNextTexMap(&ids);
        setTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_POS, shore->mMtx1C, 0, 0x7D);
        textureBindToSlot(gAlphaDistFadeRampTexture, ids.mTexMaps - 1);
        setTevColorIn(fade, 15, 15, 15, 0);
        setTevAlphaIn(fade, 7, 0, 4, 7);
        setTevColorOp(fade, 0, 0, 0, 1, 0);
        setTevAlphaOp(fade, 0, 0, 0, 1, 0);
        setTevOrder(fade, coord, map, 4);
        gxIdCountersApplyToGX(&ids);
        GXSetZScaleOffset(0.9999f, 0.0f);
        drawStateSetDepthTest(1);
        drawStateSetDepthUpdate(0);
    }
}

// One point of a shoreline (8 bytes): the position from the line's origin and the distance along the line in 1/128 units,
// the normal towards the water in 1/127 units
struct sShorePoint {
  s16 x;
  s16 z;
  s16 distance;
  s8 nx;
  s8 nz;
};

// A shoreline of the 'SHOR' chunk data: the header, then mCount points; the next line follows the points and a
// line of no points ends them
struct sShoreLine {
  s32 mCount;
  f32 mLength;
  u8 pad_08[2];
  u8 mRestart;             // the passes start a new strip at this line
  u8 mOpen;                // its last point does not join the next line's second
  f32 mDistance;           // the distance of the first point
  f32 mOriginX;
  f32 mOriginZ;
  f32 mMinX;
  f32 mMaxX;
  f32 mMinZ;
  f32 mMaxZ;
  sShorePoint mPoints[1];
};

f32 mathSine(f32 angle);

// v scaled to length 1; shorter than 1e-6, zero
static inline void normaliseXyz(sVector3& v) {
    f32 lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (lengthSq > 0.0f) {
        f32 length = fastSqrt(lengthSq);
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            v.x *= inverse;
            v.y *= inverse;
            v.z *= inverse;
        } else {
            v.x = v.y = v.z = 0.0f;
        }
    }
}

// the surf along the shorelines: each line in the view gets `passes` (at most 8) triangle strips, each pass a
// wave of its own phase: the outer edge on the line (slid up the land by slide when it is above 0), the inner edge out
// along the normals by width times the wave's height (minWave .. 1, sin^4 over the distance along the line); the texture's
// u runs with the distance, v is 0 outside and 1 inside; alpha falls with the wave unless solid. A strip carries on into
// the next line when the line is not open; the inner edge keeps its last point where it would fold back.
void shoreDrawSurf(cShoreGrids* shore, f32 level, f32 opacity, f32 width, f32 waveScale, f32, f32 uScale, u8 solid, f32,
                 u32 passes, f32 minWave, f32 slide) {
    f32 phase;
    f32 x;
    f32 inX;
    f32 inZ;
    f32 z;
    sVector4 box[2];
    box[0].x = box[0].y = box[0].z = -1.0f;
    box[1].x = box[1].y = box[1].z = 1.0f;
    box[0].w = box[1].w = 1.0f;
    f32 rest = 1.0f - minWave;
    if (shore->mpShoreChunk && passes) {
        if (passes > 8) {
            passes = 8;
        }
        u32 state[8];
        f32 baseX[8][2];
        f32 innerX[8][2];
        f32 baseZ[8][2];
        f32 innerZ[8][2];
        Mtx m;
        PSMTXTrans(m, 0.0f, level, 0.0f);
        PSMTXConcat(gCurrentView->mViewMatrix, m, m);
        GXLoadPosMtxImm(m, 0);
        cViewer* view = gCurrentView;
        sVector4 position(0.0f, level, 0.0f, 0.0f);
        sVector4 offset = psSub3(view->mAttach.mPosition, position);
        f32 scale = -1.0f / (view->mFarClip - view->mAlphaDistance);
        f32 depth = psDot3Pair(psLoadPair(&offset), offset.z, &view->mAttach.mForward);
        depth += view->mFarClip;
        f32 shift = scale * -depth;
        f32 matrix[2][4] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
        matrix[0][0] = view->mAttach.mForward.x * scale;
        matrix[0][1] = view->mAttach.mForward.y * scale;
        matrix[0][2] = view->mAttach.mForward.z * scale;
        matrix[0][3] = shift;
        GXLoadTexMtxImm(matrix, shore->mMtx1C, GX_MTX_2x4);

        sShoreLine* line = (sShoreLine*)shore->mpShoreChunk;
        for (int i = 0; i < passes; i++) {
            state[i] = 0;
        }
        int count;
        while ((count = line->mCount) != 0) {
            sShorePoint* points = line->mPoints;
            sShoreLine* next = (sShoreLine*)(points + count);
            box[0].x = line->mMinX - width;
            box[0].z = line->mMinZ - width;
            box[1].x = line->mMaxX + width;
            box[1].z = line->mMaxZ + width;
            box[0].y = level - 1.0f;
            box[1].y = 1.0f + level;
            if ((u32)(frustumClassifyBox(&gCurrentView->mFrustum, box) - 1) <= 1) {
                f32 length = line->mLength * waveScale;
                f32 k = 3.1415927f * (f32)floor(length / 3.1415927f) / length;
                for (int pass = 0; pass < passes; pass++) {
                    sShorePoint* point = points;
                    phase = shore->mAngle + 3.1415927f * (f32)pass / (f32)passes;
                    if (line->mRestart) {
                        state[pass] = 0;
                    }
                    u32 vertices = count * 2;
                    if (state[pass] == 1) {
                        vertices++;
                    }
                    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, vertices);
                    for (int i = 0; i < count; i++, point++) {
                        f32 distance = 0.0078125f * point->distance + line->mDistance;
                        f32 s = mathSine(k * (distance * waveScale) + phase);
                        s = s * s;
                        f32 wave = s * (rest * s) + minWave;
                        f32 u = distance * uScale + ((f32)pass * (f32)passes + shore->mPhase);
                        u8 alpha;
                        if (solid) {
                            alpha = 0xFF;
                        } else {
                            alpha = 255.0f * (1.0f - wave) * opacity;
                        }
                        f32 out = 0.007874016f * (width * wave);
                        x = 0.0078125f * point->x + line->mOriginX;
                        z = 0.0078125f * point->z + line->mOriginZ;
                        f32 y = 0.0f;
                        f32 outerX = x;
                        f32 outerZ = z;
                        if (slide > 0.0f) {
                            f32 nx = 0.007874016f * point->nx;
                            f32 nz = 0.007874016f * point->nz;
                            y = slide * psSqrtNewton(1.0f - nx * nx - nz * nz);
                            outerX = x - slide * nx;
                            outerZ = z - slide * nz;
                        }
                        sShorePoint* nextPoint;
                        sShoreLine* nextLine;
                        nextLine = line;
                        nextPoint = 0;
                        f32 dot = 0.0f;
                        if (i < count - 1) {
                            nextPoint = point + 1;
                        } else if (!line->mOpen) {
                            nextLine = next;
                            nextPoint = &next->mPoints[1];
                        }
                        if (nextPoint && state[pass] == 1) {
                            f32 nextDistance = 0.0078125f * nextPoint->distance + nextLine->mDistance;
                            f32 t = mathSine(k * (nextDistance * waveScale) + phase);
                            t = t * t;
                            f32 nextOut = 0.007874016f * (width * (t * (rest * t) + minWave));
                            f32 nextX = 0.0078125f * nextPoint->x + nextLine->mOriginX;
                            f32 nextZ = 0.0078125f * nextPoint->z + nextLine->mOriginZ;
                            f32 px = nextPoint->nx * nextOut + nextX;
                            f32 pz = nextPoint->nz * nextOut + nextZ;
                            inX = (px + innerX[pass][0]) / 2.0f;
                            inZ = (pz + innerZ[pass][0]) / 2.0f;
                            sVector3 toMiddle;
                            toMiddle.x = inX - innerX[pass][0];
                            toMiddle.y = 0.0f;
                            toMiddle.z = inZ - innerZ[pass][0];
                            sVector3 along;
                            along.x = baseX[pass][0] - baseX[pass][1];
                            along.y = 0.0f;
                            along.z = baseZ[pass][0] - baseZ[pass][1];
                            normaliseXyz(toMiddle);
                            normaliseXyz(along);
                            dot = toMiddle.x * along.x + toMiddle.z * along.z;
                            if (dot < 0.0f) {
                                inX = innerX[pass][0];
                                inZ = innerZ[pass][0];
                            }
                        } else {
                            inX = point->nx * out + x;
                            inZ = point->nz * out + z;
                            state[pass] = 0;
                        }
                        f32 outer = 0.0f;
                        f32 inner = 1.0f;
                        if (state[pass] == 1 && i == 0) {
                            GXPosition3f32(innerX[pass][0], 0.0f, innerZ[pass][0]);
                            GXColor4u8(0xFF, 0xFF, 0xFF, alpha);
                            GXTexCoord2f32(u, inner);
                        }
                        GXPosition3f32(outerX, y, outerZ);
                        GXColor4u8(0xFF, 0xFF, 0xFF, alpha);
                        GXTexCoord2f32(u, outer);
                        baseX[pass][1] = baseX[pass][0];
                        baseZ[pass][1] = baseZ[pass][0];
                        GXPosition3f32(inX, 0.0f, inZ);
                        GXColor4u8(0xFF, 0xFF, 0xFF, alpha);
                        GXTexCoord2f32(u, inner);
                        baseX[pass][0] = x;
                        baseZ[pass][0] = z;
                        if (dot >= 0.0f) {
                            innerX[pass][1] = innerX[pass][0];
                            innerZ[pass][1] = innerZ[pass][0];
                            innerX[pass][0] = inX;
                            innerZ[pass][0] = inZ;
                        }
                        if (i > 0 && nextPoint) {
                            state[pass] = 1;
                        }
                    }
                }
            } else {
                for (int i = 0; i < passes; i++) {
                    state[i] = 0;
                }
            }
            line = next;
        }
    }
}

void shoreAdvanceAngleAndPhase(cShoreGrids* shore, f32 angle, f32 phase) {
    f32 value = shore->mAngle + angle;
    shore->mAngle = value;
    if (value > 6.2831855f) {
        shore->mAngle = value - 6.2831855f;
    }
    value = shore->mPhase + phase;
    shore->mPhase = value;
    if (value > 1.0f) {
        shore->mPhase = value - 1.0f;
    }
}

void shoreRestoreGxState(cShoreGrids* shore) {
    if (shore->mpShoreChunk) {
        if (gGraphicsState.mNumIndStages) {
            gGraphicsState.mNumIndStages = 0;
            GXSetNumIndStages(0);
        }
        if (gGraphicsState.mZCompLoc != 1) {
            gGraphicsState.mZCompLoc = 1;
            GXSetZCompLoc(1);
        }
        GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z16, 0);
        textureClearBoundSlots();
        spriteResetDrawState();
        GXSetZScaleOffset(1.0f, 0.0f);
        drawStateSetDepthTest(1);
        drawStateSetDepthUpdate(1);
        cViewer* view = gCurrentView;
        viewRestoreFogValues(view);
        viewUpdateAttachMatrices(view);
    }
}

}
