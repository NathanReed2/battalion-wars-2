// The render target and its pass and the view frustum.
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimChannel.h"
#include "game/sLight.h"
#include "game/skinning_calls.h"
#include "game/msl_math_calls.h"
#include "game/net/libc.h"
#include "game/sprite_calls.h"
#include "game/texture_layer_calls.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cRenderTarget.h"
#include "game/cFrustum.h"
#include "game/cTextureRenderTarget.h"
#include "game/cTextureCopy.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/cMatrix4x4.h"
#include "game/tree_walks.h"
#include "game/cPolynode.h"
#include "game/cSkydome.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cJoint.h"
#include "game/cCollisionMesh.h"
#include "game/sDrawFlags.h"
#include "game/cAnimatedModel.h"
#include "game/sPointLight.h"
#include "game/sVector4.h"
#include "game/cCompoundFileLoader.h"
#include "game/gx_fifo.h"
#include "game/sLockedCache.h"
#include "game/sprite_unit_calls.h"
#include "revolution/OS.h"
#include "game/net/sVec2.h"
#include "game/sQuatInterp.h"
#include "game/cBucketSortQueue.h"
#include "game/sHeapArena.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/sKeyTrack.h"
#include "game/cAnimJoint.h"
#include "game/cAnimationStretchBlend.h"
#include "game/video.h"
#include "game/drawState.h"
#include "game/cWeapon.h"
#include "game/cDestroyableObject.h"
#include "game/fxMath.h"
#include "game/textureLayer.h"

extern sGraphicsState gGraphicsState;

extern cViewer* gCurrentView;                  // the current view

extern u8* gTargetPassVertices;                            // 0x40 vertex blocks of 0xC30 bytes

extern u32 gTargetPassDisplayListSize;                            // size of the display list

extern void* gTargetPassDisplayList;                          // the display list

extern u32 gRenderTargetTexture;

extern cViewer* gTargetPassView;                  // the view of the target pass

extern cViewer* gTargetPassSavedView;

extern "C" {
void viewClearRect(cViewer* view, void* extra, int a, int b);
}

f32 gSunAntiSunSpecularStrength[2] = {0.5f, 0.0f};

extern u8 gJointViewPlaneTest;

extern const sVec2 kVec2Zero;

// SDK and engine functions of the target pass
extern "C" {
void viewSetOrthographicVolume(cViewer* view, const f32* volume);
}

cRenderTarget::cRenderTarget(u32 width, u32 height) {
    mWidth = width;
    mpTarget = 0;
    mHeight = height;
    renderTargetCreateTexture(this, width, height);
}

cRenderTarget::~cRenderTarget() {
    if (mpTarget) {
        delete mpTarget;
        mpTarget = 0;
    }
}

void* cRenderTarget::operator new(u32 size) {
    return heapAlloc(size, gCurrentMemoryFrame, 4);
}

void cRenderTarget::operator delete(void*) {}

extern "C" void renderTargetCreateTexture(cRenderTarget* target, u32 width, u32 height) {
    target->mWidth = width;
    target->mHeight = height;
    cTextureRenderTarget* texture = new cTextureRenderTarget;
    target->mpTarget = texture;
    texture->create(target->mWidth, target->mHeight, 6, 0);
    sTexture* image = renderTargetGetTexture(target);
    textureSetWrapModesIfChanged(image, 0, 0);
    textureSetFilters(image, 1, 1);
    gRenderTargetTexture = (u32)image;
}

extern "C" sTexture* renderTargetGetTexture(cRenderTarget* target) {
    if (target->mpTarget) {
        return target->mpTarget->mTexture;
    }
    return 0;
}

extern "C" void targetPassStart() {
    targetPassBuildDisplayList();
}

extern "C" void targetPassStop() {}

// a new orthographic view over the target's size, no texture, one colour channel
extern "C" void targetPassBegin(cRenderTarget* target) {
    gTargetPassSavedView = gCurrentView;
    if (gTargetPassSavedView) {
        viewClearCurrent(gTargetPassSavedView);
    }
    sVec2 size;
    size.x = (f32)target->mWidth;
    size.y = (f32)target->mHeight;
    gTargetPassView = new cViewer(&size, &kVec2Zero);
    f32 volume[6];
    volume[0] = -1.0f;
    volume[1] = 1.0f;
    volume[2] = -1.0f;
    volume[3] = 1.0f;
    volume[4] = 1.0f;
    volume[5] = 15.0f;
    viewSetOrthographicVolume(gTargetPassView, volume);
    viewMakeCurrent(gTargetPassView);
    memcpy(gTargetPassView->mViewMatrix, gTargetPassSavedView->mViewMatrix, 0x30);
    gxResetToDefaultDrawState();
    if (gAlphaTestMode != 0 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(0, 0);
    }
    drawStateSetBlendMode(4);
    GXColor black;
    black.r = 0;
    black.g = 0;
    black.b = 0;
    black.a = 0;
    viewClearRect(gTargetPassView, &black, 1, 0);
    if (gGraphicsState.mDstAlphaEnable || gGraphicsState.mDstAlpha) {
        gGraphicsState.mDstAlphaEnable = 0;
        gGraphicsState.mDstAlpha = 0;
        GXSetDstAlpha(0, 0);
    }
    if (gGraphicsState.mPixelFmt != 1 || gGraphicsState.mZFmt != 0) {
        gGraphicsState.mPixelFmt = 1;
        gGraphicsState.mZFmt = 0;
        GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
    }
    if (gGraphicsState.mNumTevStages != 1) {
        gGraphicsState.mNumTevStages = 1;
        GXSetNumTevStages(1);
    }
    if (gGraphicsState.mNumTexGens != 0) {
        gGraphicsState.mNumTexGens = 0;
        GXSetNumTexGens(0);
    }
    if (gGraphicsState.mNumChans != 1) {
        gGraphicsState.mNumChans = 1;
        GXSetNumChans(1);
    }
    if (gGraphicsState.mNumIndStages != 0) {
        gGraphicsState.mNumIndStages = 0;
        GXSetNumIndStages(0);
    }
    if (gGraphicsState.mStage[0].mTevOrder != 0x8FFFF) {
        gGraphicsState.mStage[0].mTevOrder = 0x8FFFF;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    }
    if (!(gGraphicsState.mDirectMask & 1)) {
        GXSetTevDirect(GX_TEVSTAGE0);
        gGraphicsState.mDirectMask |= 1;
    }
    tevStageSetInputsForMode(0, 4);
    gxClearVtxDescCached();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_NRM, GX_POS_XY, GX_F32, 0);
    Mtx identity;
    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, 0);
    GXLoadNrmMtxImm(identity, 0);
    GXSetCurrentMtx(0);
}

extern "C" void renderSetSunAntiSunSpecularStrength(f32 value) {
    gSunAntiSunSpecularStrength[0] = value;
}

struct sFloat3 {
    f32 x;
    f32 y;
    f32 z;
};

// a vertex of the disc: its position and its normal
struct sDiscPoint {
    sFloat3 mPosition;
    sFloat3 mNormal;
};

extern const GXColor sChannel0Material = {0xFF, 0xFF, 0xFF, 0xFF};

// normalises xyz in place; a vector shorter than 1e-6 becomes zero
static inline void normalise(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    } else {
        v.x = v.y = v.z = 0.0f;
    }
}

// the GX channel colours through the state cache: a call only when the cached word differs
static inline void chanSetAmbColour(GXChannelID channel, const GXColor& colour) {
    if (*(u32*)&colour != gGraphicsState.mChan[channel].mAmbient) {
        gGraphicsState.mChan[channel].mAmbient = *(u32*)&colour;
        GXSetChanAmbColor(channel, colour);
    }
}

static inline void chanSetMatColour(GXChannelID channel, const GXColor& colour) {
    if (*(u32*)&colour != gGraphicsState.mChan[channel].mMaterial) {
        gGraphicsState.mChan[channel].mMaterial = *(u32*)&colour;
        GXSetChanMatColor(channel, colour);
    }
}

// by value: the call passes the word the compare loaded instead of reading the colour again
static inline void chanSetMatColourV(GXChannelID channel, GXColor colour) {
    if (*(u32*)&colour != gGraphicsState.mChan[channel].mMaterial) {
        gGraphicsState.mChan[channel].mMaterial = *(u32*)&colour;
        GXSetChanMatColor(channel, colour);
    }
}

extern "C" void targetPassSetupLights() {
    sLight* first = &gSceneLights[0];
    sLight* second = &gSceneLights[1];
    GXColor material;
    material.r = 0xFF;
    material.g = 0xFF;
    material.b = 0xFF;
    material.a = 0xFF;
    psScaleColourRgba(&material, gSunAntiSunSpecularStrength[0]);
    sVector4 firstDirection;
    sVector4 secondDirection;
    psCopyVec4Pairs(firstDirection, first->mDirection);
    psCopyVec4Pairs(secondDirection, second->mDirection);
    lightCalcViewDirection(first, &firstDirection.x);
    lightCalcViewDirection(second, &secondDirection.x);
    normalise(firstDirection);
    normalise(secondDirection);
    GXLightObj firstObject;
    GXLightObj secondObject;
    GXInitSpecularDir(&firstObject, firstDirection.x, firstDirection.y, firstDirection.z);
    GXInitSpecularDir(&secondObject, secondDirection.x, secondDirection.y, secondDirection.z);
    GXColor firstColour = first->mColour;
    GXColor secondColour = second->mColour;
    psScaleColourRgbKeep(&firstColour, 2.0f);
    psScaleColourRgb(&secondColour, 2.0f);
    GXInitLightColor(&firstObject, firstColour);
    GXInitLightColor(&secondObject, secondColour);
    f32 firstAttn = first->mShininess;
    GXInitLightAttn(&firstObject, 0.0f, 0.0f, 1.0f, firstAttn / 2.0f, 0.0f, 1.0f - firstAttn / 2.0f);
    f32 secondAttn = second->mShininess;
    GXInitLightAttn(&secondObject, 0.0f, 0.0f, 1.0f, secondAttn / 2.0f, 0.0f, 1.0f - secondAttn / 2.0f);
    GXLoadLightObjImm(&firstObject, GX_LIGHT0);
    GXLoadLightObjImm(&secondObject, GX_LIGHT1);
    GXColor material0 = sChannel0Material;
    GXColor black;
    *(u32*)&black = 0;
    chanSetAmbColour(GX_COLOR0, black);
    chanSetMatColour(GX_COLOR0, material0);
    chanSetAmbColour(GX_ALPHA0, black);
    chanSetMatColourV(GX_ALPHA0, material);
    if (gGraphicsState.mChan[0].mCtrl != 0xA019) {
        gGraphicsState.mChan[0].mCtrl = 0xA019;
        GXSetChanCtrl(GX_COLOR0, 1, GX_SRC_REG, GX_SRC_REG, (GXLightID)3, GX_DF_CLAMP, GX_AF_NONE);
    }
    if (gGraphicsState.mChan[2].mCtrl != 0x19) {
        gGraphicsState.mChan[2].mCtrl = 0x19;
        GXSetChanCtrl(GX_ALPHA0, 1, GX_SRC_REG, GX_SRC_REG, (GXLightID)3, GX_DF_NONE, GX_AF_SPEC);
    }
}

// the shared vertices and display list of the target pass: 64 blocks of 65 records, each record two
// points (position, normal) of a disc (x, y, z of the unit hemisphere, positions at depth -2)
extern "C" void targetPassBuildDisplayList() {
    f32 y2;
    u32 row;
    u32 column;
    heapAlignTop(0x40, 0, 4);
    gTargetPassVertices = (u8*)heapAlloc(0x30C00, 0, 4);
    u32 index;
    for (row = 0, index = 0; row < 0x40; row++) {
        for (column = 0; column <= 0x40; column++) {
            f32 y = 2.0f * (f32)row / 64.0f - 1.0f;
            f32 x = 2.0f * (f32)column / 64.0f - 1.0f;
            f32 d = y * y + x * x;
            f32 z;
            if (d < 1.0f) {
                z = 1.0f - d;   // two statements
                z = sqrt(z);
            } else {
                z = 0.0f;
            }
            sFloat3 position;
            position.x = y;
            position.y = x;
            position.z = -2.0f;
            sFloat3 normal;
            normal.x = y;
            normal.y = x;
            normal.z = z;
            ((sDiscPoint*)gTargetPassVertices)[index].mPosition = position;
            ((sDiscPoint*)gTargetPassVertices)[index].mNormal = normal;
            y2 = 2.0f * (f32)(row + 1) / 64.0f - 1.0f;
            f32 d2 = y2 * y2 + x * x;
            f32 z2;
            if (d2 < 1.0f) {
                z2 = 1.0f - d2;
                z2 = sqrt(z2);
            } else {
                z2 = 0.0f;
            }
            position.x = y2;
            position.y = x;
            position.z = -2.0f;
            normal.x = y2;
            normal.y = x;
            normal.z = z2;
            ((sDiscPoint*)gTargetPassVertices)[index + 1].mPosition = position;
            ((sDiscPoint*)gTargetPassVertices)[index + 1].mNormal = normal;
            index += 2;
        }
    }
    DCFlushRange(gTargetPassVertices, 0x30C00);
    gTargetPassDisplayList = heapAlloc(0x200, 0, 4);
    memset(gTargetPassDisplayList, 0, 0x200);
    DCInvalidateRange(gTargetPassDisplayList, 0x200);
    GXBeginDisplayList(gTargetPassDisplayList, 0x200);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, 0x82);
    for (u32 pair = 0; pair < 0x41; pair++) {
        gGxFifo.uc = pair * 2;
        gGxFifo.uc = pair * 2;
        gGxFifo.uc = pair * 2 + 1;
        gGxFifo.uc = pair * 2 + 1;
    }
    gTargetPassDisplayListSize = GXEndDisplayList();
}

extern "C" void targetPassDrawBlocks() {
    u32 offset = 0;
    u32 size = gTargetPassDisplayListSize;
    for (u32 i = 0; i < 0x40; i++) {
        u8* block = gTargetPassVertices + offset;
        GXSetArray(GX_VA_POS, block, 0x18);
        GXSetArray(GX_VA_NRM, block + 0xC, 0x18);
        GXCallDisplayList(gTargetPassDisplayList, size);
        offset += 0xC30;
    }
}

extern "C" void targetPassDraw(cRenderTarget* target) {
    targetPassSetupLights();
    targetPassDrawBlocks();
    sTexture* image = renderTargetGetTexture(target);
    if (image) {
        cTextureCopy area;
        area.setCopyRect(0, 0, target->mWidth, target->mHeight);
        area.setCopyTexture(image);
        area.copyToTexture(1, 1, 1);
    }
}

extern "C" void targetPassEnd(cRenderTarget*) {
    if (gTargetPassView) {
        viewClearCurrent(gTargetPassView);
        delete gTargetPassView;
        gTargetPassView = 0;
    }
    videoApplyRenderMode(1);
    if (gTargetPassSavedView) {
        viewMakeCurrent(gTargetPassSavedView);
        viewClearRect(gTargetPassSavedView, (u8*)gTargetPassSavedView + 0x608, 1, 0);
    }
    gTargetPassSavedView = 0;
    lightsMarkPositionDirty();
    u32 i;
    sLight* light = gSceneLights;
    for (i = 0; i < 2; i++) {
        if (light->mFlags) {
            lightLoadToGX(light, i);
            light->mFlags = 0;
        }
        light++;
    }
}

cFrustum::cFrustum() {
    mMin.v[0] = mMin.v[1] = mMin.v[2] = -1.0f;
    mMax.v[0] = mMax.v[1] = mMax.v[2] = 1.0f;
    mMin.v[3] = mMax.v[3] = 1.0f;
}

cFrustum::~cFrustum() {}

extern "C" int frustumClassifySphere(const cFrustum* frustum, register const sVector4* sphere) {
    register f32 centreXy, centreZw;
    f32 x = sphere->x;
    f32 radius = sphere->w;
    f32 y = sphere->y;
    f32 z = sphere->z;
    if (x + radius < frustum->mMin.v[0] || x - radius > frustum->mMax.v[0]
        || z + radius < frustum->mMin.v[2] || z - radius > frustum->mMax.v[2]
        || y + radius < frustum->mMin.v[1] || y - radius > frustum->mMax.v[1]) {
        return 0;
    }
    register const void* centreHigh = &sphere->z;
    PS_LOAD_PAIR_INTO(centreXy, sphere);
    PS_LOAD_PAIR_INTO(centreZw, centreHigh);
    int result = 2;
    for (int i = 0; i < 6; i++) {
        const f32* plane = frustum->mPlanes.p[i].r.v;
        register f32 planeZw;
        register const f32* planeHigh = plane + 2;
        PS_LOAD_PAIR_INTO(planeZw, planeHigh);
        f32 distance = psPlaneDistancePairs(plane, planeZw, centreXy, centreZw);
        if (distance < -radius) {
            return 0;
        }
        if (distance < radius) {
            result = 1;
        }
    }
    return result;
}

// whether the box touches the frustum's bounding box
static inline int boundsOverlap(const cFrustum* frustum, const sVector4& low, const sVector4& high) {
    if (frustum->mMin.v[0] > high.x || frustum->mMax.v[0] < low.x
        || frustum->mMin.v[2] > high.z || frustum->mMax.v[2] < low.z
        || frustum->mMin.v[1] > high.y || frustum->mMax.v[1] < low.y) {
        return 0;
    }
    return 1;
}

// the plane tests of frustumClassifyBox: 0 = outside a plane, 1 = crosses one, 2 = inside all
static inline int classifyBoxAgainstPlanes(const cFrustum* frustum, const sVector4* box) {
    const sFrustumPlane* plane = frustum->mPlanes.p;
    int i;
    for (i = 0; i < 6; i++) {
        bool inside = psBoxPlaneDistFar(plane[i].r.v, box) > 0.0f;
        if (!inside) {
            return 0;
        }
    }
    for (i = 0; i < 6; plane++, i++) {
        bool inside = psBoxPlaneDistNear(plane->r.v, box) > 0.0f;
        if (!inside) {
            return 1;
        }
    }
    return 2;
}

extern "C" int frustumClassifyBox(const cFrustum* frustum, const sVector4* box) {
    const sVector4& low = box[0];
    const sVector4& high = box[1];
    if (!boundsOverlap(frustum, low, high)) {
        return 0;
    }
    return classifyBoxAgainstPlanes(frustum, box);
}
extern "C" int frustumOverlapsBoundingSphere(const cFrustum* frustum, const f32* sphere) {
    f32 distanceSq = psDistSq3BFirst(sphere, frustum->mBoundingSphere.v);
    f32 reach = sphere[3] + frustum->mBoundingSphere.v[3];
    f32 reachSq = reach * reach;
    return distanceSq < reachSq;
}

#include "game/physics_calls.h"
#include "game/cCutsceneSkip.h"
#include "game/cameraUpdate.h"
// ---- the view frustum (cFrustum): built from a camera ----

// the frustum corners and planes and a matrix row as vectors
#define CORNER(f, i) (*reinterpret_cast<sVector4*>((f)->mCorners[i].v))

#define CORNER_OF(f, i) (*reinterpret_cast<const sVector4*>((f)->mCorners[i].v))

#define PLANE(f, i) (*reinterpret_cast<sVector4*>((f)->mPlanes.p[i].r.v))

#define ROW(matrix, i) (*reinterpret_cast<sVector4*>((matrix).m[i]))

static inline void assign(sVector4* dst, const sVector4& source) {
    vec4Copy(dst, &source);
}

extern "C" void frustumBuildFromCamera(cFrustum* frustum, const cMatrix4x4* camera, const f32* range, const f32* extent, u8 orthographic,
                            f32 orthoShift) {
    sVector4 right;
    sVector4 up;
    sVector4 centre;
    sVector4 first;
    sVector4 second;
    __ct__8sVector4Fv(&right);
    __ct__8sVector4Fv(&up);
    __ct__8sVector4Fv(&centre);
    __ct__8sVector4Fv(&first);
    __ct__8sVector4Fv(&second);
    cMatrix4x4 view;
    matrixCopyByFloats(&view, camera);
    sVector4* planes = &PLANE(frustum, 0);
    if (orthographic) {
        cMatrix4x4 product;
        __ct__10cMatrix4x4Fv(reinterpret_cast<sMatrix*>(&product));
        cMatrix4x4 flip;
        matrixCopyByFloats(&flip, &gIdentityMatrix);
        flip.m[1][1] = -1.0f;
        flip.m[3][1] = 2.0f * orthoShift;
        matrixMultiply(reinterpret_cast<sMatrix*>(&product), reinterpret_cast<sMatrix*>(&view), reinterpret_cast<sMatrix*>(&flip));
        matrixCopy(reinterpret_cast<sMatrix*>(&view), reinterpret_cast<sMatrix*>(&product));
        // near slice (the y axis is flipped: the corners come in the other order)
        assign(&right, vec4Scale(ROW(view, 0), extent[0] * range[0]));
        assign(&up, vec4Scale(ROW(view, 1), extent[1] * range[0]));
        assign(&centre, vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), range[0])));
        assign(&CORNER(frustum, 2), vec3Sub(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 3), vec3Sub(vec3Add(centre, right), up));
        assign(&CORNER(frustum, 0), vec3Add(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 1), vec3Add(vec3Add(centre, right), up));
        // far slice
        assign(&right, vec4Scale(ROW(view, 0), extent[0] * range[1]));
        assign(&up, vec4Scale(ROW(view, 1), extent[1] * range[1]));
        assign(&centre, vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), range[1])));
        assign(&CORNER(frustum, 6), vec3Sub(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 7), vec3Sub(vec3Add(centre, right), up));
        assign(&CORNER(frustum, 4), vec3Add(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 5), vec3Add(vec3Add(centre, right), up));
    } else {
        assign(&right, vec4Scale(ROW(view, 0), extent[0] * range[0]));
        assign(&up, vec4Scale(ROW(view, 1), extent[1] * range[0]));
        assign(&centre, vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), range[0])));
        assign(&CORNER(frustum, 0), vec3Sub(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 1), vec3Sub(vec3Add(centre, right), up));
        assign(&CORNER(frustum, 2), vec3Add(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 3), vec3Add(vec3Add(centre, right), up));
        assign(&right, vec4Scale(ROW(view, 0), extent[0] * range[1]));
        assign(&up, vec4Scale(ROW(view, 1), extent[1] * range[1]));
        assign(&centre, vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), range[1])));
        assign(&CORNER(frustum, 4), vec3Sub(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 5), vec3Sub(vec3Add(centre, right), up));
        assign(&CORNER(frustum, 6), vec3Add(vec3Sub(centre, right), up));
        assign(&CORNER(frustum, 7), vec3Add(vec3Add(centre, right), up));
    }
    // the near and far planes face along the camera z row; their distance is taken at the centre of the slice
    vec4Copy(&planes[0], &ROW(view, 2));
    planes[0].w = 1.0f;
    vec3Normalize(&planes[0]);
    assign(&centre, vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), range[0])));
    planes[0].w = vec4DotXyz(&planes[0], &centre);
    assign(&planes[1], vectorNegate3(ROW(view, 2)));
    planes[1].w = 1.0f;
    vec3Normalize(&planes[1]);
    assign(&centre, vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), range[1])));
    planes[1].w = vec4DotXyz(&planes[1], &centre);
    // the four side planes: normal (first x second), distance taken at the camera position
    assign(&first, vec3Sub(CORNER_OF(frustum, 0), CORNER_OF(frustum, 4)));
    assign(&second, vec3Sub(CORNER_OF(frustum, 6), CORNER_OF(frustum, 4)));
    assign(&planes[2], vec4CrossXyz(first, second));
    planes[2].w = 1.0f;
    vec3Normalize(&planes[2]);
    planes[2].w = vec4DotXyz(&planes[2], &ROW(view, 3));
    assign(&first, vec3Sub(CORNER_OF(frustum, 7), CORNER_OF(frustum, 5)));
    assign(&second, vec3Sub(CORNER_OF(frustum, 1), CORNER_OF(frustum, 5)));
    assign(&planes[3], vec4CrossXyz(first, second));
    planes[3].w = 1.0f;
    vec3Normalize(&planes[3]);
    planes[3].w = vec4DotXyz(&planes[3], &ROW(view, 3));
    assign(&first, vec3Sub(CORNER_OF(frustum, 2), CORNER_OF(frustum, 6)));
    assign(&second, vec3Sub(CORNER_OF(frustum, 7), CORNER_OF(frustum, 6)));
    assign(&planes[4], vec4CrossXyz(first, second));
    planes[4].w = 1.0f;
    vec3Normalize(&planes[4]);
    planes[4].w = vec4DotXyz(&planes[4], &ROW(view, 3));
    assign(&first, vec3Sub(CORNER_OF(frustum, 5), CORNER_OF(frustum, 4)));
    assign(&second, vec3Sub(CORNER_OF(frustum, 0), CORNER_OF(frustum, 4)));
    assign(&planes[5], vec4CrossXyz(first, second));
    planes[5].w = 1.0f;
    vec3Normalize(&planes[5]);
    planes[5].w = vec4DotXyz(&planes[5], &ROW(view, 3));
    boundsSetFromVector4Points(reinterpret_cast<sBounds*>(frustum->mMin.v), &CORNER(frustum, 0), 8);
    // the sphere round the slice
    f32 span = range[1] - range[0];
    f32 wide = span * extent[0];
    sVector4 middle = vec4Make(0.0f, 0.0f, 0.5f * span + range[0], 0.0f);
    sVector4 edge = vec4Make(wide, wide, span, 0.0f);
    sVector4 reach = vec3Sub(middle, edge);
    f32 radius = vec3Length(&reach);
    sVector4 sphereCentre = vec3Add(ROW(view, 3), vec4ScaleInto(ROW(view, 2), 0.5f * span + range[0]));
    vec4Copy(reinterpret_cast<sVector4*>(frustum->mBoundingSphere.v), &sphereCentre);
    frustum->mBoundingSphere.v[3] = radius;
}

// moves the corner back along the normal of the plane
#define PULL_BACK(c, p) { sVector4 shift = vec4Scale(PLANE(frustum, p), amount); vec3SubInPlace(&CORNER(frustum, c), &shift); }

extern "C" f32 vec4DotXyz(const sVector4* a, const sVector4* b) {
    return psDot3BFirst(a, b);
}

extern "C" sVector4 vec4CrossXyz(const sVector4& a, const sVector4& b) {
    sVector4 out;
    f32 x = a.y * b.z - a.z * b.y;
    f32 y = a.z * b.x - a.x * b.z;
    f32 z = a.x * b.y - a.y * b.x;
    out.w = a.w;
    out.x = x;
    out.z = z;
    out.y = y;
    return out;
}

extern "C" void frustumOffsetPlanes(cFrustum* frustum, f32 amount) {
    PULL_BACK(0, 2);
    PULL_BACK(2, 2);
    PULL_BACK(4, 2);
    PULL_BACK(6, 2);
    PULL_BACK(1, 3);
    PULL_BACK(3, 3);
    PULL_BACK(5, 3);
    PULL_BACK(7, 3);
    PULL_BACK(2, 4);
    PULL_BACK(3, 4);
    PULL_BACK(6, 4);
    PULL_BACK(7, 4);
    PULL_BACK(0, 5);
    PULL_BACK(1, 5);
    PULL_BACK(4, 5);
    PULL_BACK(5, 5);
    PULL_BACK(0, 0);
    PULL_BACK(1, 0);
    PULL_BACK(2, 0);
    PULL_BACK(3, 0);
    PULL_BACK(4, 1);
    PULL_BACK(5, 1);
    PULL_BACK(6, 1);
    PULL_BACK(7, 1);
    PLANE(frustum, 0).w -= amount;
    PLANE(frustum, 1).w -= amount;
    PLANE(frustum, 2).w -= amount;
    PLANE(frustum, 3).w -= amount;
    PLANE(frustum, 4).w -= amount;
    PLANE(frustum, 5).w -= amount;
    frustum->mBoundingSphere.v[3] -= amount;
}

// from + (to - from) * s into dst
#define LERP_POINT(dst, from, to, s) assign(dst, vec3Add(from, vec4ScaleInto(vec3Sub(to, from), s)))

extern "C" void frustumMakeRayFromScreenPoint(const cFrustum* frustum, const sVec2* screen, sVector4* ray) {
    sVector4 low;
    sVector4 high;
    __ct__8sVector4Fv(&low);
    __ct__8sVector4Fv(&high);
    frustumUpdateCorners(frustum);
    LERP_POINT(&low, CORNER_OF(frustum, 2), CORNER_OF(frustum, 3), screen->x);
    LERP_POINT(&high, CORNER_OF(frustum, 0), CORNER_OF(frustum, 1), screen->x);
    LERP_POINT(&ray[0], low, high, screen->y);
    LERP_POINT(&low, CORNER_OF(frustum, 6), CORNER_OF(frustum, 7), screen->x);
    LERP_POINT(&high, CORNER_OF(frustum, 4), CORNER_OF(frustum, 5), screen->x);
    LERP_POINT(&ray[1], low, high, screen->y);
}

cViewer* gTargetPassView;

cViewer* gTargetPassSavedView;

u8* gTargetPassVertices;

u32 gTargetPassDisplayListSize;

void* gTargetPassDisplayList;

extern "C" void frustumUpdateCorners(const cFrustum*) {}
