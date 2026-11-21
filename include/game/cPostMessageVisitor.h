// The visitor of DeclareVictory, VictoryDance and DefeatLament: posts a message to each
// object (to each character only, when mCharactersOnly is set).
#ifndef GAME_CPOSTMESSAGEVISITOR_H
#define GAME_CPOSTMESSAGEVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/cReflect.h"

class cMissionEndMessage;

class cPostMessageVisitor : public cPoolVisitor {
public:
    cPostMessageVisitor(cMissionEndMessage* message, bool charactersOnly) : mpMessage(message), mCharactersOnly(charactersOnly) {}
    virtual void visit(void* part);

  cMissionEndMessage* mpMessage;
  bool mCharactersOnly;
};

#endif
