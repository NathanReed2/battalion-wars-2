// KNET connection messages: each type has a payload, a validate function (is this message allowed from this player
// to this mask), a send function (writes the 16-bit type tag and the payload into a stream and queues it as mode 2)
// and a read function (parses a received stream). The type number is the tag written first.
#ifndef GAME_NET_KNET_MSGS_H
#define GAME_NET_KNET_MSGS_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetConnectionManager.h"

class cKNETSession;

struct sNetMsg5 {
  u8 mIndex;
  u8 mRaw[12];             // peer data copied by the session
  sNetPeer mPeer;
};

struct sNetMsg7 {
  u8 mIndex;
  char mName[0x19];
  cNetAddress mAddress;
};

struct sNetMsg8 {
  int mFirst;
  int mSecond;
};

struct sNetMsg11 {
  u8 mIndex;
  char mName[0x18];
};

struct sNetMsg14 {
  u8 mIndex;
  int mFlag;
};

struct sNetMsgEmpty {
    u8 pad;
};

bool readMsg1(u8* msg, cBitStream* s, int length);
bool validateMsg1(const u8* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg15(sNetMsgEmpty* msg, cBitStream* s, int length);
bool validateMsg15(sNetMsgEmpty* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg2(sNetPeer* msg, cBitStream* s, int length);
bool validateMsg2(const sNetPeer* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg14(sNetMsg14* msg, cBitStream* s, int length);
bool readMsg3(sNetPeerSet* msg, cBitStream* s, int length);
bool validateMsg3(const sNetPeerSet* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg4(char* msg, cBitStream* s, int length);
bool validateMsg4(const char* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg5(sNetMsg5* msg, cBitStream* s, int length);
bool validateMsg5(const sNetMsg5* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg6(u8* msg, cBitStream* s, int length);
bool validateMsg6(const u8* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg7(sNetMsg7* msg, cBitStream* s, int length);
bool validateMsg7(const sNetMsg7* msg, cKNETSession* session, u32 me, const u16* mask);
bool readMsg8(sNetMsg8* msg, cBitStream* s, u32 length);
bool readMsg11(sNetMsg11* msg, cBitStream* s, int length);
bool readMsg12(char* msg, cBitStream* s, int length);
bool readMsg13(sNetMsgEmpty* msg, cBitStream* s, int length);
bool validateMsg13(sNetMsgEmpty* msg, cKNETSession* session, u32 me, const u16* mask);

bool sendMsg1(const u8* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg15(sNetMsgEmpty* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg2(const sNetPeer* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg3(const sNetPeerSet* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg4(const char* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg5(const sNetMsg5* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg6(const u8* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg7(const sNetMsg7* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg8(const sNetMsg8* msg, cKNETSession* session, const u16* mask, int* out);
bool sendMsg13(sNetMsgEmpty* msg, cKNETSession* session, const u16* mask, int* out);

#endif
