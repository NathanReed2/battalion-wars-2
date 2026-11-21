#line 1
#ifndef RVL_SDK_GX_FRAMEBUF_H
#define RVL_SDK_GX_FRAMEBUF_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define GX_VFILTER_SZ 7

/* The SDK's VI constants (the values of VI/vi.h's VITVFormat/VIScanMode). They live here so that both VI and GX
   users see them. */
#define VI_DISPLAY_PIX_SZ 2

#define VI_INTERLACE 0
#define VI_NON_INTERLACE 1
#define VI_PROGRESSIVE 2

#define VI_NTSC 0
#define VI_PAL 1
#define VI_MPAL 2
#define VI_DEBUG 3
#define VI_DEBUG_PAL 4
#define VI_EURGB60 5
#define VI_FIELD_ABOVE 0
#define VI_FIELD_BELOW 1

#define VI_MAX_WIDTH_NTSC 720
#define VI_MAX_HEIGHT_NTSC 480

#define VI_MAX_WIDTH_PAL 720
#define VI_MAX_HEIGHT_PAL 574

#define VI_MAX_WIDTH_MPAL 720
#define VI_MAX_HEIGHT_MPAL 480

#define VI_MAX_WIDTH_EURGB60 VI_MAX_WIDTH_NTSC
#define VI_MAX_HEIGHT_EURGB60 VI_MAX_HEIGHT_NTSC

typedef struct _GXRenderModeObj {
    u32 tvInfo;                // at 0x0
    u16 fbWidth;               // at 0x4
    u16 efbHeight;             // at 0x6
    u16 xfbHeight;             // at 0x8
    u16 viXOrigin;             // at 0xA
    u16 viYOrigin;             // at 0xC
    u16 viWidth;               // at 0xE
    u16 viHeight;              // at 0x10
    union { u32 xfbMode; int xFBmode; };  // xFBmode: a VIXFBMode
    GXBool field_rendering;    // at 0x18
    GXBool aa;                 // at 0x19
    u8 sample_pattern[12][2];  // at 0x1A
    u8 vfilter[GX_VFILTER_SZ]; // at 0x32
} GXRenderModeObj;

extern GXRenderModeObj GXNtsc480IntDf;
extern GXRenderModeObj GXPal528IntDf;
extern GXRenderModeObj GXEurgb60Hz480IntDf;
extern GXRenderModeObj GXMpal480IntDf;

void GXSetDispCopySrc(u16 x, u16 y, u16 w, u16 h);
void GXSetTexCopySrc(u16 x, u16 y, u16 w, u16 h);

void GXSetDispCopyDst(u16 w, u16 numXfbLines);
void GXSetTexCopyDst(u16 w, u16 h, GXTexFmt fmt, GXBool mipmap);

void GXSetCopyClamp(GXCopyClamp clamp);

void GXSetDispCopyGamma(GXGamma);

u16 GXGetNumXfbLines(u16 efbHeight, f32 scaleY);
f32 GXGetYScaleFactor(u16 efbHeight, u16 xfbHeight);
u32 GXSetDispCopyYScale(f32 scaleY);

void GXSetCopyClear(GXColor color, u32 z);
void GXSetCopyFilter(GXBool, const u8 sample_pattern[12][2], GXBool,
                     const u8 vfilter[GX_VFILTER_SZ]);

void GXCopyDisp(void*, GXBool);
void GXCopyTex(void*, GXBool);

#ifdef __cplusplus
}
#endif
#endif
