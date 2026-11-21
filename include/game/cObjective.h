#ifndef GAME_COBJECTIVE_H
#define GAME_COBJECTIVE_H

#include "game/cGlobalScriptEntity.h"
#include "game/sU8Color.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;

class cObjective : public cGlobalScriptEntity {
public:
    REFLECT_DECLARE(cObjective)
    cObjective();
    virtual ~cObjective();
    virtual void onLevelLoaded();                  // an objective nobody owns belongs to player 1 offline

    static cReflect* create(const cObjectCreateArgs*);
    static cTypeList sBaseTypes;

  s32 mText;                        // its text
  sU8Color mColour;                 // SetObjectiveData 3
  u8 mFlags;                       // bit 1: GetState is 1
  u8 mPlayers;                     // a bit per player
  u8 pad_3A[2];
  cObjective* mNext;               // the level's list (cLevelSettings::mTopObjective)
};

extern "C" {
bool objectiveHasPlayer(cObjective*, int);  // (objective, player): whether the objective is the player's
bool objectiveHasPlayerBit(cObjective*, int);  // (objective, player index): bit n of mPlayers is set
void objectiveAddPlayer(cObjective*, int);
void objectiveRemovePlayer(cObjective*, int);
cObjective* objectiveCursorBegin(int);
cObjective* objectiveCursorNext(int);
int objectiveMapPlayerToFlag(cObjective*, int);
void objectiveSetVisible(cObjective*, bool); // SetObjectiveData 1
void objectiveSetComplete(cObjective*, bool); // SetObjectiveData 2
}

#endif
