// Base of the edit-hint list a property definition writes after its attributes:
// a list node with a write function that does nothing here.
#ifndef GAME_CEDITHINTLIST_H
#define GAME_CEDITHINTLIST_H

#include "game/scratchArena.h"

class cWriter;

class cEditHintList {
public:
    cEditHintList();
    cEditHintList(const cEditHintList&) : mpNext(0) {}     // the link is not copied
    virtual ~cEditHintList();
    virtual cEditHintList* clone() const;
    virtual void write(cWriter*);
    static void* operator new(unsigned long size) { return allocScratch(size); }
    static void operator delete(void*) {}

  cEditHintList* mpNext;
};

#endif
