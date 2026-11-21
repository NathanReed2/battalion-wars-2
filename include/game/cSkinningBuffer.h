// The ring buffer the skinned vertices of animated meshes are written to. A mesh takes a piece
// (allocate), skinning fills it, and the piece's draw-sync token (GXSetDrawSync) says when the GPU has read it, which is
// when its space comes free again.
#ifndef GAME_CSKINNINGBUFFER_H
#define GAME_CSKINNINGBUFFER_H

#include "game/gtypes.h"
#include "game/cSkinningAllocation.h"
#include "game/skinning_calls.h"
#include "game/fxString.h"

struct sMeshVertices;

// Head of a singly linked list through the first word of its nodes.
struct sAllocationList {
    ~sAllocationList() { clear(); }
    void clear() { slistUnlinkAll(this, 0); }

  cSkinningAllocation* mpHead;
};

class cSkinningBuffer {
public:
    cSkinningBuffer();
    ~cSkinningBuffer();
    void init(void* memory, u32 size, u32 count);       // clears the memory, makes the pool of count pieces
    void create(u32 size, u32 count);                   // init on memory from the heap
    void shutdown();
    u32 freeBytes();
    void* allocate(u32 bytes);                          // bytes rounded up to 32; 0 when larger than the buffer
    void finish(void* data);                            // queues the open piece behind a draw-sync token
    void release(cSkinningAllocation* allocation);
    int reclaim(int needed);                            // releases the head pieces the GPU has passed
                                                        //   (needed < 0: stops at the first it has not passed), else
                                                        //   waits for pieces until needed bytes are free
    void waitAll();

  u8* mpMemory;
  u32 mSize;
  s32 mWritePos;                           // where the next piece starts
  s32 mReadPos;                            // end of the piece released last
  cSkinningAllocation* mpOpen;             // the piece being filled
  sAllocationList mAllocations;            // the finished pieces, oldest first
};

void skinMesh(sMeshVertices* mesh);
void skinMeshDone();
void skinningInit(u32 size, u32 count);  // (cSkinningBuffer): the skinning buffer

#endif
