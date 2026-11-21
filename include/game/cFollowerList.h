// The list of orders behind a unit's order link (cFollowLink.h).
#ifndef GAME_CFOLLOWERLIST_H
#define GAME_CFOLLOWERLIST_H

#include "game/cPoolItem.h"
#include "game/cFixedPoolListBase.h"
#include "game/cFollowLink.h"
#include "game/sVectorXZ.h"
#include "game/fxString.h"

class sTargetNode;                                           // cMovementController.h: a node of list A

// The header of list A: the first and last node (the list object itself stands for the end).
struct sNodeLinks {
    sTargetNode* mpNext;
    sTargetNode* mpPrev;
};

// A list header owned by an object: it empties itself when the object goes.
// Their destructors are two inline ones: the derived empties the list, the base clears the header.
struct sNodeListHeader : public sNodeLinks {
    sNodeListHeader() {
        mpNext = 0;
        mpPrev = 0;
    }
    ~sNodeListHeader() {
        mpNext = 0;
        mpPrev = 0;
    }
};
struct sNodeList : public sNodeListHeader {
    ~sNodeList() { circularListUnlinkAll(this, 4); }
};
struct sOrderListHeader : public sOrderLinks {
    sOrderListHeader() {
        mpNext = 0;
        mpPrev = 0;
    }
    ~sOrderListHeader() {
        mpNext = 0;
        mpPrev = 0;
    }
};
struct sOrderList : public sOrderListHeader {
    ~sOrderList() { circularListUnlinkAll(this, 4); }
};

// The list of orders that follow a unit's order: two intrusive lists, A and B, and a flag
// that the changes of B set.
class cFollowerList : public cPoolItem {
public:
    cFollowerList(cFollowLink* owner);
    virtual ~cFollowerList();
    static void operator delete(void* element) {             // the pool the node in front of the element belongs to takes it back
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

    void insertSorted(cFollowLink* order);                  // into B, in front of the first node of a higher priority
    void remove(cFollowLink* order);                        // out of B
    void deleteFrom(sTargetNode* first);                      // deletes the nodes of A from first (0: from the start)
    sTargetNode* getAt(int index);                            // node number index of A, 0 when there is none
    f32 clampDistance(const sVectorXZ* to, sVectorXZ* from, sVectorXZ* direction, f32 maxDistance);
    void placeNode(sTargetNode* node, const sVectorXZ* to, const sVectorXZ* direction, f32 maxDistance, f32 time);
    void updateNodes();
    f32 getNodeSpacing(sTargetNode* ahead, sTargetNode* node);
    cFollowLink* findNearestFollower();

    cFollowLink* getFirstB() {
        sOrderList* list = &mListB;
        cFollowLink* node = list->mpNext;
        return &node->mLinks == list ? 0 : node;
    }
    sTargetNode* getFirstA();                                // inline, defined in cFollowLink.cpp (sTargetNode is not visible here)
    sTargetNode* getNextA(sTargetNode* node);                // inline, defined in cFollowLink.cpp
    sTargetNode* getPrevA(sTargetNode* node);                // inline, defined in cFollowLink.cpp
    sTargetNode* getLastA();                                 // inline, defined in cFollowLink.cpp
    cFollowLink* getNextB(cFollowLink* node);              // inline, defined in cFollowLink.cpp
    // the first word read untyped
    bool isEmptyB() {
        void** list = (void**)&mListB;
        return *list == (u8*)list - 4;
    }

  sNodeList mListA;
  sOrderList mListB;
  int mMaxGradient;
  int mMinWaterDepth;
  int mMaxWaterDepth;
  f32 mSpacing;
  bool mAnySurfaceVehicle;                      // of the followers
  bool mAnyCharacter;
  bool mAnyWaterVehicle;
  f32 mGroupSpeed;
  sVectorXZ mOffset;                            // the first waypoint's offset from the leader
  cFollowLink* mpOwner;
  u8 mChanged;
};

// The priority of a group type (a table of 26 entries), 0 where the table has none.
int getOrderPriority(int groupType);

#endif
