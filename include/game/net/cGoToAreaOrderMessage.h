// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CGOTOAREAORDERMESSAGE_H
#define GAME_CGOTOAREAORDERMESSAGE_H

#include "game/net/cOrderMessage.h"
#include "game/sVector4.h"

class cGoToAreaOrderMessage : public cOrderMessage {
public:
    cGoToAreaOrderMessage();
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 pad_13[5];
  sVector4 mPos;
  u32 mScriptOption;                  // GoToArea's argument 5
  f32 mRadius;
  bool mbLinkable;                         // passed to cMoveToTargetOrder::setLinkable(bool)
  u8 mAreaFlag;
};

#endif
