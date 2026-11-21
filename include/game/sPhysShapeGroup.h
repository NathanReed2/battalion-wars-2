// Container of eight slots and eight 0x60-byte entries.
#ifndef GAME_SPHYSSHAPEGROUP_H
#define GAME_SPHYSSHAPEGROUP_H

#include "game/gtypes.h"
#include "game/cShapePoseEntry.h"

class cEngineBody; class cWrapChild;

// Container of eight slots and eight 0x60-byte entries; three of them lie in the world object
struct sPhysShapeGroup {
    sPhysShapeGroup();
    ~sPhysShapeGroup();
    static void* operator new(u32 size);
    static void operator delete(void* object);

    void setCount(s32 count);
    void setEntry(int index, u8 flag, const sVector3* v, const f32* m, f32 value);
    void broadcast(const void* arg);
    void releaseAll();
    void enable();
    void disable();
    void forwardToBody(int);
    cEngineBody* getBody() const;

  cEngineBody* mpBody;
  cWrapChild* mpSlots[8];
  s32 pad_24;
  cShapePoseEntry mEntries[8];
  s32 mCount;
};

#endif
