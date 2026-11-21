// A "World Chunk": the data
// of one cell of the world's grid (cWorldCell::mpData), 4 x 4 patches.
#ifndef GAME_CWORLDCHUNK_H
#define GAME_CWORLDCHUNK_H

#include "game/gtypes.h"
#include "game/cTerrainPatch.h"

class cBezierDecal;
class cFreelist;
class cTerrainPatch;
struct sChunkSpot;
struct sSegment;

class cTerrainParticleGrid;

// The 4 x 4 patches, in rows
struct sChunkGrid {
    cTerrainPatch mPatches[4][4];
};

// lowest and highest height of the chunk's patches
struct sChunkHeights {
    f32 mMin;
    f32 mMax;
};

struct sVec2;
struct sChunkPatchInfo;
struct sChunkProbe;

class cWorldChunk {
public:
    cWorldChunk();
    ~cWorldChunk();
    static void* operator new(u32);             // takes an element of the "World Chunk" freelist
    static void operator delete(void*);         // gives it back two frames after the last use

    int ensureExtra();
    void releaseExtra();
    void setExtra(cTerrainParticleGrid* extra);

  sChunkGrid mGrid;
  sChunkHeights mHeights;        // skips segments above the maximum, boxes the chunk with them
  u32 mLastUsed;                 // frame counter of the last use
  u8 mbBlank;
  u8 pad_118D[3];
  cTerrainParticleGrid* mpExtra;         // made on demand
  u32 mKinds;                    // 2 bits per patch: its mKind, 0 outside the view, 1 across its edge, 2 inside
  u8 pad_1198[0x11A0 - 0x1198];
};

extern cFreelist* sWorldChunkFreelist;  // the "World Chunk" freelist

extern "C" {
int worldChunkIntersectSegment(cWorldChunk* chunk, const sSegment* ray, const sVec2* origin, sChunkProbe* probe);
int worldChunkIntersectSegmentNoChunk(const sSegment* ray, const sVec2* origin, sChunkProbe* probe);
u32 worldChunkGetFreeCount();
void bezierDecalDrawOnPatch(cBezierDecal* node, sChunkSpot* spot);
void patchDrawByKind(cTerrainPatch* patch, sVec2* position, int arg);
void worldChunkBuildPatch(cWorldChunk* chunk, int x, int z, const sChunkPatchInfo* info, const sVec2* origin, void* arg);
void worldChunkBuildPatches(cWorldChunk* chunk, const sChunkPatchInfo* info, const sVec2* origin, void* arg, bool blank);
void worldChunkClassifyPatchesInView(cWorldChunk* chunk, const sVec2* origin);
void worldChunkDestroy(cWorldChunk* chunk);
void worldChunkProbeAtNoPatch(const sVec2* position, const sVec2* origin, sChunkProbe* probe);
void worldChunkProbePatchAt(cWorldChunk* chunk, const sVec2* position, const sVec2* origin, sChunkProbe* probe);
void worldChunkVisitVisiblePatchNodes(cWorldChunk* chunk, void* a, const s16* heads, void* b);
void worldChunkVisitVisiblePatches(cWorldChunk* chunk, void* a, void* b);
void worldChunksFreeAll();
int worldChunkCreateFreelist(u32 bytes);  // makes the "World Chunk" freelist
void worldChunkDestroyFreelist();
void worldChunkMergePatchEdges(cWorldChunk* chunk, cWorldChunk* west, cWorldChunk* east, cWorldChunk* north, cWorldChunk* south);  // the chunk and its four neighbours
}

#endif
