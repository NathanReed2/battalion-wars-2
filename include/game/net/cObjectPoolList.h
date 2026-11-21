// The three object lists of the pool list registry (same layout)
#ifndef GAME_COBJECTPOOLLIST_H
#define GAME_COBJECTPOOLLIST_H

#include "game/gtypes.h"

class cPoolVisitor;

// What the lists hold: a reflected object with a link header in front.
class cListedObject {
public:
    virtual void destroy();
    virtual void accept(cPoolVisitor*);
    virtual void touch();
    virtual u32 sortKey();

  // cListLink: next and previous in front of the object
};

struct cListLink {
    cListLink* mNext;
    cListLink* mPrev;
    u8 pad_08[8];
    cListedObject* object() { return (cListedObject*)(this + 1); }
};

inline cListLink* linkOf(cListedObject* object) {
    return (cListLink*)object - 1;
}

class cObjectPoolList {
public:
    virtual void* alloc(int);                 // passes the size
    virtual void free();
    virtual void forEach();
    virtual int count();
    virtual void getFree();
    virtual void deleteAll();
    virtual void getElementSize();
    virtual void add(cListedObject* object);
    virtual void remove(cListedObject* object);

  cListedObject* mpFirst;
  cListedObject* mpEnd;
  u8 pad_0C[0x24];
  u32 mStamp;                    // changes with the list
  u8 pad_34[0x8];

    bool isEmpty() const { return mpFirst == mpEnd; }
};

extern cObjectPoolList gUnitPoolList;
extern cObjectPoolList gUpdateHandlePoolList;
extern cObjectPoolList gWorldObjectPoolList;

// A walk over the object list as an iterator object returned by value from a getter.
struct cListedObjectIterator {
    cListedObject* mpObject;
    cListedObjectIterator(cListedObject* object) : mpObject(object) {}
    cListedObject* operator*() const { return mpObject; }
    cListedObjectIterator& operator++() {
        mpObject = (cListedObject*)(linkOf(mpObject)->mNext + 1);
        return *this;
    }
};

inline cListedObjectIterator listedObjectsBegin() { return cListedObjectIterator(gUnitPoolList.mpFirst); }

// every object of the list is handed to the visitor.
inline void visitListedObjects(cPoolVisitor* visitor) {
    cListedObject* it = *listedObjectsBegin();
    cListedObject* end = gUnitPoolList.mpEnd;
    if (!gUnitPoolList.isEmpty()) {
        do {
            cListedObject* cur = it;
            it = (cListedObject*)(linkOf(cur)->mNext + 1);
            cur->accept(visitor);
        } while (it != end);
    }
}

#endif
