// A helper of a unit that poses its joints. The unit's
// constructor hands it the unit, a word of the unit and the global object.
#ifndef GAME_CAIRVEHICLERIG_H
#define GAME_CAIRVEHICLERIG_H

#include "game/cUnitRig.h"

class cUnit;
struct cModelNode;

class cAirVehicleRig : public cUnitRig {
public:
    cAirVehicleRig();
    ~cAirVehicleRig();                            // (not virtual)
    virtual void animateJoints();                       // works while the unit is alive and says so
    virtual void initRig(cUnit* unit, void* b, void* c);
    void clear();

  u8 mRotorNodeCount;                       // how many nodes of mpRotorNodesA / mpRotorNodesB are used
  u8 pad_09[3];
  cModelNode* mpRotorNodesA[8];           // interleaved with mpRotorNodesB: zeroes both; gives them the same rotation
  cModelNode* mpRotorNodesB[8];
  f32 mBladeAngle;
  f32 mBladeSpeed;
  void* mpRigSetup;                    // the constructor's third argument
  cModelNode* mpPoseNodes[7];         // [0] [1] about x by the input, [2] [3] about x by the unit, [4] [5] about y by the input, [6] about x by the input
  void* mpVehicleBase;                    // the constructor's second argument
};

extern "C" {
void modelInstanceQueueAnimation();  // slot 7 of the base (cAirVehicleRig), empty
void airRigFollowControllerState(cAirVehicleRig* helper);
}

#endif
