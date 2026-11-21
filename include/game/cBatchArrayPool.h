// The functions of cBatchArrayPool.cpp that other files call.
#ifndef GAME_CBATCHARRAYPOOL_H
#define GAME_CBATCHARRAYPOOL_H

#include "game/gtypes.h"

struct sChunkPatchInfo;

class cTerrainPatch;
struct sChunkProbe;
struct sPlainVec4;
struct sSegment;
struct sVec2;
struct sVector4;

extern "C" {
f32 vec4DotXyzPaired(const sVector4* a, const sVector4* b);
int batchStateSyncAndCheckArrays(cTerrainPatch* state);
int patchIntersectSegment(const sVector4* points, const sVector4* colours, const sVec2* origin, const sSegment* ray, sChunkProbe* probe);
int segmentIntersectTriangleStrip(const sVector4* a, const sVector4* b, const sVector4* c, const sVector4* d, int count, const sVector4* start, const sVector4* direction, sChunkProbe* probe, f32 radius);
sPlainVec4 vec4AddLanes(const sPlainVec4& a, const sPlainVec4& b);
sPlainVec4 vec4MulLanes(const sPlainVec4& a, const sPlainVec4& b);
sPlainVec4 vec4SubLanes(const sPlainVec4& a, const sPlainVec4& b);
sVec2 vec2Sub(const sVec2* a, const sVec2* b);  // cBatchArrayPool
sVector4* chunkProbeGetNormal(sChunkProbe* probe);
sVector4* chunkProbeGetPosition(sChunkProbe* probe);
u32 chunkProbeGetFlag20(sChunkProbe* probe);
u32 chunkProbeGetFlag21(sChunkProbe* probe);
u32 patchCountLineIndices(u32 steps);  // the index count of its lines
u32 patchCountStripIndices(u32 steps);  // the index count of a patch strip of steps
u32* wordArrayElementAt(u32* array, int index);
u8* chunkProbeGetColour(sChunkProbe* probe);
void arrayFillWordRange(u32* array, u32 lo, u32 hi, u32 value);
void batchArenaReset();
void batchArrayStampFrame(u32* payload);
void batchStateSetBlendFromType(cTerrainPatch* state);
void chunkProbeSetFlag21(sChunkProbe* probe, u32 value);
void patchBuildLineIndices(u16* out, u32 steps);
void patchBuildStripIndices(u16* out, u32 steps);  // cBatchArrayPool
void patchCubicSumPoints(sVector4* out, const sVector4* points, const sVector4* weights);
void patchCubicSumPoints2(sVector4* out, const sVector4* points, const sVector4* weights);  // points[0] w3 + points[1] w2 + ...
void patchEvaluateAtProbe(const sVec2* position, const sVec2* origin, sChunkProbe* probe);
void patchLoadTablesAndProbe(cTerrainPatch* patch, const sVec2* position, const sVec2* origin, sChunkProbe* probe);
void patchSumColumnsBy3(sVector4* out, const sVector4* points, const sVector4* w0, const sVector4* w1, const sVector4* w2);
void patchTessellate(cTerrainPatch* patch);
void vec2Copy(sVec2* dst, const sVec2* src);  // cBatchArrayPool
void vec4CopyFloats(sVector4* dst, const sVector4* src);
void vec4CrossXyzInto(sVector4* out, const sVector4* a, const sVector4* b);
void vec4DefaultConstructPatch(sVector4*);
void vec4NormaliseXyz(sVector4* v);
void vec4SubInPlace(sVector4* a, const sVector4* b);
void vec4SubInto(sVector4* d, const sVector4* a, const sVector4* b);
int groundProbeSegmentWithoutPatch(const sSegment* segment, const sVec2* corner, const sVec2* origin, sChunkProbe* probe);
int patchProbeSegment(cTerrainPatch* patch, const sSegment* segment, const sVec2* corner, const sVec2* origin, sChunkProbe* probe);
void patchEndDrawState();
void patchUpdateEdgeLevels(cTerrainPatch* patch);
void clipModeSetEnabled(int flag);
void patchBuildDrawLists();
void groundProbeWithoutPatch(const sVec2* position, const sVec2* origin, sChunkProbe* probe);
void patchBuildFromRecord(cTerrainPatch* patch, int x, int z, const sChunkPatchInfo* info, const void* where, void* materials);
void patchDrawClipped(cTerrainPatch* state, void* a, u8 b, int);
void patchDrawWithClipFlag(cTerrainPatch* state, void* a, u8 b, int);  // the int unused
void patchProbe(cTerrainPatch* patch, const sVec2* position, const sVec2* origin, sChunkProbe* probe);
void gpnfSetRecord(u32* record);  // the 'GPNF' record (19 words)
void patchEdgesMergeMax(cTerrainPatch* m, cTerrainPatch* a, cTerrainPatch* b, cTerrainPatch* c, cTerrainPatch* d);
void patchSystemInit();
void patchSystemShutDown();
void patchDrawList(cTerrainPatch* patch, void* __restrict origin);
int batchArrayPoolGetDefaultCapacity(int index);
u32 batchArenaBegin(u32* size);  // the arena's base; *size its size
void batchArenaEnd();
void batchArrayPoolSetCapacity(int index, int value);
}

#endif
