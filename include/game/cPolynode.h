// The node of the model and contact trees (elements of the "Polynodes" freelist).
// cModelNode, sContactInfo and sTreeNode are other views of it.
#ifndef GAME_CPOLYNODE_H
#define GAME_CPOLYNODE_H

#include "game/gtypes.h"
#include "game/sVector4.h"

// One draw batch of a block: its first word tells blocks that use one value throughout
struct sPolyBatch {
  void* mpFirst;               // the sprite (texture) the batch is drawn with
  u32 mBones[2];               // the bone mask boneMaskLoadMatrices reads: any bit loads them
  u32 mDisplayListSize;
  u8* mpDisplayList;           // the first byte is the primitive command
};

// Four blocks per node, each with a list of batches
struct sPolyBlock {
  void* mpArrays[10];          // the vertex arrays, one per format
  s16 mBlendedCount;           // sMeshVertices' members (skinMesh)
  s16 mRigidCount;
  void* mpSource;
  s8 mFormat;                  // 1 or 2: the skinned array (mpArrays[mFormat]); -1 without
  u8 mFlags;                   // bit 0: every batch has the first one's first word
  u8 mCount;                   // batches
  u8 pad_33;
  sPolyBatch* mpBatches;
};

// 16 bytes nothing in the game reads or writes.
struct sPolynodeReserved {
    ~sPolynodeReserved() {}
    u8 mBytes[0x10];
};

struct cPolynode {
    static void* operator new(u32);
    cPolynode(int file, u32 maxLod, u32 shared, u32 tag, u8 tagFlags);  // reads the node from a model file
  cPolynode* mpNext;
  cPolynode* mpChild;
  f32 mScale;                  // scales the node's matrix by it
  cPolynode* mpNextLoaded;     // the list of the loaded nodes (sLoadedPolynodes)
  sPolynodeReserved mReserved;
  sVector4 mBoxA;               // the node's box: a corner's coordinate comes from here when its bit is set,
  sVector4 mBoxB;               // from here when it is clear
  f32 mBoundingSphere[4];               // read from the node chunk's head
  sVector4 mRotation;           // a quaternion
  sVector4 mPosition;           // the matrix's translation row (w is set to 1)
  sPolyBlock mBlocks[4];
  u16 mId;                    // 1, 0x96, 0x97 and 0x1F stop a search
  u16 mFlags;                 // bit 2: one of mpSlots is set
  u32 mOwnedSlots;            // bit per slot the node owns
  u8 mSlotCount;              // words in mpSlots
  u8 mMaxLod;                 // the hierarchy's detail levels: blocks 0 .. mMaxLod are used
  u8 mTagFlags;               // tagFindIdByName's flags for the node's name
  u8 mbLoaded;
  void** mpSlots;
  void* mpJointTable;         // the 'RNOD' chunk: mJointCount 0x40-byte records
  u16 mJointCount;
  u16 mIndex;                 // the node's number in its file
  void* mpHierarchy;
  u8 pad_16C[4];
};

#endif
