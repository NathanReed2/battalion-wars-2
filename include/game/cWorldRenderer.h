// The frame buffer copies of the game: four texture slots the screen is
// copied into, and the flags of the render pass.
#ifndef GAME_CWORLDRENDERER_H
#define GAME_CWORLDRENDERER_H

#include "game/gtypes.h"
#include "game/sTexture.h"
#include "game/cTextureCopy.h"
#include "game/net/cFxMemoryHeapDougLea.h"

// One copy slot: a texture and the object that copies the screen into it
class cFrameCopySlot {
public:
    cFrameCopySlot();
    ~cFrameCopySlot();

  sTexture mTexture;               // a member: destroyed with ~sTexture(-1); the slot is freed with the global delete
  cTextureCopy mCopy;
  void* mpBuffer;                  // from the heap: the texture's size and 0x20 more; null for a free slot
  u32 mSize;                       // of the texture
  u32 mKey;                        // the owner's key; 0: not taken
};

class cWorldRenderer {
public:
    cWorldRenderer();
    ~cWorldRenderer();

  u8 mbDrawWaypoints;
  u8 mbCameraEffectLastFrame;
  u32 mFlags;                      // -1 after construction; 0x100: distortion effect (SetDistortionEffect)
  u8 mbFrameCopyEnabled;
  cFxMemoryHeapDougLea mHeap;      // the slots' memory
  u8 mHeapReady;
  cFrameCopySlot mSlots[4];
};

// The renderer's own functions (the first argument is the object)
extern "C" {
void radarListCreate();
void radarListDelete();
void worldRendererStartMission(cWorldRenderer*);
void worldRendererEndMission(cWorldRenderer*);
void sceneRenderPasses(cWorldRenderer*);
void sceneRunObjectsByDistanceIfFlagged(cWorldRenderer*);
void sceneScaleFog(cWorldRenderer*, f32);
void sceneRenderView(cWorldRenderer*, u32);
void sceneDrawPlayerOverlay(cWorldRenderer*, int);
void sceneCullFirst(cWorldRenderer*);
void sceneCullSecondAndFourth(cWorldRenderer*);
void sceneRunObjectsByDistance(cWorldRenderer*, int);  // a scene pass (the scene, the game mode), both unused
void sceneCullThird(cWorldRenderer*);
void sceneDrawQueuedModels(cWorldRenderer*, int);
void sceneUpdateWaterAndShore(cWorldRenderer*, int);
void worldRendererSetMissionFlag(cWorldRenderer*, u8);
sTexture* frameCopySlotAtViewOffset(cWorldRenderer*, u32, int, int, u16, u16, int, int, int, int, void*, u16);
sTexture* frameCopySlotForWholeView(cWorldRenderer*, u32, int, int, int, int, void*, u16);  // the entry it captures into
sTexture* frameCopyFindSlotByKey(cWorldRenderer*, u32);
int frameCopyFindOrMakeSlot(cWorldRenderer*, u16, u16, u16, u16, int, int, int, int, void*, u16);
void frameCopyReleaseSlot(cWorldRenderer*, sTexture*, int);
void frameCopyReleaseSlots(cWorldRenderer*);
void frameCopyCreateHeap(cWorldRenderer*, u32);
void frameCopySetFlags(cWorldRenderer*, u32);
}

#endif
