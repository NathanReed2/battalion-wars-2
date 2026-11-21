// Pool-backed doubly linked list of the KNET code and its typed wrappers.
// The list itself is cNodeList. Nodes are {prev, next, data...}; element pointers point at the node's
// data.
#ifndef GAME_NET_KNET_LISTS_H
#define GAME_NET_KNET_LISTS_H

#include "game/gtypes.h"
#include "game/net/cNodeList.h"

// List of T. The element destructors run when the list is destroyed.
template <class T>
class cNetList {
public:
    cNetList(cNetPool* pool) : mList(pool) {}
    ~cNetList();

    T* first() { return (T*)mList.first(); }
    T* next() { return (T*)mList.next(); }
    T* last() { return (T*)mList.last(); }
    T* current() { return mList.mCursor ? (T*)((u8*)mList.mCursor + 8) : 0; }

    // Destroys the element under the cursor and frees its node; returns the next element.
    T* eraseCurrent();

    // Copies the value into a new node at the end.
    bool append(const T& value) {
        void* place = mList.append(sizeof(T));
        if (place) {
            new (place) T(value);
            return true;
        }
        return false;
    }

  cNodeList mList;     // a member: the destructors pass -1 to ~cNodeList
};

template <class T>
inline cNetList<T>::~cNetList() {
    for (mList.first(); mList.hasCursor(); mList.next()) {
        current()->~T();
    }
    mList.clear();
    mList.freeNodes();
}

template <class T>
inline T* cNetList<T>::eraseCurrent() {
    current()->~T();
    return (T*)mList.removeCursor();
}

// List whose iteration members are instantiated per element type (own copies, unlike cNetList's shared base ones).
template <class T>
class cNetListT {
public:
    cNetListT(cNetPool* pool) : mList(pool) {}
    ~cNetListT();

    T* first();
    T* next();
    T* current();

  cNodeList mList;
};

template <class T>
inline T* cNetListT<T>::first() {
    mList.mCursor = mList.mHead;
    return mList.mCursor ? (T*)((u8*)mList.mCursor + 8) : 0;
}

template <class T>
inline T* cNetListT<T>::next() {
    if (mList.mCursor) {
        mList.mCursor = mList.mCursor->next;
        if (mList.mCursor) {
            return (T*)((u8*)mList.mCursor + 8);
        }
        return 0;
    }
    return 0;
}

template <class T>
inline T* cNetListT<T>::current() {
    if (mList.mCursor) {
        return (T*)((u8*)mList.mCursor + 8);
    }
    return 0;
}

template <class T>
inline cNetListT<T>::~cNetListT() {
    for (first(); mList.hasCursor(); next()) {
    }
    mList.clear();
    mList.freeNodes();
}

#endif
