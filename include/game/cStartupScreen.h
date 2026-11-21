// A start-up screen: one picture from a texture pack in Data/Startup (the ESRB warning, the strap), faded in and out
#ifndef GAME_CSTARTUPSCREEN_H
#define GAME_CSTARTUPSCREEN_H

#include "game/gtypes.h"
#include "game/cFxString8.h"
#include "game/sU8Color.h"

struct sSprite;
class cBootSequence;

// The colour the screen descriptors are built from: the statics gWhite / gBlack and
// the descriptors' colours, from four bytes
struct sScreenColour : public sU8Color {
    sScreenColour(u8 red, u8 green, u8 blue, u8 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
    }
    sScreenColour(const sScreenColour& other) {
        r = other.r;
        g = other.g;
        b = other.b;
        a = other.a;
    }
};

// the files and timings of the screen
struct sScreenDesc {
  const char* mPackName;       // "ESRBWarning.btf.gz"
  const char* mTextureName;    // "esrb_warning"
  sScreenColour mColour[2];    // two RGBA colours
  f32 mFadeTime;
  f32 mHoldTime;
  u8 mDrawOver;
};

class cStartupScreen {
public:
    cStartupScreen() : mpSprite(0), mpPack(0) {}

    virtual void load(u32);               // opens the pack and builds the sprite; the argument is cBootSequence::mGroup
    virtual void show(cBootSequence*);     // fades, holds and fades out, a frame at a time; the boot sequence runs its tasks meanwhile
    virtual void draw(sU8Color);         // the black backdrop and the picture
    virtual void unload();
    virtual void clear();
    virtual void assign(const sScreenDesc*);

    void releasePack();                         // not a virtual: called by cBootSequence::unloadScreens

  sSprite* mpSprite;
  void* mpPack;
  cFxString8 mPackName;
  cFxString8 mTextureName;
  sU8Color mColour[2];          // two RGBA colours
  f32 mFadeTime;
  f32 mHoldTime;
  u8 mDrawOver;
};

extern const char* gStartupDataPath;  // "Data/Startup"

extern "C" {
void resetStartGlobalHelperThread();
void viewClearAndFrameEnd();
void viewMakeCurrentWithClearColour(void* colour);
}

#endif
