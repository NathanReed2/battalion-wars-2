// The fixed pool list of each ADPCM stream element type; the constructors are inline in the voices' constructors.
#ifndef GAME_CSTREAMPOOLLIST_H
#define GAME_CSTREAMPOOLLIST_H

#include "game/cFixedPoolList.h"

extern "C" void poolNodeClear(sPoolNode* node);

#define STREAM_POOL_LIST(LIST, ITEM)                                                                               \
    class LIST : public cFixedPoolList<ITEM> {                                                                     \
    public:                                                                                                        \
        LIST() {                                                                                                   \
            mRing.mpBegin = 0;                                                                                     \
            mRing.mpEnd = 0;                                                                                       \
            poolNodeClear(&mRing.mUsed);                                                                           \
            poolNodeClear(&mRing.mFree);                                                                           \
            mpNodes = 0;                                                                                           \
            mTotal = 0;                                                                                            \
            mCount = 0;                                                                                            \
        }                                                                                                          \
        virtual ~LIST();                                                                                           \
        virtual void deleteAll();                                                                                  \
        virtual u32 getElementSize();                                                                              \
    };

#endif
