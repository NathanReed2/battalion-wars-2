// KNET session (the "KNET game" of cNetGame): owns the object pool, the connection manager and a third
// component, and talks to the Wii glue (cKNETWiiSession) through virtuals.
#ifndef GAME_CKNETSESSION_H
#define GAME_CKNETSESSION_H

#include "game/gtypes.h"
#include "game/net/cNetAddress.h"
#include "game/net/cNetPool.h"
#include "game/net/cBitStream.h"

struct sNetServerEntry;

void getTimeMs(int* out);

// The session's listener (one virtual).
class cNetListener {
public:
    virtual void notify(int a, int b, cBitStream* c, int d, int e, int f);
};

// Three virtual notifications of the connection manager (implemented by cNetGame).
class cNetEvents {
public:
    virtual void onPeerJoin(int index) = 0;
    virtual void onPeerLeave(int index) = 0;    // cNetGame's handler uses the index
    virtual void onClosed() = 0;
};

// 19 bytes of host data copied as a unit (byte-wise struct copy).
struct sNetHostExtra {
    u8 mFlags[3];
    u8 mName[16];           // empty (first byte 0) when no extra is given
};

class cNetConnectionManager;
class cNetTransport;
class cNetPingTracker;

// The host entry the session is started from (name, address, second name).
struct sNetHostInfo {
  const char* mpName2;
  u8 m4;
  cNetAddress mAddress;
  const char* mpName;
  u8 m18;
  u8 m19;
  u8 m1A;
};

// A joining peer's lobby record (address, name, flags).
struct sNetJoinInfo {
  u8 pad_00[4];
  cNetAddress mAddress;
  char mName[0x18];
  u8 pad_28;
  u8 m29;
  u8 m2A;
  u8 m2B;
};

class cKNETSession {
public:
    cKNETSession(cNetAllocator* allocator);
    void forward1(int a, int b, cBitStream* c, int d);
    void forward0(int a, int b, cBitStream* c, int d);
    int getDefaultId();
    void shutdownAndReset();
    void setStatus(int status, int arg);
    int sendMode2(const u16* target, cBitStream* stream, int bits);
    int sendMode1(const u16* target, cBitStream* stream, int bits);
    int sendMode3(const u16* target, cBitStream* stream, int bits);
    int sendMode0(const u16* target, cBitStream* stream, int bits);
    void onLeave();
    int dispatch(int a, int sender, cBitStream* stream, int length);
    void stopAndDestroy();
    virtual ~cKNETSession();
    virtual void reset(int mode);
    virtual void shutdown();
    virtual void update(const int* time);
    virtual int getErrorCode() = 0;
    virtual void getLocalAddress(cNetAddress* out) = 0;
    virtual int pollJoinerConnection(int index) = 0;
    virtual int pollHostConnection(int index) = 0;
    // a message type the session does not handle (9 / 10), forwarded with handleMessage's arguments
    virtual int handleExtraMessage(u32 type, int arg, int sender, cBitStream* stream, int length) = 0;
    virtual int logSentPacket(const void* data, int length) = 0;
    virtual int logReceivedPacket(int peer, const void* data, int length) = 0;
    virtual int checkPeerPacket(int peer, int value) = 0;
    virtual void setPeerState(int index, int value) = 0;
    virtual void onPeerRemoved(int index) = 0;
    virtual void setPeerData(int index, const void* data, int size) = 0;
    virtual void getPeerData(int index, void* data, int size) = 0;
    virtual int usesSignature() = 0;
    virtual int isPacketLogged(int peer) = 0;
    virtual int send(int peer, const void* data, int length, int total) = 0;   // the transport forwards it to the platform
    virtual int acceptPeer(int index, const char* name) = 0;
    virtual void disconnectPeers(const u16* mask) = 0;
    virtual int isOpen() = 0;
    virtual void refreshOpenState(int unused) = 0;                                        // the transport's update passes 0
    virtual void setTrackOpenState(int value) = 0;                                         // the session passes 1 (cNetGame ctor)
    virtual void begin(const sNetHostInfo* info);
    virtual void stop();
    virtual void join(const sNetHostInfo* info, const sNetJoinInfo* peer);
    virtual void setFlags(u8 a, u8 b);
    virtual void connectPeer(int index);
    virtual int sendDebugText(const char* text) = 0;                                   // the session passes a text
    virtual bool isHost() const;
    virtual void setInfo(const sNetHostInfo* info, const sNetHostExtra* extra);
    virtual int isConnectionLost();                                                       // returns 0
    virtual int isShutdownComplete();
    virtual sNetServerEntry* getServerList(u32*);                                      // returns 0; the server list and its count
    virtual void onShutdown();
    virtual void notifyChanges(int a, int b);
    virtual void onPeerNamed(int index, const char* name);

  cNetAllocator* mpAllocator;
  int mState;                  // 2: all peers present
  int mPrevState;
  int m10;
  int mStatus;
  int mStatusArg;
  int m1C;
  char mName[0x18];
  cNetAddress mAddress;
  int m44;
  u8 m48;
  u8 m49;
  u8 m4A;
  u8 m4B;
  sNetHostExtra m4C;
  int m60;
  char mName2[0x18];
  cNetAddress mAddress2;
  cNetListener* mp88;          // the message registry cNetMessageDispatcher (cNetGame stores it)
  cNetEvents* mp8C;            // the session cNetGame stores itself here
  cNetTransport* mpObjects;
  cNetConnectionManager* mpConnections;
  cNetPingTracker* mpPackets;
  int m9C;
    int mA0;
    int mA4;
    int mA8;
    int mAC;
    int mNotClosed;              // 1 while the platform has not closed

};

#endif
