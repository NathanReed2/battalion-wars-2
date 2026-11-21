// The shore grids: the shore chunk and the animation of the shore textures.
#ifndef GAME_CSHOREGRIDS_H
#define GAME_CSHOREGRIDS_H

#include "game/gtypes.h"

class cDecal;

class cFlatDecal;
class cHeightField;
struct cProbeHit;
class cShoreEffectsState;
class cWorld;
struct sGXIdCounters;
struct sQuad;
struct sTexture;
struct sVec2;
struct sVector4;

class cKeptDecal;

class cViewer;

class cShoreGrids {
public:
    cShoreGrids();
    ~cShoreGrids();

  u8 pad_0000[0x10];
  void* mpShoreChunk;            // the 'SHOR' chunk data
  f32 mAngle;                // wraps at 2 pi
  f32 mPhase;                // wraps at 1
  u32 mMtx1C;                // the texture matrix id of the distance-fade stage
};

extern "C" {
void viewUpdateMatrices(cViewer* view);
int decalSetColourOfOwner(cKeptDecal* decal, void* owner, const u8* colour);
void viewClearCurrent(cViewer*);
void viewMakeCurrent(cViewer* view);
void viewSetClearColour(cViewer* view, const void* colour);
f32 videoLayoutXToScreenX(f32 x);
void shoreAdvanceAngleAndPhase(cShoreGrids* shore, f32 angle, f32 phase);
void viewSet2D(cViewer* view, u32 flat);
f32 vec2SquaredLength(const sVec2* v);
f32 viewZoomFromFov(cViewer*, f32 fov);
int decalCreateIfFlat(void* owner, cProbeHit* centre, cProbeHit* corners, const void* colour, u8 flags, cWorld* world, u32 sprite, const sQuad* quad, u8 a, u8 b, u32 c);
s32 gxIdCountersNextIndMtx(sGXIdCounters* ids);
s32 gxIdCountersNextIndStage(sGXIdCounters* ids);
s32 gxIdCountersNextPtTexMtx(sGXIdCounters* ids);
s32 gxIdCountersNextTevStage(sGXIdCounters* ids);
s32 gxIdCountersNextTexGen(sGXIdCounters* ids);
s32 gxIdCountersNextTexMap(sGXIdCounters* ids);
s32 gxIdCountersNextTexMtx(sGXIdCounters* ids);
sVec2 vec2Add(const sVec2* a, const sVec2* b);
sVec2 vec2Scale(const sVec2* v, f32 s);
void decalListPushFront(cFlatDecal* decal, cFlatDecal** head, cFlatDecal** tail);
void effectsStateAddDistanceFadePass(cShoreEffectsState* state);
void effectsStateAddPositionalPass(cShoreEffectsState* state, f32 a, f32 b);
void effectsStateAddScreenCopyPass(cShoreEffectsState* state);
void effectsStateAddScrollingPass1(cShoreEffectsState* state, f32 scale, f32 offset);
void effectsStateAddScrollingPass2(cShoreEffectsState* state, sTexture* texture, f32 scale);
void effectsStateAddTexturePass(cShoreEffectsState* state, sTexture* texture, f32 alpha);
void effectsStateCreateRamp(cShoreEffectsState* state);
void effectsStateLoadDistanceFadeMtx(cShoreEffectsState* state, const sVector4* position);
void heightFieldSetUp(cHeightField* field);
void shoreDrawTile(const sVector4* position);
void texMtxStateApplyCounters(cShoreEffectsState* state);
void texMtxStateClear(cShoreEffectsState* state);
void texMtxStateLoadPositional(cShoreEffectsState* state, const f32* position);
void texMtxStateLoadScrolling1(cShoreEffectsState* state, f32* position);
void texMtxStateLoadScrolling2(cShoreEffectsState* state, f32* position);
void vec2CopyShore(sVec2* to, const sVec2* from);
void viewClearRect(cViewer* view, const u8* colour, int, int layout);
void viewSetClipRect(cViewer* view, const sVec2* size, const sVec2* origin);
void viewSetGXProjection(cViewer* view);
void viewSetWaterTexMatrix(cViewer* view, u32 id);
void viewSetZoom(cViewer* view, f32 zoom);
void waterLoadSurfaceTexMtx(void*, u32 id);
void gxResetToDirectTev();
void shoreBeginDraw(void*, sTexture* texture, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f);
void shoreRestoreGxState(cShoreGrids* shore);
void shoreSetGxState(cShoreGrids* shore, sTexture* texture, f32 fog, int);
f32 videoLayoutWidthToScreenWidth(f32 width);  // EU only
f32 videoScreenXToLayoutX(f32 x);
void viewGetClipRectCorners(cViewer* view, s16* topLeft, s16* bottomRight);
void viewRestoreFogValues(cViewer* view);
void viewSaveFogValues(cViewer* view);
void viewScaleFogValues(cViewer* view, f32 factor);
void viewUpdateAttachMatrices(cViewer* view);
void viewZoomTakeMin(cViewer* view, f32 zoom);
}

extern cViewer* gCurrentView;  // the view being drawn
extern u32 gRenderFlags;  // render flags: 0x8000 reflects objects

extern "C" {
int viewCreateFreelist(u32 count);  // 0 when there is no slot
void effectsStateReleaseTexture(cShoreEffectsState* state);
void gxIdCountersApplyToGX(sGXIdCounters* ids);
void gxIdCountersClear(sGXIdCounters* ids);
void heightFieldApplySources(cHeightField* field);
void heightFieldBuildNormalLevel(cHeightField* field, u32 size, f32* __restrict heights, void* buffer, f32 strength);
void heightFieldBuildNormalMips(cHeightField* field, f32 strength);
void heightFieldReleaseTexture(cHeightField* field);
void heightFieldStepWaves(cHeightField* field);
void heightFieldUpdate(cHeightField* field, int update, f32 strength);
void linkedListUnlinkNode(cDecal* decal, void* headSlot, void* tailSlot);
void screenGetCorners(s16* topLeft, s16* bottomRight);
void shoreClearChunkData(cShoreGrids* shore);
void viewApplyToGX(cViewer* view);
void viewDeleteAll();
void viewInit(cViewer* view, const sVec2* size, const sVec2* origin);
void viewUpdateProjection(cViewer* view);
f32 viewProjectPointToScreen(cViewer* __restrict view, sVector4* point);  // returns the point's perspective scale
}

extern u8 gWideScreen;  // wide screen: 4:3 layouts are squeezed to 0.75

extern "C" {
void viewSetClipRectFromCorners(cViewer* view, const s16* topLeft, const s16* bottomRight);
void shoreInit();
void shoreReleaseResources();
void shoreSetChunkData(void* shore, void* data);  // 'SHOR' chunk
void shoreDrawSurf(cShoreGrids* shore, f32 level, f32 opacity, f32 width, f32 waveScale, f32, f32 uScale, u8 solid, f32, u32 passes, f32 minWave, f32 slide);  // the shoreline passes
}

#endif
