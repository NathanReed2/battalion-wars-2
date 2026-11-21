// The scene renderer's render target holder: the object itself is empty, its 256 x 256 target
// (cTextureRenderTarget) is a static.
#ifndef GAME_CSCREENCOPYTARGET_H
#define GAME_CSCREENCOPYTARGET_H

#include "game/gtypes.h"

class cTextureRenderTarget;
struct sTexture;

class cScreenCopyTarget {
public:
    cScreenCopyTarget();
    ~cScreenCopyTarget();
    static void* operator new(u32 size);
    static void operator delete(void* p);

    static void create();                       // the 256 x 256 target
    static sTexture* getTexture();

    static cTextureRenderTarget* sTarget;
};

extern "C" {
u32 renderTargetBeginCopyView(f32 value);
void renderTargetEndRestoreView();
void screenCopyShutDown();
void screenCopyStartUp();
}

#endif
