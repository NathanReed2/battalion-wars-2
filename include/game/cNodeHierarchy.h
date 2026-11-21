// The model resource: what sDestroyBase::Model and cAnimatedModelBase::mpResource point to.
// Read from a 'MODL' chunk by the constructor.
#ifndef GAME_CNODEHIERARCHY_H
#define GAME_CNODEHIERARCHY_H

#include "game/gtypes.h"
#include "game/sVector4.h"

struct cModelNode;

struct sContactInfo;

struct cPolynode;
class cNodeHierarchy;

// The constructor's second argument: another hierarchy whose node slots the new one shares; copies slot mSrc[i] of
// its nodes to slot mDst[i] of the matching new ones
struct sSharedNodeSlots {
  u32 mCount;
  cNodeHierarchy* mpSource;
  u32 mSrc[32];
  u32 mDst[32];
};

class cNodeHierarchy {
public:
    static void* operator new(u32);
    cNodeHierarchy(int, sSharedNodeSlots*, int);  // reads the 'MODL' chunk of the game file; the callers pass 0, 0
    ~cNodeHierarchy();                       // frees mpTree
    static void operator delete(void*);      // gives the element back to the freelist

  f32 mCentre[3];               // copied with mSize from the chunk head
  f32 mSize;                   // over 50.0 sets sDestroyBase::ObjFlags bit 0x800; the radius of the controllers' ground query
  sVector4 mMin;               // bounding box; half of mMax.y - mMin.y is the height of the centre
  sVector4 mMax;               // mMax.y == mMin.y: an object without collision
  cPolynode* mpTree;          // root of the node tree
  void* mpContactChain;               // contactChainFindFirst(mpTree), 0 without a tree
  f32 mAnimLength[(0xB8 - 0x38) / 4];   // per animation number: added to the start time
    u16 mAnimationCount;         // 0: a plain model, else an animated one
    u8 mMaxLod;                  // the detail level is at most this
    u8 mbTranslucent;                   // nonzero sets bit 4 of the model's mVisibleFlags
    f32 mLodDistance[4];         // the detail level rises with the distance past each of them
    char mName[0x14];            // compared case-insensitively
};

extern "C" {
u32 quadtreeCellUpdateMask(void* node);
void modelBeginDrawState(int);  // vertex formats of the 4 slots, then fog, matrix, material colour, clip mode, TEV swap tables
void modelEndDrawState();
sContactInfo* contactInfoGetLinkedInfo(sContactInfo* info, u16* kind);
cNodeHierarchy* nodeHierarchyFindByName(const char* name);
sContactInfo* contactChainFindFirst(sContactInfo* info);
void modelFileReadXmem(void*);
void modelFileEndXmem();
void jointWalkSetBoneMatrix(const cModelNode* node, cModelNode*, const f32 (*bind)[4][4]);
void jointWalkSetSkinnedBoneMatrix(const cModelNode* node, cModelNode*, const f32 (*bind)[4][4]);
void nodeHierarchyComputeBounds(cNodeHierarchy* hierarchy);
void nodeHierarchyFindByNameCallback(cNodeHierarchy* hierarchy, const char* name);
void nodeHierarchyRelease(cNodeHierarchy* hierarchy);
void polynodeCopySlots(cPolynode* node, cPolynode* src, sSharedNodeSlots* remap, u32 extra);
void polynodeCountCallback(cPolynode*, cPolynode*, void* count);
void polynodeDeleteCallback(cPolynode* node);
void polynodeDeleteTree(cPolynode* node, cPolynode* parent);
void polynodeRelease(cPolynode* node);
void quadtreeNodeRelease(void* block);
void quadtreeObjectListRelease(void* list);
cPolynode* polynodeDelete(cPolynode* node, int flag);
int nodeHierarchyStartUp();  // returns 1
void nodeHierarchyShutDown();
void modelDrawShutDown();
void gxSetUpFastCasts();
int nodeHierarchyCreateFreelist(u32 count);
int polynodeCreateFreelist(u32 count);
int quadtreeCreateNodesFreelist(u32 count);
int quadtreeCreateObjectListsFreelist(u32 count);
void nodeHierarchyDeleteAll();
void polynodeDeleteAll();
void quadtreeNodesDeleteAll();
void quadtreeObjectListsDeleteAll();
int nodeHierarchyCountNodes(cNodeHierarchy* __restrict hierarchy);
cNodeHierarchy* nodeHierarchyDelete(cNodeHierarchy* hierarchy, int flag);
void* treeRootDestroy(void* object, int flag);
}

#endif
