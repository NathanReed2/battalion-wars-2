// A textured 2D sprite (HUD element): the texture, the sprite object built from it, a position and size and two UV pairs.
#ifndef GAME_CSCREENIMAGE_H
#define GAME_CSCREENIMAGE_H

#include "game/gtypes.h"
#include "game/sTexture.h"

#include "game/net/sVec2.h"

struct sSprite;
extern "C" sSprite* spriteDestruct(sSprite*, int);

class cScreenImage {
public:
    cScreenImage() : mpTexture(0), mpSprite(0), mStretch(1) {}
    ~cScreenImage() {                    // deletes the sprite
        if (mpSprite) {
            spriteDestruct((sSprite*)mpSprite, 1);
            mpSprite = 0;
        }
    }
    void init(const char* name, f32* position, f32* size, int flip);
    void init(sTexture* texture, void* sprite, f32* position, f32* size);
    void setPos(sVec2 pos) {
        mPos.x = pos.x;
        mPos.y = pos.y;
    }
    void draw(u8 alpha);

  sTexture* mpTexture;
  void* mpSprite;              // the sprite object
  sVec2 mPos;
  sVec2 mSize;
  u16 mU0;
  u16 mV0;
  u16 mU1;
  u16 mV1;
  u8 mStretch;                 // 16:9 remap of x when set
};

#endif
