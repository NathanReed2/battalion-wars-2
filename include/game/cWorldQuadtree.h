// A world structure; the world holds three. Each has three levels, each with a distance range that
// cWorld::setQuadtreeRadii sets.
#ifndef GAME_CWORLDQUADTREE_H
#define GAME_CWORLDQUADTREE_H

#include "game/gtypes.h"

struct cChunkHeader;

struct sVectorXZ;
struct sWaterHit;

// A rectangle of the ground in world units (x, z) for worldAreCellsLoadedInRect
struct sWorldRect {
    f32 mMinX;
    f32 mMinZ;
    f32 mMaxX;
    f32 mMaxZ;
};

struct cWorldChunkRead;
struct sAreaCylinder;
struct sSegment;

class cTexture;

class cNodeHierarchy;

class cAnimatedModel;
class cWorld;
struct sVector4;

// A cell of a level's 64 x 64 grid of quadtrees: cNodeHierarchy's sQuadtreeCell
struct sTreeCell {
  u32 mMask;
  void* mpBlock;
  s8 mCount;
};

// A rectangle of cells
struct sCellRect {
  s32 mMinX;
  s32 mMaxX;
  s32 mMinZ;
  s32 mMaxZ;
};

// One level.
struct cWorldQuadtreeLevel {
    cWorldQuadtreeLevel();

  void* mpRoot;                  // a small object made and deleted with the level
  sTreeCell mCells[64][64];      // z, x
  sCellRect mViewRects[4];       // per view the cells last classified
  f32 mNear;
  f32 mFar;
};

extern "C" {
void treeLevelCreateRoot(cWorldQuadtreeLevel*);
void treeLevelDeleteRoot(cWorldQuadtreeLevel*);
void treeLevelClearViewRects(cWorldQuadtreeLevel*);
}

class cWorldQuadtree {
public:
    cWorldQuadtree();
    virtual ~cWorldQuadtree();
    virtual void createLevels();
    virtual void deleteLevels();
    virtual void clearViewRects();

  cWorldQuadtreeLevel mLevel[3];
};

extern "C" {
void worldPlaceModel(cWorld* world, cAnimatedModel* model, const sVector4* transform, int flag);
int worldQuerySphere(cWorld* world, sVector4* sphere, u32 mask, bool (*callback)(sVector4*, void*), void* user, int flags);
int worldQueryTreesSegment(cWorld* world, const sVector4* from, u32 mask, int (*callback)(void*, void*), void* user, int flags);  // the objects of the collision groups around the point, each handed to the callback
// the fourth argument is the box's owner, which the callee never reads
bool worldIsBoxAboveWater(cWorld* world, const sVector4* matrix, const sVector4* box, const cNodeHierarchy* owner, f32 margin);
void renderParamsDrawFrameOverlay(u32 level, u8 capture);
void worldSetWaterParams(cWorld* world, f32 height, f32 swellPeriod, f32 swellAmplitude, f32 opacity, f32 uvScale, f32 bumpHeight, f32 fresnelBias, f32 fresnelScale, f32 lodBias, f32 terrainScaler, f32 objectScaler, f32 unitScaler, f32 effectScaler, f32 distortionUVScale, f32 subDistortionScale, f32 shorelineDepthScale, f32 shorelineOpacity, f32 oscillationScale, f32 oscillationSpeed, f32 uScaler, f32 uScrollSpeed, f32 viewDistanceScaler, f32 minOscillationSize, f32 slideUpLand, int skyDomeVisible, int terrainVisible, int otherObjectVisible, int effectsVisible, u32 shorelinePasses, cTexture* shorelineTexture, int waterEnabled);  // the water's set-up
void worldRemoveEntry(cWorld*, void* entry);
int cellReadIsDataReady(cWorldChunkRead* record);
int cellReadIsFinished(cWorldChunkRead* record);
int cellReadIsFree(cWorldChunkRead* record);
int cellReadIsInUse(cWorldChunkRead* record);
int cellReadStart(cWorldChunkRead* record, u8 d, u8 b, u8 c, u8 count, int handle, u32 offset);
int cellReadStartFromData(cWorldChunkRead* record, u8 d, u8 b, u8 c, u8 count, const void* data, int fromTable);
int treeQueryCylinder(cWorldQuadtree* tree, sAreaCylinder* cylinder, u32 mask, bool (*callback)(sVector4*, void*), void* user);  // the same for a vertical cylinder
int treeQuerySegment(cWorldQuadtree* tree, const sVector4* segment, u32 mask, int mode, int (*callback)(void*, void*), void* user);
int treeQuerySphere(cWorldQuadtree* tree, sVector4* sphere, u32 mask, bool (*callback)(sVector4*, void*), void* user);
int worldAddMaterial(cWorld* world, const u8* record);
int worldFinishCellReads(cWorld* world);
void cellReadIncrementDone(cWorldChunkRead* record);
void cellReadInit(cWorldChunkRead* record, u8 d, u8 b, u8 c, int e);
void cellReadRelease(cWorldChunkRead* record);
void segmentAssign(sSegment* dest, const sSegment* source);
void treeClassifyCellsForView(cWorldQuadtree* tree);
void worldReleaseCellsOutsideRequests(cWorld* world);
void worldRequestCellRect(cWorld* world, int x0, int x1, int z0, int z1);
void worldWakeFileThread();
void* cellReadGetElement(cWorldChunkRead* record, int index);
int worldAreCellsLoadedInRect(cWorld* world, const sWorldRect* rect);  // 1 when every terrain cell of the rectangle is loaded
void quadtreeDrawDebug();
void worldDrawChunks(cWorld* world, int value, int flags);
void worldDrawPatchNodesAndDecals(cWorld* world, int pass, int kind);
void worldDrawShore(cWorld* world, int pass);
void worldDrawTerrainParticles(cWorld* world, int, int kind);
void worldUpdateWaterLevelAndShore(cWorld* world, void* view);  // defined in cWorldQuadtree
void waterFillHitAtPoint(cWorld* __restrict world, sVectorXZ* xz, sWaterHit* hit);
void treeLevelSetRange(cWorldQuadtreeLevel* level, f32 near, f32 far);
void worldDrainAndReleaseCellReads(cWorld* world);
void worldReadMaterials(cWorld* world, int, cChunkHeader*);  // 'MATL' chunk
void worldReadTextureRequestSprites(cWorld* world, int, cChunkHeader*, void* buffer, u32 count);  // 'WTRM' chunk
void worldReleaseAllCells(cWorld* world);
}

#endif
