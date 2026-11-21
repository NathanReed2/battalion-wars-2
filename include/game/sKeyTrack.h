#ifndef GAME_SKEYTRACK_H
#define GAME_SKEYTRACK_H

// The quantised key tracks of the animation data and the key sets copied from them (cAnimationStretchBlend; the
// joint and pose code reads the tracks too).
#include "types.h"
#include "game/sHeapArena.h"

// ---- quantised key tracks of the animation data ----

// A key track: the keys are packed words (11 + 11 + 10 bits) that are scaled and offset into floats.
// A rotation key: four sign-and-magnitude shorts (keyTrackUnpackRotationKey).
struct sRotKey {
    s16 v[4];
};

// The track of one animated node (0x40 bytes, a list of them in cAnimationData).
struct sKeyTrack {
  char mName[16];                  // tagFindIdByName turns it into the tag id
  u32 mCount;                      // position keys
  u32 mRotCount;                   // rotation keys
  u32* mpKeys;
  sRotKey* mpRotKeys;
  f32 mScale[3];
  f32 mOffset[3];
  u32 mFlags;                      // bit 0: mirrored
  u32 mRateAndTag;                 // high half: keys per second (30 when 0), low half: the tag id
};

// The key times of a track: a table of (time, value) pairs. keySetCreateFromData makes one
// from a clip's data, 12 bytes from the engine heap.
class sKeyTimes {
public:
    sKeyTimes();
    static void* operator new(unsigned long size) {
        return heapAlloc(size, 1, 10);
    }

  f32 mPeriod;                          // the time wraps at it
  u32 mCount;
  f32* mpKeys;
};

#endif
