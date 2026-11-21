// The vertex arrays of a skinned mesh part and the vertices they are made from;
// skinMesh fills the array of the part's format from the source vertices.
#ifndef GAME_SMESHVERTICES_H
#define GAME_SMESHVERTICES_H

#include "game/gtypes.h"

// A vertex array format of the part (kVertexFormats, 12 bytes each; cNodeHierarchy sets the arrays up with GXSetArray from them)
struct sVertexFormat {
  s32 mAttribute;
  s32 mSplitAttribute;
  u8 mPositionBytes;                       // bytes of an array element, this ...
  u8 mExtraBytes;                          // ... plus this
  u8 mSplit;                                // nonzero splits an element: the first array at its start, the second
  u8 mSplitRest;                            // this many bytes after it (both with the stride mSplit + mSplitRest)
};
extern const sVertexFormat kVertexFormats[];              // indexed by the part's format (0 .. 9)

struct sMeshVertices {
  void* mpArrays[10];                      // one per format
  s16 mBlendedCount;                       // vertices of two bones (first in the source)
  s16 mRigidCount;                         // vertices of one bone (after them)
  u8* mpSource;                             // the skinning source vertices
  s8 mFormat;                              // 1: 0x14 bytes per vertex, 2: 0x20
  u8 mFlags;                               // bit 0x4: the part is skinned
};

#endif
