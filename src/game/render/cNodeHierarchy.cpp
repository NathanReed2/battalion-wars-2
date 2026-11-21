// The engine core: the node hierarchies and polynodes of the model trees and the quadtree's lists.
#include "game/engine_core_calls.h"
#include "game/fastcast.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cPolynode.h"
#include "game/cLog.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/sFreelistSlot.h"
#include "game/sLockedCache.h"
#include "game/sNodeTagQuery.h"
#include "revolution/GX.h"
#include "game/sU8Color.h"
#include "game/net/gcnConsoleReset.h"
#include <stdio.h>
#include <string.h>
#include "revolution/OS.h"
#include "game/tree_walks.h"
#include "game/gamefile_calls.h"
#include "game/cGameFile.h"
#include "game/skinning_calls.h"
#include "game/sprite_calls.h"
#include "game/net/libc.h"
#include "game/cCompoundFileLoader.h"
#include "game/cMatrix4x4.h"
#include "game/kuju_ps.h"
#include "game/sGraphicsState.h"
#include "revolution/MTX.h"
#include "game/sMeshVertices.h"
#include "game/sprite_unit_calls.h"
#include "game/cViewer.h"
#include "game/fastSqrt.h"

extern cLog* gActiveLog;      // active log
extern u16 gSpriteFlagMask;                // flags of another unit
extern "C" int stricmp(const char*, const char*);
#include "game/net/sVec2.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/msl_math_calls.h"
#include "game/cSkinningBuffer.h"
#include "game/cHardwarePad.h"
#include "game/sSprite.h"
#include "game/lockedCache.h"
#include "game/cRenderTarget.h"
#include "game/engineConstants.h"
#include "game/modelNodeTags.h"

extern const sVec2 kVec2Zero;
extern s32 gFogMode;                    // the fog mode last set (drawStateSetFogMode)
extern u8 gJointViewPlaneTest;
extern cViewer* gCurrentView;          // the view being drawn
extern u32 gDrawStateFlags;                    // draw state flags (sSprite): bit 0 while texture matrix 0x39 holds the model's
extern sVector4 gEmptyBoundsMin;                // empty-bounds minimum (1000000, ...)
extern sVector4 gEmptyBoundsMax;                // empty-bounds maximum (-1000000, ...)

// quadtree: the cells of a node hold the objects in a 0x200-byte block of the "QuadtreeObjectLists" freelist
struct sQuadtreeBlock {
  void* mpData[0x40];
  sQuadtreeObject* mpObject[0x40];
};

struct sQuadtreeCell {
  u32 mMask;                       // the or of the masks of the objects in it and below it
  void* mpBlock;                   // an object block, or after quadtreeCellAllocBlock a 0x30-byte node block
  s8 mCount;
};

struct sQuadtreeObject {
  f32 mX;                          // the place sorts it by: x and z
  f32 mY;
  f32 mZ;
  f32 mRadius;                     // the tree keeps the largest (its first word)
  sQuadtreeCell* mpCell;
  void* mpInsertCell;
  u32 mFlags;
  void* mMask;                   // its mask (the cells or it in) and the data its cell keeps for it
};

// a block record of a model file
struct sGameFileBlock {
  void* mpHeader;
  u32 mBoneMask;
  u32 mBoneMaskHigh;
  u32 mSize;
  void* mpData;
};

// the unit's data
cPolynode* gModelFileNodes[256];               // the nodes of the model file being read, by number
u16 gModelFileConnections[512];                      // its 'CNCT' pairs: parent number, child number
u32 gNodeHierarchyUnitRects[8];
u8 gPolynodeFreelistStats[0x18];

u8 gxClipDisabled = 1;                        // 0 turns the GX clipping on
f32 gQuadtreeLargeRadius[2] = {30.0f, 0.0f};

u32 sNodeCountInFile;                           // nodes in the model file being read
u32 sLinkPairCountInFile;                           // its 'CNCT' pairs
cFreelist* gNodeHierarchyFreelist;                    // "NodeHierarchies"
const char* sNodeHierarchyName;                   // its name while it is read
cNodeHierarchy* sFoundNodeHierarchy;
u32 sNodeHierarchyUnused;
cFreelist* gPolynodeFreelist;                    // "Polynodes"
u8 gModelDrawStateActive;                            // set while the models' draw state is active
cPolynode* sLoadedPolynodes;                    // the loaded nodes, linked by mpNextLoaded
u32 sPolynodeUnused;
cFreelist* sQuadtreeNodeFreelist;                    // "QuadtreeNodes"
cFreelist* sQuadtreeObjectListFreelist;                    // "QuadtreeObjectLists"

extern "C" {
void gxSetTexMatrixOffsetPair(f32, const sVec2*, const sVec2*);
void gxClearVtxDescCached();
void drawStateSetFogMode(int mode);
void quaternionToRotationMatrix(sVector4* m, const sQuaternion* q);
void matrixMultiply(cMatrix4x4* out, const cMatrix4x4* a, const cMatrix4x4* b);
f32 entriesFindFirstFlag10Value(void*);
void quadtreeCheckLargestRadius(void* tree, sQuadtreeObject* object);
void quadtreeRemoveObject(sQuadtreeObject* object);
int quadtreeSplitCell(void* tree, sQuadtreeCell* cell, const f32* bounds);
}

// operator new of the "NodeHierarchies" freelist (0xE0-byte elements)
void* cNodeHierarchy::operator new(u32) {
    return freelistTake(gNodeHierarchyFreelist, 0);
}

extern "C" {

void nodeHierarchyRelease(cNodeHierarchy* hierarchy) {
    freelistRelease(gNodeHierarchyFreelist, hierarchy);
}

int nodeHierarchyCreateFreelist(u32 count) {
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0xE0, count, 1, "NodeHierarchies", 10);
    }
    gNodeHierarchyFreelist = freelist;
    if (freelist) {
        return 1;
    }
    return 0;
}

cNodeHierarchy* nodeHierarchyDeleteCallback(cNodeHierarchy* hierarchy) {
    return nodeHierarchyDelete(hierarchy, 1);
}

void nodeHierarchyDeleteAll() {
    if (gNodeHierarchyFreelist) {
        freelistForEach(gNodeHierarchyFreelist, (cFreelistVisitor)nodeHierarchyDeleteCallback, 0);
        freelistDestroy(gNodeHierarchyFreelist, 1);
        gNodeHierarchyFreelist = 0;
    }
}

// gives node the slot words of src (by the pairs of remap), growing its slot array by extra when they do not
// fit, then does the same for each child of src and the child of node with its id
void polynodeCopySlots(cPolynode* node, cPolynode* src, sSharedNodeSlots* remap, u32 extra) {
    if (extra > node->mSlotCount - remap->mCount) {
        u32 size;
        void** slots;
        u32 count = extra + remap->mCount;
        size = count * 4;
        slots = (void**)heapAlloc(size, 1, 10);
        memset(slots, 0, size);
        memcpy(slots, node->mpSlots, node->mSlotCount * 4);
        node->mpSlots = slots;
        node->mSlotCount = count;
    }
    u32 free = node->mSlotCount - remap->mCount;
    for (u32 i = 0; i < remap->mCount; i++) {
        node->mpSlots[remap->mDst[i]] = src->mpSlots[remap->mSrc[i]];
        if (node->mpSlots[remap->mDst[i]]) {
            node->mFlags |= 4;
        }
    }
    for (src = src->mpChild; src; src = src->mpNext) {
        cPolynode* match;
        for (match = node->mpChild; match && match->mId != src->mId; match = match->mpNext) {
        }
        if (match) {
            polynodeCopySlots(match, src, remap, free);
        }
    }
}

}

// the head of a model file
struct sModelFileHead {
  u32 mVersion;
  u32 mExporter;
  u16 mNodeCount;
  u16 mMaxLod;
  u32 mLinkCount;
  f32 mBounds[4];
};

// reads the model file: its head, name and detail distances, then the 'NODE' chunks (the nodes, by number),
// 'XMEM' chunks and the 'CNCT' chunk (the parent / child pairs), which ends it; shared (when given) lends this model the
// slots of another
cNodeHierarchy::cNodeHierarchy(int file, sSharedNodeSlots* shared, int) {
    cPolynode** nodes;
    s16 number;
    u32 sharedCount;
    mMin.z = -1.0f;
    mMin.y = -1.0f;
    mMin.x = -1.0f;
    mMax.z = 1.0f;
    mMax.y = 1.0f;
    mMax.x = 1.0f;
    mMax.w = 1.0f;
    mMin.w = 1.0f;
    mbTranslucent = 0;
    mName[0] = 0;
    if (shared) {
        sharedCount = shared->mCount;
    } else {
        sharedCount = 0;
    }
    mLodDistance[0] = 1000000.0f;
    mLodDistance[1] = 1000000.0f;
    mLodDistance[2] = 1000000.0f;
    mLodDistance[3] = 1000000.0f;
    sModelFileHead head;
    readGameFile(file, &head, 0x20);
    if (head.mVersion != 0x65 || head.mExporter != 200) {
        gActiveLog->print("Out of date shape export, please re-export");
    }
    u32 length;
    char name[256];
    readGameFile(file, &length, 4);
    readGameFile(file, name, length);
    strncpy(mName, name, 0xF);
    mName[0xF] = 0;
    if (strchr(mName, '.')) {
        *strchr(mName, '.') = 0;
    }
    sNodeHierarchyName = name;
    sNodeCountInFile = head.mNodeCount;
    sLinkPairCountInFile = head.mLinkCount;
    mMaxLod = head.mMaxLod;
    f32* distance = mLodDistance;
    for (u32 i = 0; i < mMaxLod; i++) {
        readGameFileWords(file, distance, 4);
        distance++;
    }
    nodes = gModelFileNodes;
    number = 0;
    u32 nameLength;
    cChunkHeader chunk;
    do {
        int reader = file;
        if (!gameFileReadChunkHeader(&reader, &chunk)) {
            break;
        }
        char nodeName[256];
        nodeName[0] = 0;
        switch (chunk.mTag) {
        case 'XMEM': {
            u8 xmem[8];
            readGameFile(file, xmem, 8);
            modelFileReadXmem(xmem);
            break;
        }
        case 'NODE': {
            readGameFile(file, &nameLength, 4);
            readGameFile(file, nodeName, nameLength);
            u8 tagFlags = 0;
            u16 tag = tagFindIdByName(nodeName, 0xFFFF, &tagFlags);
            cPolynode* node = new cPolynode(file, mMaxLod, sharedCount, tag, tagFlags);
            *nodes = node;
            node->mpHierarchy = this;
            node->mIndex = number;
            if (!mbTranslucent) {
                u32 count = node->mBlocks[0].mCount;
                for (u32 i = 0; i < count; i++) {
                    if (spriteIsTranslucent(node->mBlocks[0].mpBatches[i].mpFirst, 1)) {
                        mbTranslucent = 1;
                    }
                }
            }
            nodes++;
            number++;
            break;
        }
        case 'CNCT': {
            gameFileReadSwapHalfwordPairs(file, (u8*)gModelFileConnections, sLinkPairCountInFile * 4);
            cPolynode* parent;
            u16* pair;
            cPolynode* child;
            cPolynode* last;
            u32 i;
            for (i = 0, pair = gModelFileConnections; i < sLinkPairCountInFile; i++) {
                child = gModelFileNodes[pair[1]];
                parent = gModelFileNodes[pair[0]];
                last = parent->mpChild;
                if (!last) {
                    parent->mpChild = child;
                } else {
                    while (last->mpNext) {
                        last = last->mpNext;
                    }
                    last->mpNext = child;
                }
                child->mpNext = 0;
                pair += 2;
            }
            break;
        }
        }
    } while (chunk.mTag != 'CNCT');
    modelFileEndXmem();
    mpTree = gModelFileNodes[0];
    mAnimationCount = gModelFileNodes[0]->mSlotCount;
    for (u32 i = 1; i < sNodeCountInFile; i++) {
        u8 count = gModelFileNodes[i]->mSlotCount;
        mAnimationCount = mAnimationCount > count ? mAnimationCount : count;
    }
    if (sharedCount) {
        u32 first = mAnimationCount - shared->mCount;
        for (u32 i = 0; i < shared->mCount; i++) {
            shared->mDst[i] = first + i;
        }
        polynodeCopySlots(mpTree, shared->mpSource->mpTree, shared, first);
    }
    memset(mAnimLength, 0, sizeof(mAnimLength));
    for (u32 n = 0; n < sNodeCountInFile; n++) {
        for (u32 i = 0; i < gModelFileNodes[n]->mSlotCount; i++) {
            if (gModelFileNodes[n]->mpSlots[i]) {
                f32 slotLength = entriesFindFirstFlag10Value(gModelFileNodes[n]->mpSlots[i]);
                f32 length = mAnimLength[i];
                f32 diff = length - slotLength;
                mAnimLength[i] = diff >= 0.0f ? length : slotLength;
            }
        }
    }
    mCentre[0] = head.mBounds[0];
    mCentre[1] = head.mBounds[1];
    mCentre[2] = head.mBounds[2];
    mSize = head.mBounds[3];
    nodeHierarchyComputeBounds(this);
    if (mpTree) {
        mpContactChain = contactChainFindFirst((sContactInfo*)mpTree);
    } else {
        mpContactChain = 0;
    }
    sNodeHierarchyName = 0;
}

extern "C" {

void polynodeDeleteTree(cPolynode* node, cPolynode* parent) {
    for (cPolynode* child = node->mpChild; child;) {
        cPolynode* next = child->mpNext;
        polynodeDeleteTree(child, node);
        child = next;
    }
    if (parent) {
        cPolynode* sibling = parent->mpChild;
        if (sibling == node) {
            parent->mpChild = sibling->mpNext;
            node->mpNext = 0;
        } else {
            while (sibling) {
                if (sibling->mpNext == node) {
                    sibling->mpNext = node->mpNext;
                    node->mpNext = 0;
                    break;
                }
                sibling = sibling->mpNext;
            }
        }
    }
    polynodeDelete(node, 1);
}

// grows the hierarchy's bounds over the eight corners of each node's box, placed by the node's rotation and
// position under parent, for node, its siblings and their children
void polynodeTreeGrowBounds(cNodeHierarchy* hierarchy, cPolynode* node, const cMatrix4x4* parent) {
    for (; node; node = node->mpNext) {
        cMatrix4x4 local;
        quaternionToRotationMatrix((sVector4*)local.m, (const sQuaternion*)&node->mRotation);
        psCopyVec4(local.m[3], &node->mPosition);
        local.m[3][3] = 1.0f;
        cMatrix4x4 world;
        matrixMultiply(&world, &local, parent);
        for (u32 i = 0; i < 8; i++) {
            sVector4 point;
            sVector4 corner;
            corner.x = (i & 1) ? node->mBoxA.x : node->mBoxB.x;
            corner.y = (i & 2) ? node->mBoxA.y : node->mBoxB.y;
            corner.z = (i & 4) ? node->mBoxA.z : node->mBoxB.z;
            psXformPoint(&point, &corner, &world);
            boundsGrowOverVector4Points((sBounds*)&hierarchy->mMin, &point, 1);
        }
        polynodeTreeGrowBounds(hierarchy, node->mpChild, &world);
    }
}

// the bounds of the node tree (the origin without one)
void nodeHierarchyComputeBounds(cNodeHierarchy* hierarchy) {
    if (hierarchy->mpTree) {
        cMatrix4x4 identity(gIdentityMatrix);
        psCopyVec4(&hierarchy->mMin, &gEmptyBoundsMin);
        psCopyVec4(&hierarchy->mMax, &gEmptyBoundsMax);
        polynodeTreeGrowBounds(hierarchy, hierarchy->mpTree, &identity);
    } else {
        psCopyVec4(&hierarchy->mMin, &gOrigin);
        psCopyVec4(&hierarchy->mMax, &gOrigin);
    }
}

cNodeHierarchy* nodeHierarchyDelete(cNodeHierarchy* hierarchy, int flag) {
    if (hierarchy) {
        cPolynode* tree = hierarchy->mpTree;
        if (tree) {
            hierarchy->mpTree = 0;
            polynodeDeleteTree(tree, 0);
        }
        if (flag > 0) {
            nodeHierarchyRelease(hierarchy);
        }
    }
    return hierarchy;
}

void polynodeCountCallback(cPolynode*, cPolynode*, void* count) {
    ++*(int*)count;
}

// The hierarchy is __restrict
int nodeHierarchyCountNodes(cNodeHierarchy* __restrict hierarchy) {
    int count = 0;
    treeWalk((sTreeNode*)hierarchy->mpTree, (void (*)(sTreeNode*, sTreeNode*, void*))polynodeCountCallback, 0, &count);
    return count;
}

void nodeHierarchyFindByNameCallback(cNodeHierarchy* hierarchy, const char* name) {
    if (!sFoundNodeHierarchy && stricmp(name, hierarchy->mName) == 0) {
        sFoundNodeHierarchy = hierarchy;
    }
}

cNodeHierarchy* nodeHierarchyFindByName(const char* name) {
    sFoundNodeHierarchy = 0;
    freelistForEach(gNodeHierarchyFreelist, (cFreelistVisitor)nodeHierarchyFindByNameCallback, (int)name);
    return sFoundNodeHierarchy;
}

void modelNodeCollectByType(cModelNode* node, cModelNode* parent, sNodeTagQuery* query) {
    cPolynode* owner = (cPolynode*)node->mpPolynode;
    cModelNode** nodes = query->mpNodes;
    cModelNode** parents = query->mpParents;
    if (owner->mId != query->mType) {
        return;
    }
    if (query->mCount < query->mMaximum) {
        if (parents) {
            *parents = parent;
            query->mpParents++;
        }
        if (nodes) {
            *nodes = node;
            query->mpNodes++;
        }
    }
    query->mCount++;
}

int nodeHierarchyStartUp() {
    gNodeHierarchyUnitRects[0] = 0;
    gNodeHierarchyUnitRects[1] = 0;
    gNodeHierarchyUnitRects[2] = 1;
    gNodeHierarchyUnitRects[3] = 1;
    gNodeHierarchyUnitRects[4] = 0;
    gNodeHierarchyUnitRects[5] = 0;
    gNodeHierarchyUnitRects[6] = 1;
    gNodeHierarchyUnitRects[7] = 1;
    return 1;
}

// empty
void nodeHierarchyShutDown() {
}

// GXSetTevSwapModeTable through the cache (cAnimatedModel's setSwapTable)
static inline void setSwapTable(int table, int red, int green, int blue, int alpha) {
    sSwapTableCache& cache = gGraphicsState.mSwapTable[table];
    if (cache.mForce || cache.mChannel[0] != red || cache.mChannel[1] != green || cache.mChannel[2] != blue || cache.mChannel[3] != alpha) {
        cache.mChannel[0] = red;
        cache.mChannel[1] = green;
        cache.mChannel[2] = blue;
        cache.mChannel[3] = alpha;
        GXSetTevSwapModeTable((GXTevSwapSel)table, (GXTevColorChan)red, (GXTevColorChan)green, (GXTevColorChan)blue, (GXTevColorChan)alpha);
        cache.mForce = 0;
    }
}

// the vertex formats 0-3 of the models (positions, normals or binormals, colours, uvs) and the draw state
// they are drawn
void modelBeginDrawState(int) {
    for (u32 i = 0; i < 4; i++) {
        if (i == 0) {
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)9, (GXCompCnt)1, (GXCompType)3, 0);
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)10, (GXCompCnt)0, (GXCompType)1, 6);
        } else if (i == 1) {
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)9, (GXCompCnt)1, (GXCompType)3, 0);
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)0x19, (GXCompCnt)1, (GXCompType)4, 0);
        } else if (i == 2) {
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)9, (GXCompCnt)1, (GXCompType)4, 0);
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)10, (GXCompCnt)0, (GXCompType)3, 14);
        } else if (i == 3) {
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)9, (GXCompCnt)1, (GXCompType)4, 0);
            GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)0x19, (GXCompCnt)1, (GXCompType)3, 14);
        }
        GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)11, (GXCompCnt)1, (GXCompType)5, 0);
        GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)13, (GXCompCnt)1, (GXCompType)3, 11);
        GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)14, (GXCompCnt)1, (GXCompType)3, 11);
        GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)15, (GXCompCnt)1, (GXCompType)3, 11);
        GXSetVtxAttrFmt((GXVtxFmt)i, (GXAttr)16, (GXCompCnt)1, (GXCompType)3, 11);
        gxClearVtxDescCached();
    }
    GXSetVtxDesc((GXAttr)10, (GXAttrType)0);
    gxSetTexMatrixOffsetPair(1.0f, &kVec2Zero, &kVec2Zero);
    gModelDrawStateActive = 1;
    gJointViewPlaneTest = 1;
    if (gFogMode != 1) {
        drawStateSetFogMode(1);
    }
    GXSetCurrentMtx(0);
    spriteResetDrawState();
    lockedCacheLoadViewState();
    u32 colour = *(u32*)gProbeColour;
    if (gGraphicsState.mChan[0].mMaterial != colour || gGraphicsState.mChan[2].mMaterial != colour) {
        gGraphicsState.mChan[0].mMaterial = colour;
        gGraphicsState.mChan[2].mMaterial = colour;
        GXSetChanMatColor(GX_COLOR0A0, *(GXColor*)&colour);
    }
    u32 clip = gxClipDisabled == 0;
    if (gGraphicsState.mClipMode != clip) {
        gGraphicsState.mClipMode = clip;
        GXSetClipMode((GXClipMode)clip);
    }
    setSwapTable(3, 0, 1, 2, 0);
}

// GXSetTevSwapMode through the cache (cMoviePlayer's setTevSwapMode)
static inline void setTevSwapMode(GXTevStageID stage, GXTevSwapSel ras, GXTevSwapSel tex) {
    if (gGraphicsState.mSwapMode[stage].mRas != ras || gGraphicsState.mSwapMode[stage].mTex != tex) {
        gGraphicsState.mSwapMode[stage].mRas = ras;
        gGraphicsState.mSwapMode[stage].mTex = tex;
        GXSetTevSwapMode(stage, ras, tex);
    }
}

// back from the models' draw state: the alpha test, vertex formats 0 and 1, direct TEV stages, no clipping and
// the default swap tables
void modelEndDrawState() {
    u32 bit;
    if ((int)gAlphaTestMode != 1 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(1, 0);
    }
    gxClearVtxDescCached();
    GXSetVtxDesc((GXAttr)10, (GXAttrType)0);
    GXSetVtxDesc((GXAttr)0x19, (GXAttrType)0);
    GXSetVtxDesc((GXAttr)15, (GXAttrType)0);
    GXSetVtxDesc((GXAttr)16, (GXAttrType)0);
    GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)10, (GXCompCnt)0, (GXCompType)1, 6);
    GXSetVtxAttrFmt((GXVtxFmt)1, (GXAttr)10, (GXCompCnt)0, (GXCompType)1, 6);
    gModelDrawStateActive = 0;
    spriteResetDrawState();
    lockedCacheClearViewStateFlag();
    for (u32 stage = 0; stage < 16; stage++) {
        bit = 1 << stage;
        if (!(gGraphicsState.mDirectMask & bit)) {
            GXSetTevDirect((GXTevStageID)stage);
            gGraphicsState.mDirectMask |= bit;
        }
    }
    if (gGraphicsState.mClipMode) {
        gGraphicsState.mClipMode = 0;
        GXSetClipMode((GXClipMode)0);
    }
    setSwapTable(3, 0, 1, 2, 3);
    for (u32 stage = 0; stage < 16; stage++) {
        setTevSwapMode((GXTevStageID)stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
}

void displayListSetCommand(u8* displayList, u32 command) {
    *displayList = (*displayList & 7) | (u8)command;
    DCStoreRange(displayList, 4);
}

void polynodeSetDisplayListCommand(cPolynode* node, int lines) {
    u32 command = 0x98;
    if (lines) {
        command = 0xB0;
    }
    for (u32 i = 0; i < 4; i += 2) {
        sPolyBatch* batch = node->mBlocks[i].mpBatches;
        for (u32 j = 0; j < node->mBlocks[i].mCount; j++) {
            displayListSetCommand(batch->mpDisplayList, command);
            batch++;
        }
    }
}

// The locked cache as the model draw uses it
struct sModelDrawCache {
  u8 pad_000[0x110];
  Mtx mView;                   // sLockedCache::m110
  u8 pad_140[0x48];
  f32 mScale;                  // the node's scale
  u8 pad_18C[0x14];
  f32 mScaled[4][4];           // the node's matrix, its first three rows scaled
  Mtx mRows;                   // the node's matrix transposed (unscaled), for the environment mapping
  Mtx mPosition;               // mScaled transposed, then times mView: the position matrix
  Mtx mNormal;                 // its inverse transpose: the normal matrix (and the sprites' texture matrix)
  u8 pad_270[0x10];
  sVertexFormat mFormats[10];  // sLockedCache::mFormats
  Mtx mJoint;                  // mJointFull transposed
  f32 mJointFull[4][4];        // a joint's matrix times its bind matrix
  sBoneMatrix mBones[64];      // sLockedCache::mBones: the position and normal matrix of each bone
  s64 mClearedBones;          // bit per bone whose matrices were cleared
};

// The models' texture matrices in the locked cache
struct sModelTexMatrices {
  Mtx mNormal;                  // the normal matrix (GXLoadNrmMtxImm 0)
  Mtx mNormalRotation;          // mNormal without its translation
  Mtx mEnvironment;             // texture matrix 0x21: the normals into [0, 1] uvs
  Mtx mEnvironmentRotation;     // texture matrix 0x24
  Mtx mScratch;
};

// loads the normal matrix of a block (the identity for one whose bit 2 is set, else the inverse transpose of
// the view matrix m110 times m1E0) and the two environment texture matrices made from it
void polyBlockLoadNormalMatrix(sPolyBlock* block) {
    sModelTexMatrices* matrices = (sModelTexMatrices*)(OS_CACHE_BASE + 0x1B70);
    if (block->mFlags & 4) {
        PSMTXIdentity(matrices->mNormal);
    } else {
        sModelDrawCache* cache = (sModelDrawCache*)OS_CACHE_BASE;
        PSMTXConcat(cache->mView, cache->mRows, matrices->mScratch);
        PSMTXInvXpose(matrices->mScratch, matrices->mNormal);
    }
    GXLoadNrmMtxImm(matrices->mNormal, 0);
    PSMTXTrans(matrices->mScratch, 0.5f, 0.5f, 0.0f);
    PSMTXConcat(matrices->mScratch, matrices->mNormal, matrices->mEnvironment);
    PSMTXScale(matrices->mScratch, 0.5f, 0.5f, 0.5f);
    PSMTXConcat(matrices->mEnvironment, matrices->mScratch, matrices->mEnvironment);
    PSMTXCopy(matrices->mNormal, matrices->mNormalRotation);
    matrices->mNormalRotation[0][3] = 0.0f;
    matrices->mNormalRotation[1][3] = 0.0f;
    matrices->mNormalRotation[2][3] = 0.0f;
    PSMTXConcat(matrices->mNormalRotation, matrices->mScratch, matrices->mEnvironmentRotation);
    GXLoadTexMtxImm(matrices->mEnvironment, 0x21, (GXMtxType)1);
    GXLoadTexMtxImm(matrices->mEnvironmentRotation, 0x24, (GXMtxType)1);
}

// the texture matrices follow bit 5 of the model flags
// The mask is __restrict
struct sBoneMask {
    void* mpModel;
    u32 mBits[2];   // one bit per bone
};

void boneMaskLoadMatrices(sBoneMask* __restrict mask) {
    u16 modelFlags = *(u16*)((u8*)mask->mpModel + 0x40);
    u32 useTexture = ((modelFlags & gSpriteFlagMask) >> 5) & 1;
    sBoneMatrix* bone = ((sLockedCache*)OS_CACHE_BASE)->mBones;
    u32 slot = 0;
    for (u32 i = 0; i < 0x40; i++) {
        if (mask->mBits[i >> 5] & (1u << (i & 31))) {
            GXLoadPosMtxImm(bone->m, slot);
            GXLoadNrmMtxImm(bone->mNormal, slot);
            if (useTexture) {
                GXLoadTexMtxImm(bone->mNormal, slot + 0x1E, GX_MTX_3x4);
            }
            slot += 3;
        }
        bone++;
    }
}

// whether any bone bit is set (inlined)
inline bool boneMaskAny(sBoneMask* m) {
    for (int i = 0; i < 2; i++) {
        if (m->mBits[i]) {
            return true;
        }
    }
    return false;
}

// draws block flags >> 24 of a node: the node's matrix scaled into the cache, the position and normal matrices
// (or those of the joints for a skinned or jointed block), the light mask of (flags >> 16) & 0xFF lights, the vertex
// arrays, then each batch with its sprite, its bones and its display list; flags bit 2 also loads texture matrix 0x39
void polynodeDrawBlock(cPolynode* node, const f32 (*matrix)[4], cAnimatedModelBase* model, u32 flags) {
    u32 i;
    void** array;
    sVertexFormat* format;
    u32 skinned;
    u32 jointed;
    u32 lightMask;
    void* data;
    struct sSprite* sprite;
    u32 stride;
    u8 blockFlags;
    u32 lights;
    u32 environment;
    u32 texture;
    sPolyBlock* block = &node->mBlocks[flags >> 24];
    sPolyBatch* batch;
    u32 count;
    if (block->mCount != 0 && node->mId != 0x20) {
        sModelDrawCache* cache = (sModelDrawCache*)OS_CACHE_BASE;
        lights = (flags >> 16) & 0xFF;
        f32 scale = cache->mScale = node->mScale;
        psScaleMtx44Rows3(cache->mScaled, matrix, scale);
        blockFlags = block->mFlags;
        environment = blockFlags & 0x20;
        if (environment) {
            cache->mRows[0][0] = matrix[0][0];
            cache->mRows[0][1] = matrix[1][0];
            cache->mRows[0][2] = matrix[2][0];
            cache->mRows[0][3] = matrix[3][0];
            cache->mRows[1][0] = matrix[0][1];
            cache->mRows[1][1] = matrix[1][1];
            cache->mRows[1][2] = matrix[2][1];
            cache->mRows[1][3] = matrix[3][1];
            cache->mRows[2][0] = matrix[0][2];
            cache->mRows[2][1] = matrix[1][2];
            cache->mRows[2][2] = matrix[2][2];
            cache->mRows[2][3] = matrix[3][2];
        }
        skinned = (blockFlags >> 2) & 1;
        jointed = (blockFlags >> 3) & 1;
        if (skinned) {
            cModelNode* root = model->mpNode;
            modelNodeTreeWalk(root, (void (*)(cModelNode*, cModelNode*, sNodeTagQuery*))jointWalkSetSkinnedBoneMatrix, 0, *(sNodeTagQuery**)((u8*)root->mpPolynode + 0x160));
            skinMesh((sMeshVertices*)block);
        } else if (jointed) {
            cModelNode* root = model->mpNode;
            modelNodeTreeWalk(root, (void (*)(cModelNode*, cModelNode*, sNodeTagQuery*))jointWalkSetBoneMatrix, 0, *(sNodeTagQuery**)((u8*)root->mpPolynode + 0x160));
        }
        texture = flags & 4;
        cache->mPosition[0][0] = cache->mScaled[0][0];
        cache->mPosition[0][1] = cache->mScaled[1][0];
        cache->mPosition[0][2] = cache->mScaled[2][0];
        cache->mPosition[0][3] = cache->mScaled[3][0];
        cache->mPosition[1][0] = cache->mScaled[0][1];
        cache->mPosition[1][1] = cache->mScaled[1][1];
        cache->mPosition[1][2] = cache->mScaled[2][1];
        cache->mPosition[1][3] = cache->mScaled[3][1];
        cache->mPosition[2][0] = cache->mScaled[0][2];
        cache->mPosition[2][1] = cache->mScaled[1][2];
        cache->mPosition[2][2] = cache->mScaled[2][2];
        cache->mPosition[2][3] = cache->mScaled[3][2];
        if (texture) {
            GXLoadTexMtxImm(cache->mPosition, 0x39, (GXMtxType)0);
            gDrawStateFlags |= 1;
        }
        if (!jointed) {
            if (skinned) {
                Mtx m;
                PSMTXIdentity(m);
                GXLoadNrmMtxImm(m, 0);
                PSMTXScale(m, cache->mScale, cache->mScale, cache->mScale);
                GXLoadPosMtxImm(m, 0);
            } else {
                PSMTXConcat(cache->mView, cache->mPosition, cache->mPosition);
                GXLoadPosMtxImm(cache->mPosition, 0);
            }
        }
        lightMask = 0;
        if (blockFlags & 0x10) {
            if (!jointed) {
                if (!skinned) {
                    PSMTXInvXpose(cache->mPosition, cache->mNormal);
                    GXLoadNrmMtxImm(cache->mNormal, 0);
                }
                if (environment) {
                    polyBlockLoadNormalMatrix(block);
                }
            }
            for (u32 i = 0; i < lights; i++) {
                lightMask |= 1 << i;
            }
        }
        array = block->mpArrays;
        format = cache->mFormats;
        for (i = 0; i < 10; i++) {
            data = *array;
            if (data) {
                u8 split = format->mSplit;
                if (!split) {
                    GXSetArray((GXAttr)format->mAttribute, data, format->mPositionBytes);
                } else {
                    stride = split + format->mSplitRest;
                    GXSetArray((GXAttr)format->mAttribute, data, (u8)stride);
                    if (format->mSplitAttribute != 0xFF) {
                        GXSetArray((GXAttr)format->mSplitAttribute, (u8*)data + split, (u8)stride);
                    }
                }
            }
            array++;
            format++;
        }
        batch = block->mpBatches;
        count = block->mCount;
        for (i = 0; i < count; i++, batch++) {
            sprite = (struct sSprite*)batch->mpFirst;
            spriteBindWithLights(sprite, lightMask);
            int texMtx = ((u8*)sprite)[0x4A];
            if (texMtx > 0) {
                GXLoadTexMtxImm(cache->mNormal, texMtx, (GXMtxType)0);
            }
            if (boneMaskAny((sBoneMask*)batch)) {
                boneMaskLoadMatrices((sBoneMask*)batch);
            }
            GXCallDisplayList(batch->mpDisplayList, batch->mDisplayListSize);
        }
        if (block->mFlags & 4) {
            skinMeshDone();
        }
        if (block->mpArrays[4]) {
            GXSetVtxDesc((GXAttr)0x19, (GXAttrType)0);
        }
        if (texture) {
            gDrawStateFlags &= ~1;
        }
        if (jointed) {
            GXSetCurrentMtx(0);
        }
    }
}

// a callback of the joint walk: the bone of a joint below 64 gets the view matrix times the joint's matrix times
// its bind matrix (bind[bone]) and its normal matrix; a joint with bit 0 of its flags gets cleared matrices instead
void jointWalkSetBoneMatrix(const cModelNode* node, cModelNode*, const f32 (*bind)[4][4]) {
    u32 bone = ((cPolynode*)node->mpPolynode)->mIndex;
    if (bone < 0x40) {
        sModelDrawCache* cache = (sModelDrawCache*)OS_CACHE_BASE;
        sBoneMatrix* matrices = &cache->mBones[bone];
        if (node->mJointFlags & 1) {
            memset(matrices, 0, sizeof(sBoneMatrix));
            cache->mClearedBones |= 1 << bone;
        } else {
            matrixMultiply((cMatrix4x4*)cache->mJointFull, (const cMatrix4x4*)bind[(u16)bone], (const cMatrix4x4*)&node->mRight);
            cache->mJoint[0][0] = cache->mJointFull[0][0];
            cache->mJoint[0][1] = cache->mJointFull[1][0];
            cache->mJoint[0][2] = cache->mJointFull[2][0];
            cache->mJoint[0][3] = cache->mJointFull[3][0];
            cache->mJoint[1][0] = cache->mJointFull[0][1];
            cache->mJoint[1][1] = cache->mJointFull[1][1];
            cache->mJoint[1][2] = cache->mJointFull[2][1];
            cache->mJoint[1][3] = cache->mJointFull[3][1];
            cache->mJoint[2][0] = cache->mJointFull[0][2];
            cache->mJoint[2][1] = cache->mJointFull[1][2];
            cache->mJoint[2][2] = cache->mJointFull[2][2];
            cache->mJoint[2][3] = cache->mJointFull[3][2];
            PSMTXConcat(cache->mView, cache->mJoint, matrices->m);
            PSMTXInvXpose(matrices->m, matrices->mNormal);
        }
    }
}

// as for a skinned block: the position matrix is also divided by the node's scale
void jointWalkSetSkinnedBoneMatrix(const cModelNode* node, cModelNode*, const f32 (*bind)[4][4]) {
    u32 bone = ((cPolynode*)node->mpPolynode)->mIndex;
    if (bone < 0x40) {
        sModelDrawCache* cache = (sModelDrawCache*)OS_CACHE_BASE;
        sBoneMatrix* matrices = &cache->mBones[bone];
        if (node->mJointFlags & 1) {
            memset(matrices, 0, sizeof(sBoneMatrix));
            cache->mClearedBones |= 1 << bone;
        } else {
            matrixMultiply((cMatrix4x4*)cache->mJointFull, (const cMatrix4x4*)bind[(u16)bone], (const cMatrix4x4*)&node->mRight);
            cache->mJoint[0][0] = cache->mJointFull[0][0];
            cache->mJoint[0][1] = cache->mJointFull[1][0];
            cache->mJoint[0][2] = cache->mJointFull[2][0];
            cache->mJoint[0][3] = cache->mJointFull[3][0];
            cache->mJoint[1][0] = cache->mJointFull[0][1];
            cache->mJoint[1][1] = cache->mJointFull[1][1];
            cache->mJoint[1][2] = cache->mJointFull[2][1];
            cache->mJoint[1][3] = cache->mJointFull[3][1];
            cache->mJoint[2][0] = cache->mJointFull[0][2];
            cache->mJoint[2][1] = cache->mJointFull[1][2];
            cache->mJoint[2][2] = cache->mJointFull[2][2];
            cache->mJoint[2][3] = cache->mJointFull[3][2];
            PSMTXConcat(cache->mView, cache->mJoint, matrices->m);
            f32 scale = cache->mScale;
            f32 inverse = 1.0f / scale;
            matrices->m[0][0] *= inverse;
            matrices->m[0][1] *= inverse;
            matrices->m[0][2] *= inverse;
            matrices->m[0][3] *= inverse;
            matrices->m[1][0] *= inverse;
            matrices->m[1][1] *= inverse;
            matrices->m[1][2] *= inverse;
            matrices->m[1][3] *= inverse;
            matrices->m[2][0] *= inverse;
            matrices->m[2][1] *= inverse;
            matrices->m[2][2] *= inverse;
            matrices->m[2][3] *= inverse;
            PSMTXInvXpose(matrices->m, matrices->mNormal);
        }
    }
}

// empty
void modelFileReadXmem(void*) {
}

void modelFileEndXmem() {
}

void gameFileReadBlockRecord(void*, int file, int, const u16* table, sGameFileBlock* block, int wide) {
    int index;
    readGameFile(file, &index, 4);
    block->mpHeader = spriteFromIndex(table[index]);
    if (!wide) {
        memset(&block->mBoneMask, 0, 8);
        readGameFile(file, &block->mBoneMask, 4);
    } else {
        readGameFile(file, &block->mBoneMask, 8);
    }
    readGameFile(file, &block->mSize, 4);
    heapAlignTop(0x20, 1, 4);
    block->mpData = heapAlloc(block->mSize, 1, 4);
    readGameFile(file, block->mpData, block->mSize);
    DCFlushRange(block->mpData, block->mSize);
}

// frees what a node owns (its owned slots and the slot array, the batch lists of its blocks, which neighbouring
// blocks may share) and takes it off the list of loaded nodes; a positive flag also gives the node back to its freelist
cPolynode* polynodeDelete(cPolynode* node, int flag) {
    if (node) {
        if (node->mpSlots) {
            for (u32 i = 0; i < node->mSlotCount; i++) {
                if ((node->mOwnedSlots & (1 << i)) && node->mpSlots[i]) {
                    if (*(void**)node->mpSlots[i]) {
                        heapReleaseNoop(*(void**)node->mpSlots[i], 0, 1, 10);
                        *(void**)node->mpSlots[i] = 0;
                    }
                    heapReleaseNoop(node->mpSlots[i], 4, 1, 10);
                    node->mpSlots[i] = 0;
                }
            }
            heapReleaseNoop(node->mpSlots, node->mSlotCount * 4, 1, 10);
            node->mpSlots = 0;
            node->mSlotCount = 0;
            node->mOwnedSlots = 0;
        }
        for (int i = 4; i-- != 0;) {
            if (i == 0 || node->mBlocks[i].mpBatches != node->mBlocks[i - 1].mpBatches) {
                for (u32 j = 0; j < 10; j++) {
                    node->mBlocks[i].mpArrays[j] = 0;
                }
                if (node->mBlocks[i].mpBatches) {
                    for (u32 j = 0; j < node->mBlocks[i].mCount; j++) {
                        node->mBlocks[i].mpBatches[j].mpDisplayList = 0;
                    }
                    heapReleaseNoop(node->mBlocks[i].mpBatches, node->mBlocks[i].mCount * sizeof(sPolyBatch), 1, 10);
                    node->mBlocks[i].mpBatches = 0;
                }
            }
            memset(&node->mBlocks[i], 0, sizeof(sPolyBlock));
        }
        for (cPolynode** link = &sLoadedPolynodes; *link; link = &(*link)->mpNextLoaded) {
            if (*link == node) {
                *link = node->mpNextLoaded;
                break;
            }
        }
        if (flag > 0) {
            polynodeRelease(node);
        }
    }
    return node;
}

// the fast casts' GQRs, and texture matrix 0x79: a projection's -1..1 square onto 0..1 (y flipped), z to 1
void gxSetUpFastCasts() {
    Mtx translation;
    Mtx scale;
    Mtx texture;
    OSInitFastCast();
    PSMTXScale(scale, 0.5f, -0.5f, 0.0f);
    PSMTXTrans(translation, 0.5f, 0.5f, 1.0f);
    PSMTXConcat(translation, scale, texture);
    GXLoadTexMtxImm(texture, 0x79, (GXMtxType)0);
}

// empty
void modelDrawShutDown() {
}

int vertexAttributeFindIndex(int tag) {
    switch (tag) {
    case 'VPOS':
        return 0;
    case 'VNRM':
        return 3;
    case 'VNBT':
        return 4;
    case 'VPNM':
        return 1;
    case 'VPNB':
        return 2;
    case 'VCOL':
        return 5;
    case 'VUV1':
        return 6;
    case 'VUV2':
        return 7;
    case 'VUV3':
        return 8;
    case 'VUV4':
        return 9;
    }
    return 0;
}

// the vertex array formats
const sVertexFormat kVertexFormats[10] = {
    {9, 0xFF, 6, 0, 0, 0},   {9, 0xA, 6, 0xE, 0xC, 8}, {9, 0x19, 6, 0x1A, 0xC, 0x14}, {0xA, 0xFF, 3, 0, 0, 0},
    {0x19, 0xFF, 0x24, 0, 0, 0}, {0xB, 0xFF, 4, 0, 0, 0}, {0xD, 0xFF, 4, 0, 0, 0},   {0xE, 0xFF, 4, 0, 0, 0},
    {0xF, 0xFF, 4, 0, 0, 0},   {0x10, 0xFF, 4, 0, 0, 0},
};

// the "Polynodes" freelist (0x170-byte elements)
void* cPolynode::operator new(u32) {
    return freelistTake(gPolynodeFreelist, 0);
}

void polynodeRelease(cPolynode* node) {
    freelistRelease(gPolynodeFreelist, node);
}

int polynodeCreateFreelist(u32 count) {
    memset(gPolynodeFreelistStats, 0, 0x14);
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x170, count, 1, "Polynodes", 10);
    }
    gPolynodeFreelist = freelist;
    if (freelist) {
        modelFileEndXmem();
        return 1;
    }
    return 0;
}

void polynodeDeleteCallback(cPolynode* node) {
    polynodeDelete(node, 1);
}

void polynodeDeleteAll() {
    if (gPolynodeFreelist) {
        freelistForEach(gPolynodeFreelist, (cFreelistVisitor)polynodeDeleteCallback, 0);
        freelistDestroy(gPolynodeFreelist, 1);
        gPolynodeFreelist = 0;
    }
}

void polynodeUpdateBlockSameFirstFlags(cPolynode* node) {
    for (int i = 0; i < 4; i++) {
        sPolyBlock* b = &node->mBlocks[i];
        if (b->mCount) {
            u32 j;
            void* first = b->mpBatches[0].mpFirst;
            b->mFlags |= 1;
            for (j = 1; j < b->mCount; j++) {
                if (b->mpBatches[j].mpFirst != first) {
                    b->mFlags &= ~1;
                }
            }
        } else {
            b->mFlags &= ~1;
        }
    }
}

// callback(first word, batch, block, argument)
// the block taken by index in each pass
void polynodeForEachBatch(cPolynode* node, void (*callback)(void*, u32, u32, void*), void* argument) {
    for (u32 i = 0; i < 4; i++) {
        sPolyBlock* block = &node->mBlocks[i];
        u32 count = block->mCount;
        for (u32 j = 0; j < count; j++) {
            if (block->mpBatches) {
                callback(block->mpBatches[j].mpFirst, j, i, argument);
            }
        }
    }
}

// the head of a node chunk of a model file (0x38 bytes after its swap)
struct sNodeFileHead {
  u16 mId;
  u16 mFlags;
  u16 mCount;                  // the batches of block 0
  u16 pad_06;
  u32 mMaterialCount;          // the records of the 'MATL' chunk
  f32 mPosition[3];
  f32 mRotation[4];
  f32 mBoundingSphere[4];
};

static inline int nextChunk(int file, cChunkHeader* header) {
    return gameFileReadChunkHeader(&file, header);
}
static inline int skipChunk(int file, cChunkHeader* header) {
    return chunkSkipBody(&file, header);
}

// whether a batch has either of its two bones
static inline BOOL batchHasBones(const sPolyBatch* batch) {
    for (int j = 0; j < 2; j++) {
        if (batch->mBones[j]) {
            return TRUE;
        }
    }
    return FALSE;
}

// the constructor: reads a node of a model file: its head (the id, unless tag is not 10000, the flags, position and
// rotation), the batch counts of blocks 1 .. maxLod, then the chunks up to 'MATL' (the box, the scale, the 'RNOD' table and
// the materials, made sprites), the vertex arrays and batches of each block, the animation slots ('ANIM' chunks when flag
// bit 2 is set; shared more slots after them) and the skinning set-up of the blocks; puts the node on the loaded list
cPolynode::cPolynode(int file, u32 maxLod, u32 shared, u32 tag, u8 tagFlags) {
    u16* index;
    u32 i;   // one counter for the loops after the counts'
    mpNext = 0;
    mpChild = 0;
    mBoxA.z = -1.0f;
    mBoxA.y = -1.0f;
    mBoxA.x = -1.0f;
    mBoxB.z = 1.0f;
    mBoxB.y = 1.0f;
    mBoxB.x = 1.0f;
    mBoxB.w = 1.0f;
    mBoxA.w = 1.0f;
    memset(mBlocks, 0, sizeof(mBlocks));
    mpJointTable = 0;
    mJointCount = 0;
    mIndex = 0;
    mMaxLod = maxLod;
    mbLoaded = 0;
    sNodeFileHead head;
    gameFileReadSwap4HalfwordsAnd12WordsAt8(file, (u8*)&head, 0x38);
    if (tag == 10000) {
        mId = head.mId;
    } else {
        mId = tag;
        head.mId = tag;
    }
    mTagFlags = tagFlags;
    mFlags = head.mFlags;
    mBlocks[0].mCount = head.mCount;
    mPosition.x = head.mPosition[0];
    mPosition.y = head.mPosition[1];
    mPosition.z = head.mPosition[2];
    mPosition.w = 1.0f;
    mBoundingSphere[0] = head.mBoundingSphere[0];
    mBoundingSphere[1] = head.mBoundingSphere[1];
    mBoundingSphere[2] = head.mBoundingSphere[2];
    mBoundingSphere[3] = head.mBoundingSphere[3];
    mRotation.x = head.mRotation[0];
    mRotation.y = head.mRotation[1];
    mRotation.z = head.mRotation[2];
    mRotation.w = head.mRotation[3];
    for (u32 i = 1; i <= maxLod; i++) {
        u16 counts[2];
        gameFileReadSwap2Halfwords(file, counts, 4);
        mBlocks[i].mCount = counts[0];
    }
    cChunkHeader chunk;
    u16 sprites[256];
    do {
        nextChunk(file, &chunk);
        switch (chunk.mTag) {
        case 'BBOX': {
            f32 box[6];
            gameFileReadSwap6Words(file, box, 0x18);
            mBoxA.x = box[0];
            mBoxA.y = box[1];
            mBoxA.z = box[2];
            mBoxA.w = 1.0f;
            mBoxB.x = box[3];
            mBoxB.y = box[4];
            mBoxB.z = box[5];
            mBoxB.w = 1.0f;
            break;
        }
        case 'VSCL':
            readGameFileWords(file, &mScale, 4);
            break;
        case 'RNOD':
            readGameFileHalfwords(file, &mJointCount, 4);
            mpJointTable = heapAlloc(mJointCount << 6, 1, 10);
            readGameFileWords(file, mpJointTable, mJointCount << 6);
            break;
        case 'MATL':
            if (chunk.mSize) {
                u8* material = (u8*)arenaPushBlock('MATL', chunk.mSize, 10);
                if (material) {
                    readGameFile(file, material, chunk.mSize);
                    index = sprites;
                    for (i = 0; i < head.mMaterialCount; i++) {
                        void* sprite = spriteFindByMaterial(material);
                        if (!sprite) {
                            sprite = spriteFreelistTake(0x4C);
                            if (sprite) {
                                sprite = spriteConstructFromMaterial(sprite, material);
                            }
                        }
                        *index = spriteToIndex(sprite);
                        material = (u8*)materialGetNext(material);
                        index++;
                    }
                    arenaPopBlock('MATL', 10);
                }
            }
            break;
        }
    } while (chunk.mTag != 'MATL');
    u32 total = 0;
    for (i = 0; i <= maxLod; i++) {
        total += mBlocks[i].mCount;
    }
    sPolyBatch* batches = (sPolyBatch*)heapAlloc(total * sizeof(sPolyBatch), 1, 10);
    for (i = 0; i <= maxLod; i++) {
        mBlocks[i].mpBatches = batches;
        batches += mBlocks[i].mCount;
    }
    heapAlignTop(0x40, 1, 10);
    mFlags |= 1;
    u32 sizes[4][10];
    memset(sizes, 0, sizeof(sizes));
    for (u32 b = 0; b <= maxLod; b++) {
        u32 batch = 0;
        while (batch < mBlocks[b].mCount) {
            nextChunk(file, &chunk);
            switch (chunk.mTag) {
            case 'VPOS':
            case 'VNRM':
            case 'VNBT':
            case 'VPNM':
            case 'VPNB':
            case 'VCOL':
            case 'VUV1':
            case 'VUV2':
            case 'VUV3':
            case 'VUV4': {
                u32 attribute = vertexAttributeFindIndex(chunk.mTag);
                if (attribute >= 1 && attribute <= 2) {
                    heapAlignTop(0x20, 1, 4);
                }
                mBlocks[b].mpArrays[attribute] = heapAlloc(chunk.mSize, 1, 4);
                readGameFile(file, mBlocks[b].mpArrays[attribute], chunk.mSize);
                DCFlushRange(mBlocks[b].mpArrays[attribute], chunk.mSize);
                sizes[b][attribute] = chunk.mSize;
                break;
            }
            case 'SCNT': {
                u32 count;
                readGameFile(file, &count, 4);
                mBlocks[b].mCount = count;
                mBlocks[b].mpBatches = (sPolyBatch*)heapAlloc(count * sizeof(sPolyBatch), 1, 10);
                break;
            }
            case 'FACE': {
                mBlocks[b].mCount = 1;
                mBlocks[b].mFlags |= 2;
                skipChunk(file, &chunk);
                break;
            }
            case 'EDGE': {
                skipChunk(file, &chunk);
                batch++;
                break;
            }
            case 'XBST':
            case 'XBS2': {
                sPolyBatch* record = &mBlocks[b].mpBatches[batch];
                batch++;
                gameFileReadBlockRecord(this, file, (int)&chunk, sprites, (sGameFileBlock*)record, chunk.mTag == 'XBS2');
                if (spriteIsTranslucent(record->mpFirst, 0)) {
                    mFlags &= ~1;
                }
                break;
            }
            }
        }
    }
    mOwnedSlots = 0;
    mSlotCount = 0;
    mpSlots = 0;
    if (mFlags & 4) {
        u32 count;
        nextChunk(file, &chunk);
        readGameFileWords(file, &count, 4);
        mSlotCount = count + shared;
        mpSlots = (void**)heapAlloc(mSlotCount * 4, 1, 10);
        memset(mpSlots, 0, mSlotCount * 4);
        for (i = 0; i < count; i++) {
            nextChunk(file, &chunk);
            if (chunk.mSize) {
                u8* animation = (u8*)arenaPushBlock('ANIM', chunk.mSize, 10);
                u32 size = chunk.mSize - 4;
                readGameFileWords(file, animation, chunk.mSize);
                mpSlots[i] = heapAlloc(4, 1, 10);
                memcpy(mpSlots[i], animation, 4);
                *(void**)mpSlots[i] = heapAlloc(size, 1, 10);
                memcpy(*(void**)mpSlots[i], animation + 4, size);
                arenaPopBlock('ANIM', 10);
                mOwnedSlots |= 1 << i;
            }
        }
    } else {
        mSlotCount = shared;
        if (mSlotCount) {
            mpSlots = (void**)heapAlloc(mSlotCount * 4, 1, 10);
            memset(mpSlots, 0, mSlotCount * 4);
        }
    }
    polynodeUpdateBlockSameFirstFlags(this);
    mpHierarchy = 0;
    for (u32 b = 0; b <= maxLod; b++) {
        sPolyBlock* block = &mBlocks[b];
        if (batchHasBones(block->mpBatches)) {
            block->mFlags |= 8;
        }
        block->mpSource = 0;
        block->mBlendedCount = 0;
        block->mRigidCount = 0;
        block->mFormat = -1;
        // the format table read through a plain pointer
        for (int f = 1; f <= 2; f++) {
            if (block->mpArrays[f]) {
                block->mpSource = block->mpArrays[f];
                block->mBlendedCount = sizes[b][f] / (((sVertexFormat*)kVertexFormats)[f].mPositionBytes + ((sVertexFormat*)kVertexFormats)[f].mExtraBytes);
                block->mFlags |= 4;
                block->mFormat = f;
            }
        }
        if (block->mpArrays[3] || block->mpArrays[4] || block->mpArrays[1] || block->mpArrays[2]) {
            block->mFlags |= 0x10;
            if (block->mpArrays[4] || block->mpArrays[2]) {
                block->mFlags |= 0x20;
            }
        }
    }
    mpNextLoaded = sLoadedPolynodes;
    sLoadedPolynodes = this;
}

sContactInfo* contactInfoGetLinkedInfo(sContactInfo* info, u16* kind) {
    sContactInfo* linked = info->mpLink->mpInfo;
    if (linked) {
        *kind = linked->mKind;
    }
    return info->mpLink->mpInfo;
}

sContactInfo* contactChainFindFirst(sContactInfo* info) {
    for (sContactInfo* node = info->mpNext; node; node = node->mpSibling) {
        u32 kind = node->mKind;
        if (kind == 1 || kind == 0x96 || kind == 0x97 || kind == 0x1F) {
            return node;
        }
    }
    return 0;
}

void quadtreeCellAllocBlock(sQuadtreeCell* cell) {
    cell->mCount = -1;
    void* block = freelistTake(sQuadtreeNodeFreelist, 0);
    if (block) {
        memset(block, 0, 0x30);
    }
    cell->mpBlock = block;
    if (!block) {
        gActiveLog->print("quadtree node list freelist full - Designer needs to increase 'Quadtree Nodes' in LevelSettings");
        cell->mCount = 0;
    }
}

}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 operator*(const sVec2& v, f32 factor) {
    sVec2 product;
    product.x = v.x * factor;
    product.y = v.y * factor;
    return product;
}

struct sSegment2 {
    sVec2 a;
    sVec2 b;
};

extern "C" {

// clips the segment in to the rectangle (x0, y0, x1, y1) into out, one side after another: 1, 0x10, 2 or 0x20
// when both ends are past x0, y0, x1 or y1, else 0. An end past a side is moved onto it along the segment; the moved end
// is always a (also when only b was past it)
int segmentClipToRect(sSegment2* out, const sSegment2* in, const f32* rect) {
    *out = *in;
    bool aOut = out->a.x < rect[0];
    bool bOut = out->b.x < rect[0];
    if (aOut && bOut) {
        return 1;
    }
    if (aOut) {
        f32 t = (rect[0] - out->a.x) / (out->b.x - out->a.x);
        out->a = (out->b - out->a) * t + out->a;
    } else if (bOut) {
        f32 t = (rect[0] - out->b.x) / (out->b.x - out->a.x);
        out->a = (out->b - out->a) * t + out->a;
    }
    aOut = out->a.y < rect[1];
    bOut = out->b.y < rect[1];
    if (aOut && bOut) {
        return 0x10;
    }
    if (aOut) {
        f32 t = (rect[1] - out->a.y) / (out->b.y - out->a.y);
        out->a = (out->b - out->a) * t + out->a;
    } else if (bOut) {
        f32 t = (rect[1] - out->b.y) / (out->b.y - out->a.y);
        out->a = (out->b - out->a) * t + out->a;
    }
    aOut = out->a.x > rect[2];
    bOut = out->b.x > rect[2];
    if (aOut && bOut) {
        return 2;
    }
    if (aOut) {
        f32 t = (rect[2] - out->a.x) / (out->b.x - out->a.x);
        out->a = (out->b - out->a) * t + out->a;
    } else if (bOut) {
        f32 t = (rect[2] - out->b.x) / (out->b.x - out->a.x);
        out->a = (out->b - out->a) * t + out->a;
    }
    aOut = out->a.y > rect[3];
    bOut = out->b.y > rect[3];
    if (aOut && bOut) {
        return 0x20;
    }
    if (aOut) {
        f32 t = (rect[3] - out->a.y) / (out->b.y - out->a.y);
        out->a = (out->b - out->a) * t + out->a;
    } else if (bOut) {
        f32 t = (rect[3] - out->b.y) / (out->b.y - out->a.y);
        out->a = (out->b - out->a) * t + out->a;
    }
    return 0;
}

int quadtreeCreateObjectListsFreelist(u32 count) {
    heapAlignTop(0x40, 1, 10);
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x200, count, 1, "QuadtreeObjectLists", 10);
    }
    sQuadtreeObjectListFreelist = freelist;
    if (freelist) {
        return 1;
    }
    return 0;
}

void quadtreeObjectListRelease(void* list) {
    freelistRelease(sQuadtreeObjectListFreelist, list);
}

void quadtreeObjectListsDeleteAll() {
    if (sQuadtreeObjectListFreelist) {
        freelistForEach(sQuadtreeObjectListFreelist, (cFreelistVisitor)quadtreeObjectListRelease, 0);
        freelistDestroy(sQuadtreeObjectListFreelist, 1);
        sQuadtreeObjectListFreelist = 0;
    }
}

int quadtreeCreateNodesFreelist(u32 count) {
    heapAlignTop(0x40, 1, 10);
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x30, count, 1, "QuadtreeNodes", 10);
    }
    sQuadtreeNodeFreelist = freelist;
    if (freelist) {
        return 1;
    }
    return 0;
}

void quadtreeNodeRelease(void* block) {
    freelistRelease(sQuadtreeNodeFreelist, block);
}

void quadtreeNodesDeleteAll() {
    if (sQuadtreeNodeFreelist) {
        freelistForEach(sQuadtreeNodeFreelist, (cFreelistVisitor)quadtreeNodeRelease, 0);
        freelistDestroy(sQuadtreeNodeFreelist, 1);
        sQuadtreeNodeFreelist = 0;
    }
}

// count - 1 as a local `last`, the block re-read from the cell for the move, the count stored, then
// tested as s8
void quadtreeRemoveObject(sQuadtreeObject* object) {
    sQuadtreeCell* cell = object->mpCell;
    if (cell) {
        s32 count = cell->mCount;
        sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
        for (s32 i = 0; i < count; i++) {
            if (block->mpObject[i] == object) {
                s32 last = count - 1;
                if (last != i) {
                    sQuadtreeBlock* slots = (sQuadtreeBlock*)cell->mpBlock;
                    slots->mpData[i] = slots->mpData[last];
                    slots->mpObject[i] = slots->mpObject[last];
                }
                quadtreeCellUpdateMask(object->mpInsertCell);
                object->mpCell = 0;
                object->mpInsertCell = 0;
                object->mFlags = 0;
                cell->mCount = count - 1;
                if ((s8)(count - 1) == 0) {
                    freelistRelease(sQuadtreeObjectListFreelist, cell->mpBlock);
                    cell->mpBlock = 0;
                }
                return;
            }
        }
    }
}

// compares the tree's widest radius with 30.0 and keeps nothing
void quadtreeCheckLargestRadius(void* tree, sQuadtreeObject* object) {
    f32 limit = gQuadtreeLargeRadius[0];
    f32 widest = 0.0f;
    if (*(f32*)tree > limit) {
        widest = *(f32*)tree;
    }
}

// a square of the quadtree: x0, z0, x1, z1
struct sQuadSquare {
    sVec2 mLow;
    sVec2 mHigh;
};

// puts object into the quadtree below cell (whose square is bounds: x0, z0, x1, z1): down the node cells to the
// leaf of its place (or-ing its mask into each), into that leaf's object block (from the "QuadtreeObjectLists" freelist)
// unless it is there already; a leaf of 0x40 objects is split. The tree's first word keeps the largest radius
void quadtreeInsertBelow(void* tree, sQuadtreeCell* cell, const f32* bounds, sQuadtreeObject* object) {
    sVec2 place;
    sVec2 middle;
    place.x = object->mX;
    place.y = object->mZ;
    if (object->mRadius > *(f32*)tree) {
        *(f32*)tree = object->mRadius;
        quadtreeCheckLargestRadius(tree, object);
    }
    sQuadtreeCell* node = cell;
    sQuadSquare square;
    *(u64*)&square.mLow = ((const u64*)bounds)[0];   // each corner as one 64-bit word
    *(u64*)&square.mHigh = ((const u64*)bounds)[1];
    while (node->mCount < 0) {
        node->mMask |= (u32)object->mMask;
        middle = (square.mLow + square.mHigh) * 0.5f;
        if (place.x < middle.x) {
            if (place.y < middle.y) {
                square.mHigh = middle;
                node = (sQuadtreeCell*)node->mpBlock;
            } else {
                square.mLow.y = middle.y;
                square.mHigh.x = middle.x;
                node = (sQuadtreeCell*)node->mpBlock + 2;
            }
        } else {
            if (place.y < middle.y) {
                square.mLow.x = middle.x;
                square.mHigh.y = middle.y;
                node = (sQuadtreeCell*)node->mpBlock + 1;
            } else {
                square.mLow = middle;
                node = (sQuadtreeCell*)node->mpBlock + 3;
            }
        }
    }
    node->mMask |= (u32)object->mMask;
    if (node != object->mpCell) {
        quadtreeRemoveObject(object);
        sQuadtreeBlock* block = (sQuadtreeBlock*)node->mpBlock;
        s32 count = node->mCount;
        if (!block) {
            block = (sQuadtreeBlock*)(node->mpBlock = freelistTake(sQuadtreeObjectListFreelist, 0));
            if (!block) {
                gActiveLog->print("quadtree object list freelist full - Designer needs to increase 'Quadtree Object Lists' in LevelSettings");
            }
        }
        block->mpObject[count] = object;
        s8 next = count + 1;
        block->mpData[count] = object->mMask;
        object->mpCell = node;
        node->mCount = next;
        if (next == 0) {
            freelistRelease(sQuadtreeObjectListFreelist, node->mpBlock);
            node->mpBlock = 0;
        }
        quadtreeCellUpdateMask(cell);
        if (node->mCount >= 0x40) {
            quadtreeSplitCell(tree, node, (f32*)&square);
        }
    }
}

void quadtreeInsertObjectInCell(void* tree, sQuadtreeCell* cell, const f32* bounds, sQuadtreeObject* object) {
    quadtreeInsertBelow(tree, cell, bounds, object);
    object->mpInsertCell = cell;
}

// clears and sets flag bits of every object in the cell and the cells below it
void quadtreeCellSetObjectFlags(sQuadtreeCell* cell, u32 clear, u32 set) {
    s32 count = cell->mCount;
    if (count < 0) {
        for (s32 i = 0; i < 4; i++) {
            quadtreeCellSetObjectFlags(&((sQuadtreeCell*)cell->mpBlock)[i], clear, set);
        }
    } else {
        sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
        if (block) {
            sQuadtreeObject** objects = block->mpObject;
            u32 keep = ~clear;
            while (count--) {
                u32 flags = (*objects)->mFlags & keep;
                (*objects)->mFlags = flags | set;
                objects++;
            }
        }
    }
}

// the same as quadtreeCellSetObjectFlags (a second copy)
void quadtreeCellSetObjectFlagsB(sQuadtreeCell* cell, u32 clear, u32 set) {
    s32 count = cell->mCount;
    if (count < 0) {
        for (s32 i = 0; i < 4; i++) {
            quadtreeCellSetObjectFlagsB(&((sQuadtreeCell*)cell->mpBlock)[i], clear, set);
        }
    } else {
        sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
        if (block) {
            sQuadtreeObject** objects = block->mpObject;
            u32 keep = ~clear;
            while (count--) {
                u32 flags = (*objects)->mFlags & keep;
                (*objects)->mFlags = flags | set;
                objects++;
            }
        }
    }
}

// a box of the quadtree's culling: (-1, -1, -1) .. (1, 1, 1) until it is set
struct sQuadBox {
    sQuadBox() {
        mMin.x = mMin.y = mMin.z = -1.0f;
        mMax.x = mMax.y = mMax.z = 1.0f;
        mMin.w = mMax.w = 1.0f;
    }
    sVector4 mMin;
    sVector4 mMax;
};

// the squared distance between an object's centre and a sphere's
static inline f32 sphereDistanceSq(const void* object, const f32* sphere) {
    return psDistSq3(object, sphere);
}
// the box's signed distance to the plane from its far / near corner
static inline f32 farDistance(const f32* plane, const sQuadBox* box) {
    return psBoxPlaneDistFar(plane, box);
}
static inline f32 nearDistance(const f32* plane, const sQuadBox* box) {
    return psBoxPlaneDistNear(plane, box);
}

// 0 when the box is behind one of the six planes, 1 when it crosses one, 2 when it is inside them all
static inline int quadBoxClassify(const f32 (*planes)[4], const sQuadBox* box) {
    u32 i;
    for (i = 0; i < 6; i++) {
        bool inside = farDistance(planes[i], box) > 0.0f;
        if (!inside) {
            return 0;
        }
    }
    for (i = 0; i < 6; i++) {
        bool inside = nearDistance(planes[i], box) > 0.0f;
        if (!inside) {
            return 1;
        }
    }
    return 2;
}

// sets the per-view bits of view in the objects of the cell (square: x0, z0, x1, z1, from y -5000 to 5000)
// against the six planes: the two bits at 2 * view say 0 (not seen), 1 (crossing) or 2 (inside); a crossing node cell
// is split into its four children, a crossing leaf has each object's sphere tested
void quadtreeCellCullView(sQuadtreeCell* cell, const sQuadSquare* square, const f32 (*planes)[4], int view) {
    u32 shift = view * 2;
    int first = MODEL_VIEW_FIRST >> view;
    u32 clear = 3 << shift;
    u32 inside = (2 << shift) | first | MODEL_PER_VIEW;
    u32 partial = (1 << shift) | first | MODEL_PER_VIEW;
    u32 outside = MODEL_PER_VIEW | first;
    sQuadBox box;
    box.mMin.x = square->mLow.x;
    box.mMin.y = -5000.0f;
    box.mMin.z = square->mLow.y;
    box.mMax.x = square->mHigh.x;
    box.mMax.y = 5000.0f;
    box.mMax.z = square->mHigh.y;
    switch (quadBoxClassify(planes, &box)) {
    case 2:
        quadtreeCellSetObjectFlagsB(cell, clear, inside);
        break;
    case 1: {
        int i;
        u32 keep;
        sQuadtreeObject** objects;
        s32 count = cell->mCount;
        if (count < 0) {
            sVec2 middle;
            middle = (square->mLow + square->mHigh) * 0.5f;
            for (i = 0; i < 4; i++) {
                sQuadSquare child;
                switch (i) {
                case 0:
                default:
                    child.mLow.x = square->mLow.x;
                    child.mLow.y = square->mLow.y;
                    child.mHigh.x = middle.x;
                    child.mHigh.y = middle.y;
                    break;
                case 1:
                    child.mLow.x = middle.x;
                    child.mLow.y = square->mLow.y;
                    child.mHigh.x = square->mHigh.x;
                    child.mHigh.y = middle.y;
                    break;
                case 2:
                    child.mLow.x = square->mLow.x;
                    child.mLow.y = middle.y;
                    child.mHigh.x = middle.x;
                    child.mHigh.y = square->mHigh.y;
                    break;
                case 3:
                    child.mLow.x = middle.x;
                    child.mLow.y = middle.y;
                    child.mHigh.x = square->mHigh.x;
                    child.mHigh.y = square->mHigh.y;
                    break;
                }
                quadtreeCellCullView((sQuadtreeCell*)((u8*)cell->mpBlock + i * sizeof(sQuadtreeCell)), &child, planes,
                                     view);
            }
        } else {
            sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
            if (block) {
                objects = block->mpObject;
                keep = ~clear;
                while (count--) {
                    switch (frustumClassifySphere(&gCurrentView->mFrustum, (const sVector4*)*objects)) {
                    case 2: {
                        u32 flags = (*objects)->mFlags;
                        flags &= keep;
                        flags |= inside;
                        (*objects)->mFlags = flags;
                        break;
                    }
                    case 1: {
                        u32 flags = (*objects)->mFlags;
                        flags &= keep;
                        flags |= partial;
                        (*objects)->mFlags = flags;
                        break;
                    }
                    case 0:
                    default: {
                        u32 flags = (*objects)->mFlags;
                        flags &= keep;
                        flags |= outside;
                        (*objects)->mFlags = flags;
                        break;
                    }
                    }
                    objects++;
                }
            }
        }
        break;
    }
    case 0:
    default:
        quadtreeCellSetObjectFlags(cell, clear, outside);
        break;
    }
}

int quadtreeSplitCell(void* tree, sQuadtreeCell* cell, const f32* bounds) {
    sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
    s32 count = cell->mCount;
    if (bounds[2] - bounds[0] > 0.2f) {
        if (block) {
            sQuadtreeObject** objects = block->mpObject;
            quadtreeCellAllocBlock(cell);
            while (count--) {
                sQuadtreeObject* object = *objects;
                object->mpCell = 0;
                quadtreeInsertBelow(tree, cell, bounds, object);
                objects++;
            }
            freelistRelease(sQuadtreeObjectListFreelist, block);
        }
        return 1;
    }
    return 0;
}

void treeRootConstruct(f32* value) {
    *value = 0.0f;
}

// the deleting destructor of a 4-byte object
void* treeRootDestroy(void* object, int flag) {
    if (object && flag > 0) {
        heapReleaseNoop(object, 4, 1, 10);
    }
    return object;
}

// the four children of a node cell's square around its middle (0: low x and z, 1: high x, 2: high z, 3: both)
static inline void quadChildSquare(sQuadSquare* child, const sQuadSquare* square, const sVec2& middle, int i) {
    switch (i) {
    case 0:
    default:
        child->mLow.x = square->mLow.x;
        child->mLow.y = square->mLow.y;
        child->mHigh.x = middle.x;
        child->mHigh.y = middle.y;
        break;
    case 1:
        child->mLow.x = middle.x;
        child->mLow.y = square->mLow.y;
        child->mHigh.x = square->mHigh.x;
        child->mHigh.y = middle.y;
        break;
    case 2:
        child->mLow.x = square->mLow.x;
        child->mLow.y = middle.y;
        child->mHigh.x = middle.x;
        child->mHigh.y = square->mHigh.y;
        break;
    case 3:
        child->mLow.x = middle.x;
        child->mLow.y = middle.y;
        child->mHigh.x = square->mHigh.x;
        child->mHigh.y = square->mHigh.y;
        break;
    }
}

typedef int (*sQuadVisitor)(sQuadtreeObject* object, void* argument);
// the sphere, cylinder and point walks also hand over the squared distance they tested
typedef int (*sQuadDistanceVisitor)(sQuadtreeObject* object, void* argument, f32 distanceSq);

// calls visit(object, argument) for each object of the cell (square: x0, z0, x1, z1) and the cells below it
// whose mask has a bit of mask and whose sphere touches sphere (x, y, z, radius; the tree's first word is the largest
// radius); returns the number of calls, or its complement when a call returned 0 (which stops the walk)
int quadtreeVisitSphere(void* tree, sQuadtreeCell* cell, const sQuadSquare* square, const f32* sphere, u32 mask, sQuadDistanceVisitor visit,
                void* argument) {
    int count = 0;
    if (mask & cell->mMask) {
        f32 reach = sphere[3] + *(f32*)tree;
        sQuadSquare area;
        area.mLow.x = sphere[0] - reach;
        area.mLow.y = sphere[2] - reach;
        area.mHigh.x = sphere[0] + reach;
        area.mHigh.y = sphere[2] + reach;
        if (cell->mCount < 0) {
            sVec2 middle;
            middle = (square->mLow + square->mHigh) * 0.5f;
            for (int i = 0; i < 4; i++) {
                sQuadSquare child;
                quadChildSquare(&child, square, middle, i);
                bool overlap;
                if (area.mLow.x > child.mHigh.x || area.mLow.y > child.mHigh.y || area.mHigh.x < child.mLow.x
                    || area.mHigh.y < child.mLow.y) {
                    overlap = false;
                } else {
                    overlap = true;
                }
                if (overlap) {
                    int found = quadtreeVisitSphere(tree, &((sQuadtreeCell*)cell->mpBlock)[i], &child, sphere, mask, visit, argument);
                    if (found & 0x80000000) {
                        count += ~found;
                        return ~count;
                    }
                    count += found;
                }
            }
        } else {
            sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
            s32 n = cell->mCount;
            if (block) {
                void** masks = block->mpData;
                while (n--) {
                    if ((u32)*masks & mask) {
                        sQuadtreeObject* object = ((sQuadtreeObject**)masks)[0x40];
                        f32 distanceSq = sphereDistanceSq(object, sphere);
                        f32 touchSq = object->mRadius + sphere[3];
                        touchSq *= touchSq;
                        bool touching = distanceSq < touchSq;
                        if (touching) {
                            count++;
                            if (!visit(object, argument, distanceSq)) {
                                return ~count;
                            }
                        }
                    }
                    masks++;
                }
            }
        }
    }
    return count;
}

// as for an upright cylinder query (x, y, z, -, -, radius, top y, bottom y): the objects whose sphere
// reaches it across x and z and lies within the radius of its height
int quadtreeVisitCylinder(void* tree, sQuadtreeCell* cell, const sQuadSquare* square, const f32* query, u32 mask, sQuadDistanceVisitor visit,
                void* argument) {
    int count = 0;
    if (mask & cell->mMask) {
        f32 reach = query[5] + *(f32*)tree;
        sQuadSquare area;
        area.mLow.x = query[0] - reach;
        area.mLow.y = query[2] - reach;
        area.mHigh.x = query[0] + reach;
        area.mHigh.y = query[2] + reach;
        if (cell->mCount < 0) {
            sVec2 middle;
            middle = (square->mLow + square->mHigh) * 0.5f;
            for (int i = 0; i < 4; i++) {
                sQuadSquare child;
                quadChildSquare(&child, square, middle, i);
                bool overlap;
                if (area.mLow.x > child.mHigh.x || area.mLow.y > child.mHigh.y || area.mHigh.x < child.mLow.x
                    || area.mHigh.y < child.mLow.y) {
                    overlap = false;
                } else {
                    overlap = true;
                }
                if (overlap) {
                    int found = quadtreeVisitCylinder(tree, &((sQuadtreeCell*)cell->mpBlock)[i], &child, query, mask, visit, argument);
                    if (found & 0x80000000) {
                        count += ~found;
                        return ~count;
                    }
                    count += found;
                }
            }
        } else {
            sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
            s32 n = cell->mCount;
            if (block) {
                void** masks = block->mpData;
                while (n--) {
                    if ((u32)*masks & mask) {
                        sQuadtreeObject* object = ((sQuadtreeObject**)masks)[0x40];
                        f32 distanceSq = (object->mX - query[0]) * (object->mX - query[0]) + (object->mZ - query[2]) * (object->mZ - query[2]);
                        if (distanceSq < (query[5] + object->mRadius) * (query[5] + object->mRadius)
                            && object->mY >= query[7] - object->mRadius
                            && object->mY <= query[6] + object->mRadius) {
                            count++;
                            if (!visit(object, argument, distanceSq)) {
                                return ~count;
                            }
                        }
                    }
                    masks++;
                }
            }
        }
    }
    return count;
}

int quadtreeLeafVisitSegment(void* tree, sQuadtreeCell* cell, const f32* segment, u32 mask, sQuadDistanceVisitor visit, void* argument);
int quadtreeLeafVisitSegmentXZ(void* tree, sQuadtreeCell* cell, const f32* segment, u32 mask, sQuadDistanceVisitor visit, void* argument);

// the cells along a segment (from x, z to x, z): each cell whose square, grown by the tree's
// largest radius, the segment crosses; its leaves are searched by quadtreeLeafVisitSegment (mode 1) or
// quadtreeLeafVisitSegmentXZ (mode 2). Returns the number of calls of visit, or its complement when one returned 0
int quadtreeVisitSegment(void* tree, sQuadtreeCell* cell, const sQuadSquare* square, const f32* segment, u32 mask, int mode,
                sQuadDistanceVisitor visit, void* argument) {
    int count = 0;
    sSegment2 path;
    path.a.x = segment[0];
    path.a.y = segment[2];
    path.b.x = segment[4];
    path.b.y = segment[6];
    f32 reach = *(f32*)tree;
    sSegment2 clipped;
    sQuadSquare grown;
    grown.mLow.x = square->mLow.x - reach;
    grown.mLow.y = square->mLow.y - reach;
    grown.mHigh.x = square->mHigh.x + reach;
    grown.mHigh.y = square->mHigh.y + reach;
    if (segmentClipToRect(&clipped, &path, (f32*)&grown) == 0 && (mask & cell->mMask)) {
        if (cell->mCount < 0) {
            sVec2 middle;
            middle = (square->mLow + square->mHigh) * 0.5f;
            for (int i = 0; i < 4; i++) {
                sQuadSquare child;
                quadChildSquare(&child, square, middle, i);
                f32 childReach = *(f32*)tree;
                grown.mLow.x = child.mLow.x - childReach;
                grown.mLow.y = child.mLow.y - childReach;
                grown.mHigh.x = child.mHigh.x + childReach;
                grown.mHigh.y = child.mHigh.y + childReach;
                if (segmentClipToRect(&clipped, &path, (f32*)&grown) == 0) {
                    int found = quadtreeVisitSegment(tree, &((sQuadtreeCell*)cell->mpBlock)[i], &child, segment, mask, mode, visit,
                                            argument);
                    if (found & 0x80000000) {
                        count += ~found;
                        return ~count;
                    }
                    count += found;
                }
            }
        } else if (mode == 1) {
            int found = quadtreeLeafVisitSegment(tree, cell, segment, mask, visit, argument);
            if (found & 0x80000000) {
                count += ~found;
                return ~count;
            }
            count += found;
        } else if (mode == 2) {
            int found = quadtreeLeafVisitSegmentXZ(tree, cell, segment, mask, visit, argument);
            if (found & 0x80000000) {
                count += ~found;
                return ~count;
            }
            count += found;
        }
    }
    return count;
}

// as for a point (x, z): the objects whose sphere holds it across x and z
int quadtreeVisitPoint(void* tree, sQuadtreeCell* cell, const sQuadSquare* square, const sVec2* query, u32 mask, sQuadDistanceVisitor visit,
                void* argument) {
    int count = 0;
    if (mask & cell->mMask) {
        const f32& reach = *(f32*)tree;
        sQuadSquare area;
        area.mLow.x = query->x - reach;
        area.mLow.y = query->y - reach;
        area.mHigh.x = query->x + reach;
        area.mHigh.y = query->y + reach;
        if (cell->mCount < 0) {
            sVec2 middle;
            middle = (square->mLow + square->mHigh) * 0.5f;
            for (int i = 0; i < 4; i++) {
                sQuadSquare child;
                quadChildSquare(&child, square, middle, i);
                bool overlap;
                if (area.mLow.x > child.mHigh.x || area.mLow.y > child.mHigh.y || area.mHigh.x < child.mLow.x
                    || area.mHigh.y < child.mLow.y) {
                    overlap = false;
                } else {
                    overlap = true;
                }
                if (overlap) {
                    int found = quadtreeVisitPoint(tree, &((sQuadtreeCell*)cell->mpBlock)[i], &child, query, mask, visit, argument);
                    if (found & 0x80000000) {
                        count += ~found;
                        return ~count;
                    }
                    count += found;
                }
            }
        } else {
            sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
            s32 n = cell->mCount;
            if (block) {
                void** masks = block->mpData;
                while (n--) {
                    if ((u32)*masks & mask) {
                        sQuadtreeObject* object = ((sQuadtreeObject**)masks)[0x40];
                        sVec2 delta;
                        delta.x = object->mX - query->x;
                        delta.y = object->mZ - query->y;
                        f32 radiusSquared = object->mRadius * object->mRadius;
                        f32 distanceSq = delta.x * delta.x + delta.y * delta.y;
                        if (distanceSq < radiusSquared) {
                            count++;
                            if (!visit(object, argument, distanceSq)) {
                                return ~count;
                            }
                        }
                    }
                    masks++;
                }
            }
        }
    }
    return count;
}

// a - b over xyz
static inline void subXyz(sVector4* d, const sVector4* a, const sVector4* b) {
    psSubVec3(d, a, b);
}

// a - b over xyz in pairs, w from a, by value
static inline sVector4 quadDifference(const sVector4& a, const sVector4& b) {
    sVector4 difference;
    subXyz(&difference, &a, &b);
    difference.w = a.w;
    return difference;
}

// mode 1 of quadtreeVisitSegment: the objects of a leaf whose sphere the segment enters
int quadtreeLeafVisitSegment(void* tree, sQuadtreeCell* cell, const f32* segment, u32 mask, sQuadDistanceVisitor visit, void* argument) {
    void** masks;
    int count = 0;
    sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
    if (block) {
        const sVector4* start = (const sVector4*)segment;
        sVector4 direction;
        direction = quadDifference(start[1], start[0]);
        f32 length = fastSqrt(vecLengthSq(&direction));
        if (length > 0.0f) {
            psScaleVec4(&direction, &direction, 1.0f / length);
        }
        s32 n = cell->mCount;
        masks = block->mpData;
        while (n--) {
            if ((u32)*masks & mask) {
                sQuadtreeObject* object = ((sQuadtreeObject**)masks)[0x40];
                sVector4 offset;
                offset = quadDifference(*(const sVector4*)object, start[0]);
                f32 radiusSq = object->mRadius * object->mRadius;
                f32 distanceSq = psLengthSq3(&offset);
                bool hit = distanceSq < radiusSq;
                if (!hit) {
                    f32 along = psDot3(&offset, &direction);
                    if (along > 0.0f) {
                        f32 square = along * along;
                        f32 miss = distanceSq - square;
                        f32 inner = radiusSq - miss;
                        if (inner > 0.0f && along - psSqrtNewton(inner) < length) {
                            hit = true;
                        }
                    }
                }
                if (hit) {
                    count++;
                    if (!visit(object, argument, distanceSq)) {
                        return ~count;
                    }
                }
            }
            masks++;
        }
    }
    return count;
}

// mode 2 of quadtreeVisitSegment: as mode 1 across x and z only (the objects' circles the segment enters)
int quadtreeLeafVisitSegmentXZ(void* tree, sQuadtreeCell* cell, const f32* segment, u32 mask, sQuadDistanceVisitor visit, void* argument) {
    sQuadtreeBlock* block = (sQuadtreeBlock*)cell->mpBlock;
    s32 n = cell->mCount;
    int count = 0;
    if (block) {
        sVec2 direction;
        direction.x = segment[4] - segment[0];
        direction.y = segment[6] - segment[2];
        f32 lengthSq = direction.x * direction.x + direction.y * direction.y;
        f32 length = psSqrtNewton(lengthSq);
        if (length > 0.0f) {
            f32 inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
        }
        void** masks = block->mpData;
        while (n--) {
            if ((u32)*masks & mask) {
                sQuadtreeObject* object = ((sQuadtreeObject**)masks)[0x40];
                sVec2 offset;
                offset.x = object->mX - segment[0];
                offset.y = object->mZ - segment[2];
                f32 distanceSq = offset.x * offset.x + offset.y * offset.y;
                f32 radiusSq = object->mRadius * object->mRadius;
                bool hit = distanceSq < radiusSq;
                if (!hit) {
                    f32 along = offset.x * direction.x + offset.y * direction.y;
                    if (along > 0.0f) {
                        f32 square = along * along;
                        f32 miss = distanceSq - square;
                        f32 inner = radiusSq - miss;
                        if (inner > 0.0f && along - psSqrtNewton(inner) < length) {
                            hit = true;
                        }
                    }
                }
                if (hit) {
                    count++;
                    if (!visit(object, argument, distanceSq)) {
                        return ~count;
                    }
                }
            }
            masks++;
        }
    }
    return count;
}

// makes the mask of a cell the or of its children's (themselves made again) or of its objects'; returns it
u32 quadtreeCellUpdateMask(void* node) {
    sQuadtreeCell* cell = (sQuadtreeCell*)node;
    s32 n = cell->mCount;
    u32 mask;
    if (n < 0) {
        mask = 0;
        for (int i = 0; i < 4; i++) {
            mask |= quadtreeCellUpdateMask(&((sQuadtreeCell*)cell->mpBlock)[i]);
        }
    } else {
        void** masks = (void**)cell->mpBlock;
        mask = 0;
        if (masks) {
            while (n--) {
                mask |= (u32)*masks;
                masks++;
            }
        }
    }
    cell->mMask = mask;
    return mask;
}

void quadtreeStoreObjectData(sQuadtreeObject* object) {
    sQuadtreeBlock* block;
    sQuadtreeCell* cell = object->mpCell;
    if (!cell) {
        return;
    }
    block = (sQuadtreeBlock*)cell->mpBlock;
    s32 count = cell->mCount;
    if (!block) {
        return;
    }
    for (s32 i = 0; i < count; i++) {
        if (block->mpObject[i] == object) {
            block->mpData[i] = object->mMask;
        }
    }
}

}
