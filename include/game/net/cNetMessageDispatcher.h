// Message registry of the KNET session (installed as the session's listener): sends registered game
// messages to a set of players, dispatches received ones to the handler table and re-sends the periodic ones.
// Allocated by cNetGame, table installed through setTable.
#ifndef GAME_CNETMESSAGEDISPATCHER_H
#define GAME_CNETMESSAGEDISPATCHER_H

#include "game/gtypes.h"
#include "game/net/cKNETSession.h"
#include "game/net/knet_lists.h"
#include "game/net/knet_mask.h"
#include "game/net/cNetMessage.h"   // the tag (0..46, getType) is written by the registry

// A message sent again every mInterval ms while enabled (list element of the registry).
class cNetTimer {
public:
  int mInterval;
  int mEnabled;            // cleared after each send
  u16 mMask;               // targets for mask kind 2
  int mMaskKind;           // 0 = all others, 1 = player 0, 2 = mMask
  int mSendKind;           // 1 = send1, 0 = send0
    virtual cNetMessage* getMessage() = 0;
  int mLast;               // time of the last send
};

// One entry of the receive table (0x14 bytes).
struct sNetHandler {
  int mKind;                                           // 0 = read an object, then call mpHandle; 1 = mpHandleStream
  int mTag;
  void* (*mpRead)(cBitStream* stream);
  void (*mpHandle)(int a, int b, void* object);
  void (*mpHandleStream)(int a, int b, cBitStream* stream);
};

class cNetMessageDispatcher : public cNetListener {
public:
  cKNETSession* mpSession;
  cNetListT<cNetTimer*> mTimers;
  const sNetHandler* mpHandlers;
  u32 mHandlerCount;
  u32 mLastBits;           // bits of the last message sent, as counted for the statistics
  u32 mLastPeers;          // number of remote targets of the last message

    cNetMessageDispatcher(cKNETSession* session);
    virtual void notify(int a, int b, cBitStream* stream, int d, int e, int f);
    virtual ~cNetMessageDispatcher();

    int send1(cNetMessage* msg, const u16* mask);                       // (session send mode 1)
    int send3(cNetMessage* msg, const u16* mask);                       // (session send mode 3)
    int send0(cNetMessage* msg, const u16* mask);                       // (session send mode 0)
    void dispatch(int a, int b, cBitStream* stream);
    void update(const int* time);
    void tick(const int* time);
    void setTable(const sNetHandler* table, u32 count);
    sNetMask getTargets(int kind);
};

#endif
