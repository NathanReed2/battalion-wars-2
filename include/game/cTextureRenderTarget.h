// A texture the scene is rendered into. Objects come from the freelist "Textures"; the texture
// is named "TextureRendTarget%d" after the object's index in that list; its memory comes from
// the heap "TextureRenderTarget Heap" unless the caller gives another.
#ifndef GAME_CTEXTURERENDERTARGET_H
#define GAME_CTEXTURERENDERTARGET_H

#include "game/gtypes.h"
#include "game/cTextureCopy.h"

class cFxMemoryHeapDougLea;
class cViewer;
struct sTexture;
struct sSprite;

class cTextureRenderTarget {
public:
    cTextureRenderTarget();
    virtual ~cTextureRenderTarget();
    static void* operator new(u32);
    static void operator delete(void*);

    bool create(u32 width, u32 height, int format, cFxMemoryHeapDougLea* heap); // reuses the texture if it fits
    bool createTexture(u32 width, u32 height, int format, void* memory);
    void release();
    cViewer* begin(u32 doubled, u32 count);
    cViewer* begin(u32 x, u32 y, u32 viewWidth, u32 viewHeight, int doubled, u32 count);
    void clear(const u8* colour, int enable);
    void end(u32 a, u32 b, u32 c);

  sTexture* mTexture;
  sSprite* mSprite;                // never deleted by release()
  cViewer* mView;             // made by begin(), deleted by end()
  cTextureCopy mSub;
  u32 mCount;                      // passes of end()
  void* mMemory;                   // texture memory
  cFxMemoryHeapDougLea* mHeap;     // the heap it came from
  u32 mSize;
  u8 mbFilterCopy;                       // the filter argument of end()'s copy
};

int createRenderTargetList(int count);  // makes the "Textures" freelist
u8 createRenderTargetHeap(u32 bytes, int useMem1);  // allocates the render target heap: bytes, MEM1 flag
void deleteRenderTargets();  // deletes every render target
void destroyRenderTargetHeap();  // shuts the render target heap down
void destroyRenderTargetList();  // deletes it with its targets

#endif
