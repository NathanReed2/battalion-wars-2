// A behaviour that takes a unit to a spot behind an obstacle, out of sight of an object:
// brainReactToThreat (cCharacter) builds it with the spot coverFindSpotBehindObstacle found. It walks there and hides until its timer runs out,
// then faces the object until the object moves away (10 from where it was).
#ifndef GAME_CTAKECOVERORDER_H
#define GAME_CTAKECOVERORDER_H

#include "game/gtypes.h"
#include "game/sRadioId.h"
#include "game/sVector4.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

struct sVector4;

class cDamagedMessage;
class cMoveFailedMessage;

extern cMsgClassId gTakeCoverOrderMsgClassId;                    // handler list of this class (parent: gOrderMsgClassId)

class cTakeCoverOrder : public cOrder {
public:
    cTakeCoverOrder(cOrderUnit*, const sVector4*, cOrderUnit*, const cObjectId*);   // (owner, spot, the object kept out of sight of, the obstacle's id)
    virtual ~cTakeCoverOrder();
    virtual void* getClassId();
    virtual bool update(f32);                         // the update, the argument is the frame time
    virtual int getLinkGroup();
    virtual int getOrderType() const;
    virtual sActionData* getActionData() const;

    void resetAnimation();                          // animation state 0x1C / 0x1D back to 0x1B
    MSG_HANDLER(cTakeCoverOrder, cMoveFailedMessage, onMoveFailedMessage)
    MSG_HANDLER(cTakeCoverOrder, cDamagedMessage, onDamagedMessage)

  cOrderUnit* mpThreat;                  // the constructor's third argument: the object the unit keeps out of sight of
  u8 pad_54[4];
  sVector4 mThreatStartPosition;                     // its position when the order was made; update ends the order once it has moved 10 away from it
  sRadioId mObstacleId;                    // the id of the obstacle (the constructor's fourth argument); update ends when nothing is registered under it
  u8 pad_6C[4];
  sVector4 mOriginalGoal;                     // the owner's position (or the position its current action goes to) when the order was made
  u8 mbAtSpot;                           // 1 once the unit reached the spot
  u8 mbDamagedInCover;                           // set by the cDamagedMessage message after the spot was reached: the order ends
  u8 pad_82[6];
};

// the nearest obstacle the unit can hide behind (coverFindSpotBehindObstacle), its out-of-sight spot written to the third argument; 0 when there is none
extern "C" cReflect* coverFindSpotBehindObstacle(const cOrderUnit*, cOrderUnit*, sVector4*);   // (unit, the object to hide from, spot)

extern "C" {
bool sphereQueryFindCoverSpot(sVector4* sphere, void* user);
}

#endif
