#ifndef GAME_CTYPELINK_H
#define GAME_CTYPELINK_H

#include "game/cFxString.h"
#include "game/scratchArena.h"

// Name of a class' base class, kept as a chain of links.
class cTypeLink {
public:
    cTypeLink(const cFxString&);                       // used by clone
    cTypeLink(const char* name);                            // 0 gives the empty name
#ifndef CDAMAGEABLEBASE_LATE_COPIES
    ~cTypeLink() {}
#else
    inline ~cTypeLink();
#endif
    cTypeLink& operator|(const cTypeLink&);            // links next at the end of the chain, returns this
    virtual cTypeLink* clone() const;
    static void* operator new(unsigned long size) { return allocScratch(size); }
    static void operator delete(void*);                     // empty

  cTypeLink* mpNext;
  cFxString mName;
};

#endif
