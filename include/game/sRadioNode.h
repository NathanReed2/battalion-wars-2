// A radio message waiting to be spoken, or a recent one that keeps its kind from repeating: nodes of two pools
// (8 and 64) linked into the message lists, and the defaults new nodes are copied from.
#ifndef GAME_SRADIONODE_H
#define GAME_SRADIONODE_H

#include "game/sRadioId.h"

class cSample;
struct sRadioKind;

struct sRadioNode {
  sRadioId mSpeaker;           // the unit that speaks (the default node: no object)
  s32 mKind;                   // index of the kind (-1 in the default node)
  const sRadioKind* mpKind;
  cSample* mpSample;           // 0 in a recent-line node
  f32 mTime;                   // game time at which the node expires
  sRadioNode* mpPrev;
  sRadioNode* mpNext;
};

#endif
