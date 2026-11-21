// Profiling counter: counts events and the time they took, per frame and per
// second, and registers itself with the manager cProfileCounterManager. The report line is "%20s %4d, %4d, %8.2f, %8.2f".
#ifndef GAME_CPROFILECOUNTER_H
#define GAME_CPROFILECOUNTER_H

#include "game/gtypes.h"

class cProfileCounter {
public:
    cProfileCounter(const char* name);
    ~cProfileCounter();
    void reset();
    void update();                              // once per frame
    void report(char* buffer, int size);
    u32 getPeriodCount() const;
    u32 getMaxPeriodCount() const;
    float getPeriodTime() const;
    float getAverageTime() const;
    float getMaxTime() const;
    void addTime(float time) { mTime += time; }

  char mName[0x80];
  u32 mCount;                      // events this frame
  float mAverage;                  // moving average of mCount
  u32 mRecentMax;                  // highest mCount lately
  u32 mMax;                        // highest mCount ever
  s32 mRecentFrame;                // frame of mRecentMax
  float mTime;                     // time spent this frame
  u32 mPeriodCount;                // events in the running second
  u32 mLastPeriodCount;            // events in the last full second
    float mAveragePeriodCount;
    u32 mMaxPeriodCount;
    u32 mPeriodStart;                // milliseconds
    float mPeriodTime;               // time in the running second
    float mLastPeriodTime;
    float mAverageTime;
    float mMaxTime;
};

#endif
