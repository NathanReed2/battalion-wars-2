// cNandQueue: queue of NAND file requests (16 slots) that the main loop works off one at a time, and the save-file
// banner buffer. One global instance (the profile list posts its save/load/delete requests here).
#ifndef GAME_NET_CNANDQUEUE_H
#define GAME_NET_CNANDQUEUE_H

#include "game/gtypes.h"
#include "game/gamefile_calls.h"
#include "revolution/NAND.h"
#include "revolution/TPL.h"
#include "revolution/VI.h"
#include <string.h>

// Kinds of request (cNandRequest::mKind); 1-4 are named by the profile list's callers (Lua Request*MultiPlayer).
enum eNandRequestKind {
    NAND_REQUEST_NONE = 0,
    NAND_REQUEST_CREATE = 1,    // RequestCreateMultiPlayer posts it first; also the banner file
    NAND_REQUEST_READ = 2,      // RequestLoadMultiPlayer
    NAND_REQUEST_WRITE = 3,     // RequestSaveMultiPlayer
    NAND_REQUEST_DELETE = 4,    // RequestDeleteMultiPlayer
    NAND_REQUEST_5 = 5,         // path only; posted after a create
    NAND_REQUEST_6 = 6,         // path only; posted after every operation
    NAND_REQUEST_7 = 7          // two 16-bit values
};

enum eNandRequestState {
    NAND_STATE_FREE = 0,
    NAND_STATE_QUEUED = 1,      // posted, not started
    NAND_STATE_RUNNING = 2,     // handed to the NAND object
    NAND_STATE_DONE = 3         // finished or failed; retired by the next update
};

// One request. mpPath, mpBuffer and mSize are used as the kind needs them (kind 7 keeps two halfwords instead).
class cNandRequest {
public:
    cNandRequest();
    void reset();
    void set(const char* path, void* buffer, u32 size, int kind, int flag);
    void setPair(int first, int second, int kind);

  const char* mpPath;
  void* mpBuffer;
    union {
  u32 mSize;
  u16 mHalf[2];                    // kind 7: two 16-bit values
    };
  int mKind;
  int mState;
  cNandRequest* mpNext;                // list of the requests in flight, newest first
  u8 mFlag;
};

// The buffer for the save file's banner (NANDBanner, 0xF0A0 bytes, 32-byte aligned).
class cBannerBuffer {
public:
    cBannerBuffer();
    int alloc();
    void release();                                 // (empty)
    int build();                                    // banner texts, logo and icon frames

  NANDBanner* mpBanner;
};

class cNandQueue {
public:
    cNandQueue();
    ~cNandQueue();
    void init();
    void startRequest();
    void pollRequest();
    void retireRequest();
    void update();
    void shutdown();
    cNandRequest* allocRequest();
    int post(const char* path, void* buffer, u32 size, int kind, int flag);
    int postPair(int first, int second, int kind);
    int postRead(const char* path, void* buffer, u32 size);
    int postCreate(const char* path, void* buffer, u32 size);
    int postWrite(const char* path, void* buffer, u32 size);
    int postDelete(const char* path);
    int postCreateWithBanner(const char* path, void* buffer, u32 size);
    int postDeleteWithBanner(const char* path);
    int postPath5(const char* path);
    int postPath6(const char* path);
    int postRange(int first, int second);

  cNandRequest* mpHead;
  cNandRequest mRequest[16];
  cBannerBuffer mBanner;
};

extern cNandQueue gNandQueue;
void waitForNandIdle();                             // runs the queue until it is empty or 4 seconds passed

#endif
