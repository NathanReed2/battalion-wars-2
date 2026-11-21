// The soldier animation controller of a troop.
#ifndef GAME_CTROOPANIMATIONCONTROLLER_H
#define GAME_CTROOPANIMATIONCONTROLLER_H

#include "game/cTroopAnimationStateMachine.h"

struct sAnimPose;

class cTroopAnimationController : public cTroopAnimationStateMachine {
public:
    cTroopAnimationController();
    ~cTroopAnimationController() {}
    virtual void setup(cUnit* owner, cTroopAnimationSet* animationSet, cAnimatedModel* model);
    virtual int hasBlendClips(int);
    virtual int getClipKind(int id);
    virtual void applyTurnPose(f32 angle);
    virtual void applyHeadingPose(f32 angle);
    virtual void updateHeadingPose();
    virtual void findTransitions(u32 id, int* first, int* count);
    virtual void applyAimTurn(f32, f32, f32 dt);

  u8 pad_43C[4];
};

extern "C" {
void animPoseTurnItemY(sAnimPose* pose, u32 node, f32 angle);
}

#endif
