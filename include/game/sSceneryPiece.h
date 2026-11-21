// One piece of a scenery cluster.
#ifndef GAME_SSCENERYPIECE_H
#define GAME_SSCENERYPIECE_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/cDistanceFade.h"

struct sContactNode;
class cAnimatedModel;

struct sSceneryPiece {
  sVector4 mSphere;         // centre relative to the cluster's position; w is the piece's size
  sVector4 mUp;            // (0, 1, 0, 1) when laid out
  sVector4 mAngles;        // y is the turn about the up axis (random, a multiple of 90 degrees or the cluster's own)
  cDistanceFade mDistanceFade;     // embedded: the array's element destructor destroys it
  u8 mColour[4];            // the draw colour of the piece
  u8 mType;                // the model: sSceneryClusterBase::Element / DeadElement index
  u8 mFlags;               // bit 0x08 set and bit 0x02 clear: the node is freed
  u8 pad_4E[2];
  sContactNode* mpNode;    // tileGridBlockBuildingsAndScenery reads its transform and contact info
  cAnimatedModel* mpModel;  // the piece's own model when the cluster has no merged one
};

#endif
