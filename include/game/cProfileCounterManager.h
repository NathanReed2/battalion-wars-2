// Manager of the profiling counters: holds up to 255 counters, steps them every frame and resets them.
#ifndef GAME_CPROFILECOUNTERMANAGER_H
#define GAME_CPROFILECOUNTERMANAGER_H

#include "game/gtypes.h"

class cProfileCounter;

class cProfileCounterManager {
public:
    cProfileCounterManager() : mCount(0), mFrame(0), mMaxTotal(0.0f) {}
    ~cProfileCounterManager() {}

    static cProfileCounterManager& get() {
        static cProfileCounterManager sInstance;
        return sInstance;
    }

    void resetAll();
    void update();
    void add(cProfileCounter* counter);
    void empty();
    void remove(cProfileCounter* counter);
    void report(char* buffer, int size);

  cProfileCounter* mCounters[256];
  int mCount;
  u32 mFrame;
  float mMaxTotal;                        // highest sum of the counters' running-second times
  float mTotal;                           // sum of their average times
};

#endif
