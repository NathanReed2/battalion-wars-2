// What the segment walk fills: the nearest node the segment crosses (cUnit builds one, with
// the segment in the first word and the rest zero, and walks a shape's contact tree with it).
#ifndef GAME_SSEGMENTQUERY_H
#define GAME_SSEGMENTQUERY_H

#include "game/sSegment.h"

struct sContactNode;

struct sSegmentQuery {
  const sSegment* mpSegment;
  u32 mHitCount;
  sContactNode* mpNode;       // nearest node hit so far, 0 for none
  sContactNode* mpParent;     // the node it hangs under
  sVector4 mPoint;            // the hit, in world space
};

#endif
