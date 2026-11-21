// KNET transport for the Wii: the hooks forward to the
// platform object gNetPlatform.
#ifndef GAME_CKNETWIISESSION_H
#define GAME_CKNETWIISESSION_H

#include "game/net/cKNETSession.h"
#include "game/net/cNetAddress.h"

class cKNETWiiSession : public cKNETSession {
public:
    cKNETWiiSession(cNetAllocator* heap);                                  // the session passes its heap
    virtual ~cKNETWiiSession();
    virtual void reset(int mode);
    virtual void shutdown();
    virtual void update(const int* time);
    virtual int getErrorCode();
    virtual void getLocalAddress(cNetAddress* out);
    virtual int pollJoinerConnection(int index);
    virtual int pollHostConnection(int index);
    virtual int handleExtraMessage(u32 type, int arg, int sender, cBitStream* stream, int length);
    virtual int logSentPacket(const void* data, int length);
    virtual int logReceivedPacket(int peer, const void* data, int length);
    virtual int checkPeerPacket(int peer, int value);
    virtual void setPeerState(int index, int value);
    virtual void onPeerRemoved(int index);
    virtual void setPeerData(int index, const void* data, int size);
    virtual void getPeerData(int index, void* data, int size);
    virtual int usesSignature();
    virtual int isPacketLogged(int peer);
    virtual int send(int peer, const void* data, int length, int total);
    virtual int acceptPeer(int index, const char* name);
    virtual void disconnectPeers(const u16* mask);
    virtual int isOpen();
    virtual void refreshOpenState(int unused);
    virtual void setTrackOpenState(int value);                                     // (defined in cNetGame)
    virtual void begin(const sNetHostInfo* info);
    virtual void join(const sNetHostInfo* info, const sNetJoinInfo* peer);
    virtual void connectPeer(int index);
    virtual int sendDebugText(const char* text);
    virtual void setInfo(const sNetHostInfo* info, const sNetHostExtra* extra);
    virtual int isConnectionLost();
    virtual int isShutdownComplete();
    virtual sNetServerEntry* getServerList(u32*);                              // none
    virtual void onShutdown();
    virtual void notifyChanges(int a, int b);
    virtual void onPeerNamed(int index, const char* name);

    u8 mFlag;
    u32 pad_B8;
    cNetAddress mAddress;
    u8 pad_C8[0x1C];
    u32 mErrorCode;
    u32 pad_E8;
    u32 mbTrackOpenState;                                              // set by setTrackOpenState, tested by isOpen
    u32 mErrorType;
};

#endif
