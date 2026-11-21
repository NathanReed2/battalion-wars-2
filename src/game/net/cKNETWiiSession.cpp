// KNET transport for the Wii: every hook forwards to the platform object (cNetPlatform) or does nothing.
#include "game/net/cKNETWiiSession.h"
#include "game/net/cNetPlatform.h"
#include "game/net/libc.h"

// base constructor gets the session's heap; the flag and the three state words start at zero
cKNETWiiSession::cKNETWiiSession(cNetAllocator* heap) : cKNETSession(heap), mFlag(0) {
    mErrorCode = 0;
    mbTrackOpenState = 0;
    mErrorType = 0;
}

// base destructor (flag 0), operator delete when the flag is above 0
cKNETWiiSession::~cKNETWiiSession() {
}

// resets the base with 0, clears the flag at +B4
void cKNETWiiSession::reset(int) {
    cKNETSession::reset(0);
    mFlag = 0;
}

// only calls the base
void cKNETWiiSession::shutdown() {
    cKNETSession::shutdown();
}

void cKNETWiiSession::onPeerNamed(int, const char*) {
}

int cKNETWiiSession::acceptPeer(int, const char*) {
    return 0;
}

// refreshes the open state with 0, then the base update
void cKNETWiiSession::update(const int* time) {
    refreshOpenState(0);
    cKNETSession::update(time);
}

// only calls the base
void cKNETWiiSession::connectPeer(int index) {
    cKNETSession::connectPeer(index);
}

// passes the player mask to the platform object, which closes those connections
void cKNETWiiSession::disconnectPeers(const u16* mask) {
    gNetPlatform->closeConnections(mask);
}

// sends through the platform object: peer, data, length
int cKNETWiiSession::send(int peer, const void* data, int length, int) {
    return gNetPlatform->send(peer, data, length);
}

int cKNETWiiSession::sendDebugText(const char*) {
    return 0;
}

int cKNETWiiSession::getErrorCode() {
    return 0;
}

int cKNETWiiSession::pollJoinerConnection(int) {
    return 1;
}

int cKNETWiiSession::pollHostConnection(int) {
    return 1;
}

int cKNETWiiSession::handleExtraMessage(u32, int, int, cBitStream*, int) {
    return 1;
}

int cKNETWiiSession::isPacketLogged(int) {
    return 0;
}

int cKNETWiiSession::logSentPacket(const void*, int) {
    return 1;
}

int cKNETWiiSession::logReceivedPacket(int, const void*, int) {
    return 1;
}

int cKNETWiiSession::checkPeerPacket(int, int) {
    return 0;
}

void cKNETWiiSession::setPeerState(int, int) {
}

void cKNETWiiSession::onPeerRemoved(int) {
}

void cKNETWiiSession::setPeerData(int, const void*, int) {
}

// memset(data, 0, size)
void cKNETWiiSession::getPeerData(int, void* data, int size) {
    memset(data, 0, size);
}

void cKNETWiiSession::notifyChanges(int, int) {
}

void cKNETWiiSession::setInfo(const sNetHostInfo*, const sNetHostExtra*) {
}

void cKNETWiiSession::onShutdown() {
}

// returns the flag at +B4
int cKNETWiiSession::isConnectionLost() {
    return mFlag;
}

int cKNETWiiSession::isShutdownComplete() {
    return 0;
}

sNetServerEntry* cKNETWiiSession::getServerList(u32*) {
    return 0;
}

void cKNETWiiSession::join(const sNetHostInfo*, const sNetJoinInfo*) {
}

void cKNETWiiSession::begin(const sNetHostInfo*) {
}

// returns the not-closed flag when +EC is set, else 1
int cKNETWiiSession::isOpen() {
    if (mbTrackOpenState) {
        return mNotClosed;
    }
    return 1;
}

// not-closed flag = (platform state != closed)
void cKNETWiiSession::refreshOpenState(int) {
    mNotClosed = gNetPlatform->getState() != NETSTATE_CLOSED;
}

void cKNETWiiSession::getLocalAddress(cNetAddress*) {
}

int cKNETWiiSession::usesSignature() {
    return 1;
}
