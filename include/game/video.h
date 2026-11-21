// The functions of video.cpp that other files call.
#ifndef GAME_VIDEO_H
#define GAME_VIDEO_H

#include "game/gtypes.h"
#include "revolution/GX/GXFrameBuf.h"

extern "C" {
void videoApplyRenderMode(int setFormat);
int videoGetWideScreen();
void gxWaitForDrawDone();
void videoCopyFrameRepeated(int count);
void videoDrawTextureOverOutput(int alpha);
int videoGetScreenFilterMode();
int videoIsDtvCableConnected();
int videoIsRenderModeProgressive(GXRenderModeObj* mode);
int videoSetEuRgb60(u32 mode);
int videoSetUpFrameBuffers(int progressive);
u8 videoSetProgressiveScan(u8 mode);
void videoSetStartMode(int value);
void videoAdvanceBreakPoint();
void videoCopyFrameToHalfSizeTexture();
void videoEndFrame();
void videoMakeHalfFrameAndFalloff();
void videoMovePicture(s16* offset);
void videoSetRegionRenderMode();
void videoSetRetracesPerFrame(int value);  // retraces per game frame (boot_screens_calls.h)
void videoSetVerticalFilter(const u8* filter);
void videoDrawStateStub();
void gxSetCurrentThread();
void videoSetScreenFilterMode(int value);
void videoDrawFrameOverlay(u32 level, u8 capture);
void videoRequestFrameMode(int value);
int videoSetRenderMode(GXRenderModeObj* mode);
void videoShutDownStub();
void gxInvalidateCaches();
void videoDrawRadialBlurOverlay();
}

extern GXRenderModeObj* gRenderMode;  // the render mode in use (video)
extern f32 gScreenSizeCopy[];  // (width, height) of the picture on the output (video)
extern f32 gScreenSize[];
extern u32 gFlatDecalGroup;  // the group of the next Flat Decal

extern f32 gCopyFilterScale;  // time scale
extern f32 gVideoFrameSeconds;  // seconds per frame
extern u8 gVersionDisplayOn;  // show the version string

extern "C" {
void videoInitModeOptions(int value);
void videoSetNoRetraceWait(int value);
void videoSetWideScreen(int value);
int videoInit(int progressive, int fifoSize);
}

#endif
