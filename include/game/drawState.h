// The renderer's 2D draw state (tequilaDrawState): blank sprite, draw pass, fog, blend and effect modes, clip range.
#ifndef GAME_DRAWSTATE_H
#define GAME_DRAWSTATE_H

#include "game/gtypes.h"
#include "revolution/GX/GXTypes.h"

struct sVec2;

struct sU8Color;
struct sVector4;

extern sVector4 gClipRange;                             // near, far, 1 / (near - far)
extern int gDrawMode;                                   // the mode of drawSetMode (read by cTequilaNode)

extern "C" {
void drawSetMode(int);
void drawSetModeFilter(int, int);
void drawSetFlaggedNodesOnly(int);
}

bool initDrawState(int);                                // makes the blank sprite; the argument is the buffer's element count
void shutdownDrawState();
void setFog(const sU8Color*, f32, f32);                 // colour, fog start, fog end
void setClipRange(f32, f32);                            // near, far
void beginDrawPass();
void endDrawPass();
void setEffectMode(int);
void setFogBlend(int);
void enterEffectMode();
void leaveEffectMode();

extern "C" {
u32 gxSetAlphaUpdateCached(u32 enable);
u32 gxSetColorUpdateCached(u32 enable);
void drawStateSetBlendMode(int mode);
void drawStateSetDepthTest(int enable);
void drawStateSetDepthUpdate(int update);
void drawStateSetFogMode(int mode);
void gxResetToDefaultDrawState();
void gxSetAlphaCompareMode(int mode, u8 reference);
void gxSetAmbientColour(const GXColor* colour);
void gxSetTexMatrixOffsetPair(const f32* a, const f32* b, f32 value);
void gxSetVtxDescCached(int a, int b, int c, int d, int e, int f);
void tevSetUpSingleStage();  // one channel, one texture coordinate, one TEV stage
void gxClearVtxDescCached();
// draws a quad with a colour at each corner: four corners, four UV corners, the order, the four colours
void draw2dTexturedQuadFourColours(const sVec2* a, const sVec2* b, const sVec2* c, const sVec2* d, const sVec2* uvA, const sVec2* uvB, const sVec2* uvC, const sVec2* uvD, u16 depth, const sU8Color* colourA, const sU8Color* colourB, const sU8Color* colourC, const sU8Color* colourD);
void draw2dLineShorts(const s16* from, const s16* to, u16 depth, const u8* colour);
void draw2dTexturedQuad(const sVec2* a, const sVec2* b, const sVec2* c, const sVec2* d, const sVec2* uvA, const sVec2* uvB, const sVec2* uvC, const sVec2* uvD, u16 depth, const sU8Color* colour);
void draw2dTriangleShorts(const s16* a, const s16* b, const s16* c, const u8* colourA, const u8* colourB, const u8* colourC, u16 depth);
void draw2dFillRectFloats(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const u8* colour);  // filled rectangle
void draw2dQuadFourColours(const sVec2* a, const sVec2* b, const sVec2* c, const sVec2* d, const u8* colourA, const u8* colourB, const u8* colourC, const u8* colourD, u16 depth);  // four-corner quad
void frameDrawFinish();
void frameBegin();
void frameEnd();
void draw2dBeginState();
void draw2dEndState();
void draw2dTexturedBoxS16(const void* topLeft, const void* bottomRight, u16 depth, const void* uvTopLeft, const void* uvBottomRight, const sU8Color* colour);
void gxSetDepthTest(int enable, int function, int update);
int frameRunQueuedCallsAndAdvance();
void draw2dTexturedBoxFloatsInState(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const sVec2* uvTopLeft, const sVec2* uvBottomRight, const sU8Color* colour);
void draw2dTexturedBoxShorts(const s16* from, const s16* to, u16 depth, const u16* uvFrom, const u16* uvTo, const u8* colour);
void gxLoadScaledTexMatrixPair();
void gxResetMaterialColor();
void lightsInitUnattenuated();
void lightsMarkPositionDirty();
void textureCreateAlphaDistChop();
void textureCreateAlphaDistFadeRamp();
void gxSetTexMatrixOffset(const f32* a, f32 value);
void draw2dBegin(int, int);
int queuedCallsInit();  // returns 1
void draw2dFillRect(const s16* from, const s16* to, u16 layer, const u8* colour);  // (corners as shorts, layer, colour)
void draw2dTexturedBox(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const u16* uvTopLeft, const u16* uvBottomRight, const sU8Color* colour);  // (corners, depth, uv corners, colour)
void queuedCallsRunAll();
void rendererInitGXState(int skinningSize);
}

extern u8 gAlphaCompareReference;  // alpha compare function last set

extern "C" {
void draw2dTexturedBoxFloats(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const sVec2* uvTopLeft, const sVec2* uvBottomRight, const sU8Color* colour);  // the depth is a u16
int queuedCallsPush(void (*function)(void*, void*), void* argument, void* data, u32 frame);
void queuedCallsRunMatching(void (*function)(void*, void*), void* data);
}

extern u32 gFrameCounter;  // frame counter

extern "C" {
void gxDrawDoneDirect();
void drawStateSetDebugMode(int);
}

#endif
