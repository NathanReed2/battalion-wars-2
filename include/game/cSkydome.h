// The world's skydome, made from a model file or from nothing.
#ifndef GAME_CSKYDOME_H
#define GAME_CSKYDOME_H

#include "game/gtypes.h"

class cNodeHierarchy;
class cModelInstance;

class cSkydome {
public:
    cSkydome(void* resource, int flag);
    virtual ~cSkydome();
    virtual void render();
    virtual void attachResource(void*, int);              // calls it with a pointer of the caller's and 0
    static void* operator new(unsigned long);
    static void operator delete(void*);         // empty

  cNodeHierarchy* mpResource;
  cModelInstance* mpModel;           // a plain model made from the resource
  f32 mRatio;                      // mSize over the resource's size
  f32 mSize;
  u8 mbHeightAdjust;
  u8 pad_15[3];
  f32 mHeightHorizonPos;
  f32 mHeightFactorUp;
  f32 mHeightFactorDown;
  u8 mOwnsResource;                // the destructor frees the resource when set
  u8 pad_25[3];
};

#endif
