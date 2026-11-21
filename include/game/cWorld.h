#ifndef GAME_CWORLD_H
#define GAME_CWORLD_H

#include "game/gtypes.h"
#include "game/cWorldCell.h"
#include "game/cWorldQuadtree.h"
#include "game/cWorldChunkRead.h"

struct sWorldFreeListSizes;

// A slot of the world's two lists: four words, zero when made.
struct sWorldCellRect {
    sWorldCellRect();

  u32 mMinX;
  u32 mMaxX;
  u32 mMinZ;
  u32 mMaxZ;
};
struct sWorldCellRectList {
    sWorldCellRectList();

  u32 mCount;
  sWorldCellRect mSlots[8];
};
struct cChunkHeader;
class cCollisionMesh;
class cSkydome;
class cWorldChunk;

// The world object: the terrain grid, the water and the pools of the engine, loaded from a level file.
// Global gWorld, set by the constructor and cleared by the destructor.
class cWorld {
public:
    cWorld(const sWorldFreeListSizes*);             // (sizes)
    ~cWorld();
    static void* operator new(u32);
    static void operator delete(void*);
    f32 getSeabedHeight();
    f32 getWaterLevel() { return mWaterLevel; }
    void loadChunks(int, int, u32, const sWorldFreeListSizes*, f32);    // (file, flag, variant, sizes, unused)
    void init(const sWorldFreeListSizes*);          // (sizes)
    void setQuadtreeRadii(f32, f32);                // (small, medium)
    void setHeightRange(const f32*);                // (lowest, highest)
    void setWaterDefaults();
    bool updateModel(void*);                        // (the model's argument)
    void load(const char*, const char*, const char*, const char*, const char*, int, int, f32);
                                                    // (directory, file, model directory, model file, unused, flag, variant, mip bias)
    u32 getTerrainBytes();
    void setTerrainBytes(u32);                      // (bytes)
    void loadTerrain(int, const cChunkHeader*);     // (file, 'CHNK' header)
    void linkCell(const u8*);                       // (cell x, cell y)
    bool sampleHeights(const f32*, f32*, int*);     // (corner x z, 16 heights, 16 kinds)
    cWorldCell* getCell(int, int);                // (column x, row y)
    cWorldChunk* getChunk(int, int);               // the cell's chunk, 0 when not loaded

  u8 mbMissionRunning;                     // 1 while the mission plays (cGame)
  u8 pad_00001[3];
  s32 mState;                       // 0 new, 1 initialised (init), 2 a level is loaded (loadChunks)
  u8 pad_00008[0x18 - 8];
  f32 mHeightScale;                 // setHeightRange: 1 / (highest - lowest)
  f32 mHeightBias;                  // and -lowest * scale
  f32 mOriginX;
  f32 mOriginZ;
  cCollisionMesh* mpCollision;        // 'COLM' chunk
  cWorldCell mCells[64][64];      // by row (z), then column (x); clears every mpData
  void* mpCmap;                     // 'CMAP' chunk, 0x4000 bytes at release
  void* mpUwct;                     // 'UWCT' chunk; the first halfword sets mSeabedHeight
  cWorldQuadtree mTree0;
  cWorldQuadtree mTree1;
  cWorldQuadtree mTree2;
  cSkydome* mpModel;
  s32 mSphericalSkyMap;
  f32 mSeabedHeight;
  f32 mWaterLevel;
  f32 mWaterHeight;
  f32 mInvWaterDepth;                    // 1 / (mWaterHeight - mSeabedHeight)
  f32 mSwellPeriod;
  f32 mSwellAmplitude;
  f32 mWaterOpacity;
  f32 mWaterUVScale;
  f32 mWaterBumpHeight;
  f32 mFresnelBias;
  f32 mFresnelScale;
  f32 mDistortionUVScale;
  f32 mSubDistortionScale;
  f32 mReflectionLodBias;
  f32 mReflectionScale[4];          // terrain, objects, units, effects (scriptBindings)
  u8 mReflectionVisible[4];
  void* mpShore;                    // 'SHOR' chunk
  u32 mShoreBytes;
  u32 mShorelinePasses;
  f32 mShorelineDepthScale;
  f32 mShorelineOpacity;
  f32 mShoreOscillationScale;
  f32 mShoreOscillationSpeed;
  u32 mShorelineTexture;
  f32 mShoreUScaler;
  f32 mShoreUScrollSpeed;
  f32 mShoreViewDistanceScaler;
  f32 mShoreMinOscillationSize;
  f32 mShoreSlideUpLand;
  u8 mWaterRender;                  // SetWaterRenderEnable (scriptBindings)
  u8 pad_94375[3];
  f32 mSwellPhase;
  cWorldChunkRead mWaterRecords[16];
  u32 mCellsToRelease;
  u32 mParticleCellsToRelease;
  sWorldCellRectList mListA;
  sWorldCellRectList mListB;
  u16* mpMaterials;                 // freed with mMaxMaterials * 2 bytes
  int mFile;                        // the level file, open while the world lives
  u32 mChunkPosition;               // position of the 'CHNK' chunk
  u32 mKnhcPosition;                // position of the 'KNHC' chunk
  u32 mCellRecordBytes;                    // 'TERR': ((record word 2) - 1) * 1024 + 0xB40
  void* mpTerrain;                  // 'CHNK' data (loadTerrain)
  u32 mLoadedCellCount;
  u32 mPendingReadCount;
  u32 mFailedReadCount;
  u8 mbAllCellsLoaded;
  u8 pad_94BF1;
  u16 mMaterialCount;
  u16 mNumMaterials;                // 'TERR': record word 3
  u16 mMaxMaterials;                // the larger of that and numMaxTerrainMaterials
  u8 mVariant;                     // loadChunks's flag
  u8 pad_94BF9[3];
  u32 mObjectBytes;                 // sizes->mObjectBytes
  u32 mPatchDrawState;
  u8 mSuspended;                    // 1 until the first level is loaded (cGame resumes rendering when it is 0)
  u8 pad_94C05[3];
  u32 mTerrainBytes;                // room for the 'CHNK' chunk; 0x400000 by default
  u8 pad_94C0C[4];
};
extern cWorld* gWorldInstance;                                                           // the same world (set by the constructor, cleared by the destructor)
extern cWorld* gWorld;

extern "C" {
void worldProbeTerrainAt(cWorld* world, const f32* xz, void* hit);
}

#endif
