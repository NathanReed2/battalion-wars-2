// What the world's 'COLM' chunk is loaded into.
#ifndef GAME_CCOLLISIONMESH_H
#define GAME_CCOLLISIONMESH_H

#include "game/gtypes.h"

class cCollisionMesh {
public:
    cCollisionMesh();
    ~cCollisionMesh();                            // (deleting form with the flag)
    static void* operator new(u32);
    static void operator delete(void*);
    bool load(int);                             // (file): false when the chunk does not parse
    void release();                             // empty
    f32 getScale() const { return mScale; }     // by value: gridGetSample reads both through them (by_value_accessor)
    f32 getOffset() const { return mOffset; }

  bool mActive;                        // load returns it
  u8 pad_01[3];
  u8 pad_04[4];
  u32 mWidth;
  u8 pad_0C[4];
  u32 mFormat;                         // 1: bytes scaled by mScale and mOffset
  f32 mScale;
  f32 mOffset;
  u32 mTilesPerRow;
  u8 pad_20[0xC];
  u32 mBase;
  u32 mLength;
  u8 pad_34[8];
  u16* mpTiles;
  void* mpSamples;
  u16 mSampleTileCount;
  u8 pad_46[2];
};

extern "C" {
u32 gridGetEnd(cCollisionMesh* grid);
void gridReadTileSamples(cCollisionMesh* grid, u8* cell, u16* out);
}

#endif
