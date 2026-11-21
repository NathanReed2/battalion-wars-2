// A small object of the renderer's device layer: one word, a lock / unlock pair on
// the draw-buffer state in tequilaDrawState and setters; allocated from the engine heap.
#ifndef GAME_CTEQUILAVERTEXBUFFER_H
#define GAME_CTEQUILAVERTEXBUFFER_H

#include "game/gtypes.h"

#include "game/tequilaAlloc.h"

class cTequilaVertexBuffer : public sTequilaAllocated {
public:
    cTequilaVertexBuffer();
    virtual ~cTequilaVertexBuffer();
    virtual void* lock();                                   // returns the draw buffer, sets the lock flag
    virtual void unlock();
    virtual void setDrawCount(int);
    virtual void applyDrawCount(int);                     // calls setDrawCount through the vtable
    virtual void drawBuffer();
    virtual int canDraw();
    static void operator delete(void* p) { tequilaFree(p); }

  int mDrawCount;
};

#endif
