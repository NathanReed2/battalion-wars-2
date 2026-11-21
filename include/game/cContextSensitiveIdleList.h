// Reflected class.
// The idle behaviours of a character type, up to 64 (mContextIdle).
#ifndef GAME_CCONTEXTSENSITIVEIDLELIST_H
#define GAME_CCONTEXTSENSITIVEIDLELIST_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cContextSensitiveIdle;
struct sIdleContext;

class cContextSensitiveIdleList : public cEntity {
public:
    REFLECT_DECLARE(cContextSensitiveIdleList)
    static cTypeList sBaseTypes;

    cContextSensitiveIdleList();
    virtual ~cContextSensitiveIdleList();
    virtual void onLevelLoaded();                                          // packs the non-empty entries to the front
    virtual cContextSensitiveIdle* getIdle(u32 index);
    void apply(int arg1, int arg2);
    int collect(const sIdleContext* context, cContextSensitiveIdle** idles, u32* indices, u32* count, u32 maxCount, f32 idleTime);

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  u32 mCount;
  u32 mFirstIndex;
  cContextSensitiveIdle* mContextIdle[64];
};

#endif
