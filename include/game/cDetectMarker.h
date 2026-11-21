// A marker the HUD draws over an object the player can pick (cDetectMarker): a sprite that grows in, rotating, and
// shrinks out again. One marker per entry of cDetectList; the marker with the highest priority is the current one.
// A cEntity with only a destructor, no reflection of its own.
#ifndef GAME_CDETECTMARKER_H
#define GAME_CDETECTMARKER_H

#include "game/cEntity.h"

class cDetectList;
class cFreelist;
class cSprite;

// The bits of cDetectMarker::sFlags
enum {
    TF_NONE = 0,
    TF_SELECTDOWN = 0x1,
    TF_FIREPRESSED = 0x2,
    TF_TOGGLE = 0x4,
    TF_INVISIBLE = 0x80
};

// The bits of cDetectMarker::mFlags
enum {
    MARKER_TARGET = 0x1,                                // the object was found this frame
    MARKER_DONE = 0x2,                                  // finished: update deletes it
    MARKER_MOVE = 0x4                                   // the sprite needs its position (cleared after setPosition2D)
};

class cDetectMarker : public cEntity {
public:
    cDetectMarker(const cDetectList* entry);             // inline: a marker for the entry, listed at the head
    virtual ~cDetectMarker();                            // defined in cObjective (vptr store, unlink, delete)

    static void shutdown();                             // deletes every marker and the entries
    static void update();                               // once per frame
    static cDetectMarker* findBest();                    // the marker with the highest priority
    static void setVisible(int visible);                // clears TF_INVISIBLE, or sets it for 0
    static void drawAll();                              // from the 2D pass
    static void destroy(cDetectMarker* marker);          // delete marker

    int updateOne();                                    // 0 when the marker is finished
    void setState(int state);
    void draw();
    void activate();                                    // makes this the current marker
    void deactivate();
    void setEntry(const cDetectList* entry);
    void stepSprite();                                  // inline

  cDetectMarker* mNext;
  cDetectMarker* mPrev;
  cSprite* mpSprite;                       // sActiveSprite or sIdleSprite, shared by every marker
  f32 mPriority;                           // what findBest compares
  s32 mTarget;                               // id of the object it marks
  u8 mState;                               // 1 appearing, 2 finished, 3 held, 4 current and shrinking in, 5 current, done shrinking, 6 idle
  u8 mFlags;                               // MARKER_
  u8 pad_2A[2];
  u32 mKind;
  u32 mFrame;                              // frames in the state
  f32 mRotationStep;                       // radians per frame
  f32 mScaleStep;                          // per frame
  f32 mAlphaStep;                          // per frame
  u8 mAlpha;
  u8 pad_41[3];
  u32 mDuration;                           // frames

    static u8 sFlags;                                   // TF_
    static cDetectMarker* sCurrent;
    static cFreelist* sPool;
    static cSprite* sActiveSprite;
    static cSprite* sIdleSprite;
    static cDetectMarker* sHead;
    static f32 sStartScale;
    static f32 sAppearTime;                             // (0.3, seconds)
    static f32 sAppearAngle;                            // (pi / 2)
    static f32 sShrinkTime;
    static f32 sShrinkStartScale;
    static f32 sShrinkAngle;                            // (pi / 2)
    static f32 sDistanceWeight;
    static f32 sWeightWeight;
    static f32 sFarDistance;
};

#endif
