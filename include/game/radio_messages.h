// The radio messages (radioMessages): units speak lines ('RMSG' sounds) when something happens to them; a marker sprite
// is drawn over the speaker.
#ifndef GAME_RADIO_MESSAGES_H
#define GAME_RADIO_MESSAGES_H

#include "game/gtypes.h"
#include "game/sRadioId.h"

struct sRadioNode;
struct sRadioKind;
class cSample;

extern "C" {
bool radioQueueRandomLine(s8, s32, sRadioId);
int radioSpeakQueuedLine(sRadioNode*);
void radioReset();
void radioUpdate();
bool radioQueueLine(sRadioId, s32, sRadioKind*, cSample*);
void radioReleaseQueuedNode(sRadioNode*);
sRadioNode* radioFindQueuedNodeOfSpeaker(sRadioId);
void radioRememberSpokenLine(sRadioNode*);
void radioForgetSpokenLine(sRadioNode*);
bool radioIsKindBlocked(sRadioId, s32, u16);
void radioDrawMarker();
}

#endif
