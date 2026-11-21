#line 1
#ifndef RVL_SDK_GX_INIT_H
#define RVL_SDK_GX_INIT_H
#include <types.h>

#include <revolution/GX/GXFifo.h>
#include <revolution/GX/GXTransform.h>
#include <revolution/GX/GXTexture.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct _GXData {
    union {
        UNKWORD WORD_0x0;
        struct {
            union { u16 SHORT_0x0; u16 vNumNot; };        // at 0x0
            union { u16 lastWriteWasXF; u16 bpSentNot; }; // at 0x2
        };
    }; // at 0x0
    union { u16 SHORT_0x4; u16 vNum; };     // at 0x4
    union { u16 vlim; u16 vLim; };          // at 0x6
    union { u32 cpCtrlReg; u32 cpEnable; }; // at 0x8
    union { u32 cpStatReg; u32 cpStatus; }; // at 0xC
    u32 cpClr;                              // at 0x10
    union { u32 vcdLoReg; u32 vcdLo; };     // at 0x14
    union { u32 vcdHiReg; u32 vcdHi; };     // at 0x18
    u32 vatA[GX_MAX_VTXFMT];                // at 0x1C
    u32 vatB[GX_MAX_VTXFMT];                // at 0x3C
    u32 vatC[GX_MAX_VTXFMT];                // at 0x5C
    union { u32 linePtWidth; u32 lpSize; };   // at 0x7C
    union { u32 matrixIndex0; u32 matIdxA; }; // at 0x80
    union { u32 matrixIndex1; u32 matIdxB; }; // at 0x84
    u32 indexBase[4];                         // at 0x88
    u32 indexStride[4];                       // at 0x98
    union { GXColor ambColors[2]; u32 ambColor[2]; };                   // at 0xA8
    union { GXColor matColors[2]; u32 matColor[2]; };                   // at 0xB0
    union { u32 colorControl[4]; u32 chanCtrl[4]; };                    // at 0xB8
    union { u32 texRegs[GX_MAX_TEXCOORD]; u32 texGenCtrl[8]; };         // at 0xC8
    union { u32 dualTexRegs[GX_MAX_TEXCOORD]; u32 dualTexGenCtrl[8]; u32 texGenCtrl2[8]; }; // at 0xE8
    union { u32 txcRegs[GX_MAX_TEXCOORD]; u32 suTs0[8]; };              // at 0x108
    u32 suTs1[8];                                                       // at 0x128
    union { u32 scissorTL; u32 suScis0; };     // at 0x148
    union { u32 scissorBR; u32 suScis1; };     // at 0x14C
    u32 tref[8];                               // at 0x150
    union { u32 ras1_iref; u32 iref; };        // at 0x170
    union { u32 ind_imask; u32 bpMask; };      // at 0x174
    union { u32 ras1_ss0; u32 IndTexScale0; }; // at 0x178
    union { u32 ras1_ss1; u32 IndTexScale1; }; // at 0x17C
    u32 tevc[16];                              // at 0x180
    u32 teva[16];                              // at 0x1C0
    u32 tevKsel[8];                            // at 0x200
    union { u32 blendMode; u32 cmode0; };      // at 0x220
    union { u32 dstAlpha; u32 cmode1; };       // at 0x224
    union { u32 zMode; u32 zmode; };           // at 0x228
    union { u32 zControl; u32 peCtrl; };       // at 0x22C
    u32 cpDispSrc;                             // at 0x230
    u32 cpDispSize;                            // at 0x234
    u32 cpDispStride;                          // at 0x238
    u32 cpDisp;                                // at 0x23C
    u32 cpTexSrc;                              // at 0x240
    u32 cpTexSize;                             // at 0x244
    u32 cpTexStride;                           // at 0x248
    u32 cpTex;                                 // at 0x24C
    GXBool cpTexZ;                             // at 0x250
    u32 genMode;                               // at 0x254
    GXTexRegion TexRegions0[8];                // at 0x258
    GXTexRegion TexRegions1[8];                // at 0x2D8
    GXTexRegion TexRegions2[8];                // at 0x358
    GXTlutRegion TlutRegions[20];              // at 0x3D8
    GXTexRegion* (*texRegionCallback)(const GXTexObj*, GXTexMapID); // at 0x518
    GXTlutRegion* (*tlutRegionCallback)(u32 tlut_name);            // at 0x51C
    union { GXAttrType normalType; GXAttrType nrmType; }; // at 0x520
    union { GXBool normal; GXBool hasNrms; };             // at 0x524
    union { GXBool binormal; GXBool hasBiNrms; };         // at 0x525
    GXProjectionType projType;                            // at 0x528
    union { f32 proj[GX_PROJECTION_SZ - 1]; f32 projMtx[6]; }; // at 0x52C
    union {
        struct {
            union { f32 vpOx; f32 vpLeft; };    // at 0x544
            union { f32 vpOy; f32 vpTop; };     // at 0x548
            union { f32 vpSx; f32 vpWd; };      // at 0x54C
            union { f32 vpSy; f32 vpHt; };      // at 0x550
            union { f32 vpNear; f32 vpNearz; }; // at 0x554
            union { f32 vpFar; f32 vpFarz; };   // at 0x558
        };
        f32 view[GX_VIEWPORT_SZ];
    }; // at 0x544
    union { f32 offsetZ; f32 zOffset; }; // at 0x55C
    union { f32 scaleZ; f32 zScale; };   // at 0x560
    u32 tImage0[8];                      // at 0x564
    u32 tMode0[8];                       // at 0x584
    u32 texmapId[16];                    // at 0x5A4
    u32 tcsManEnab;                      // at 0x5E4
    u32 tevTcEnab;                       // at 0x5E8
    GXPerf0 perf0;                       // at 0x5EC
    GXPerf1 perf1;                       // at 0x5F0
    u32 perfSel;                         // at 0x5F4
    union { GXBool dlistActive; GXBool inDispList; };   // at 0x5F8
    union { GXBool dlistSave; GXBool dlSaveContext; };  // at 0x5F9
    union { u8 BYTE_0x5FA; GXBool abtWaitPECopy; };     // at 0x5FA
    union { u8 vatDirtyFlags; u8 dirtyVAT; };           // at 0x5FB
    union { u32 gxDirtyFlags; u32 dirtyState; };        // at 0x5FC
} GXData;

extern GXData* const __GXData;

// I hate typing this name out
#define gxdt __GXData

GXFifoObj* GXInit(void*, u32);
void __GXInitGX(void);

#ifdef __cplusplus
}
#endif
#endif
