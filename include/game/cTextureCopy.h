// The copy object embedded in cTextureRenderTarget. Only the virtuals and members the render
// target uses are declared.
#ifndef GAME_CTEXTURECOPY_H
#define GAME_CTEXTURECOPY_H

#include "game/gtypes.h"

struct sTexture;

class cTextureCopy {
public:
    cTextureCopy();
    virtual ~cTextureCopy();
    virtual void setCopyRect(s32, s32, s32, s32);      // x, y, width, height
    virtual void setCopyTexture(sTexture*);               // the texture's data, size and format to setCopyDestination
    virtual void setCopyDestination(void*, u32, u32, u32);    // data, width, height, format
    virtual void setUseCurrentCopyFilter(int);
    virtual int copyToTexture(u32, u32, u32);            // copy to texture (clear flag, sync flag, invalidate flag); returns 1

  u8 mbUseCurrentCopyFilter;
  s32 mX;                           // top left of the area it covers
  s32 mY;
  s32 mWidth;
  s32 mHeight;
  void* mpData;                     // setCopyDestination sets the four words, or clears the first three
  u32 mCopyWidth;
  u32 mCopyHeight;
  s32 mCopyFormat;                       // constructor sets 1
  u8 mEnabled;
};

extern volatile u16 gDrawSyncToken;  // the draw-sync token the next GXSetDrawSync sets

extern "C" {
int gxHasDrawSyncPassed(u16 token);
int textureFindBlockBytes(int bitsPerTexel);
int textureFindBlockHeight(int bitsPerTexel);
int textureFindBlockWidth(int bitsPerTexel);
int textureIsFormatSupported(int format);
void gxSyncAndInvalidateTextures(int pixModeSync, int invalidate);
}

extern volatile u16 gLastDrawSync;  // the last GXReadDrawSync result

#endif
