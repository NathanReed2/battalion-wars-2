// A game file as cGameFile opens it: a file on the disc (read through a four-block read-ahead buffer, inflated when
// the name ends in ".gz") or a block of memory. The callers hold the file as a handle, the object's address halved.
#ifndef GAME_CGAMEFILE_H
#define GAME_CGAMEFILE_H

#include "game/gtypes.h"
#include "game/gamefile_calls.h"
#include "game/cFreelist.h"
#include "game/cGameFileBuffer.h"
#include "game/cGameFileGz.h"

class cStreamingBufferAllocation;

// A DVDFileInfo as far as the game reads it.
struct sDvdFileInfo {
  u32 pad_00[13];
  u32 length;
  u32 pad_38;
};

// An asynchronous read of a file on the disc or the host (cAsyncFile owns the file object).
class cAsyncFile {
public:
    cAsyncFile();    // constructs the host, then resets the fields (asyncFileReset)
    ~cAsyncFile();   // closes the file and destroys the host

  sDvdFileInfo mInfo;   // the DVDFileInfo of a disc file; the host file leaves it unused
  u8 mOnDisc;      // 1: a disc file, 0: a file of the PC (set from sUseDvd when the object is made)
  u8 mOpen;
  u8 pad_3E[2];
  u8 mHost[4];     // the PC file
  u32 mLength;
  void (*mpDone)(int, cAsyncFile*);   // told when a read ends
  u8 mReading;    // a read is in flight: set before DVDReadAsyncPrio; cleared by the
                               //   DVD callbacks, the cancel and the host read
  u8 pad_4D[3];
  int mResult;    // the result of the last read
};

// Object the file calls when it is closed; set from outside.
class cGameFileObserver {
public:
    virtual void onOpened() = 0;
    virtual void onRead() = 0;
    virtual void onSeek() = 0;
    virtual void onError() = 0;
    virtual void onClosed() = 0;
};

class cGameFile {
public:
    enum eMode {
        MODE_DISC = 0,
        MODE_MEMORY = 2,  // "MemFile"
    };
    enum eOpenFlags {
        OPEN_UNBUFFERED = 0x4000,  // no read-ahead buffer
        OPEN_HOST = 0x80000000,    // serve from the PC
    };

  u32 mFlags;
  cGameFileBuffer* mBuffer;
  cGameFileGz* mGz;
  int mMode;
  u32 mSize;
  u32 mPosition;
  cAsyncFile mStream;
  char mName[0x40];
  u8 mAsyncFileHost[4];
  void* mData;
  cGameFileObserver* mObserver;
  u8 mHostState[8];

    u32 getSize();
    void restart(u32);                  // position
};

extern "C" {
u32 gameFileGetGzUnpackedSize(cGameFile*);
void gameFileReadAheadDone(int, cAsyncFile*);
int asyncFileReadAsync(cAsyncFile*, void*, u32, u32, void (*)(int, cAsyncFile*));
int asyncFileCancel(cAsyncFile*);
u32 asyncFileGetTransferredSize(cAsyncFile*);
u32 asyncFileGetDvdStatus(cAsyncFile*);
}

// Size of the file: the unpacked length for a ".gz" file.
inline u32 cGameFile::getSize() {
    if (mGz) {
        return gameFileGetGzUnpackedSize(this);
    }
    return mSize;
}

// Cancels the read in flight and starts reading the buffer's four blocks from the block that holds `position`.
inline void cGameFile::restart(u32 position) {
    cGameFileBuffer* buffer = mBuffer;
    buffer->mPaused = 1;
    if (buffer->mLoadSlot != -1) {
        asyncFileCancel(&mStream);
        u32 state;
        do {
            state = asyncFileGetDvdStatus(&mStream);
            asyncFileGetTransferredSize(&mStream);
        } while (state != 10 && state != 0);  // 10: cancelled, 0: done
    }
    buffer->mBlock[buffer->mReadSlot] = -1;
    buffer->mReadSlot = 0;
    buffer->mLoadSlot = -1;
    buffer->mAtEnd = 0;
    buffer->mBlock[0] = -1;
    buffer->mBlock[1] = -1;
    buffer->mBlock[2] = -1;
    buffer->mBlock[3] = -1;
    buffer->mReadOffset = position & 0x7FFF;
    buffer->mLoadPos = position - buffer->mReadOffset;
    buffer->mLoadEnd = buffer->mLoadPos + sizeof(buffer->mData);
    u32 length = sizeof(buffer->mData);
    if (buffer->mLoadEnd >= buffer->mFileSize) {
        buffer->mAtEnd = 1;
        length -= buffer->mLoadEnd - buffer->mFileSize;
        length += 31;
        length &= ~31;
    }
    buffer->mLoadSlot = 0;
    buffer->mLoadCount = 4;
    asyncFileReadAsync(&mStream, buffer, length, buffer->mLoadPos, gameFileReadAheadDone);
    buffer->mPaused = 0;
}

// Reads into the free slots from `slot` unless the file's end is already being read.
inline void cGameFileBuffer::readAhead(cAsyncFile* stream, int slot) {
    if (!mAtEnd) {
        u32 limit = slot >= mReadSlot ? 4 : mReadSlot;   // the free slots up to the reader's, else to the end
        int count = 0;
        for (u32 i = slot; i < limit; i++) {
            if (mBlock[i] != -1) {
                break;
            }
            count++;
        }
        if (count) {
            u32 length = count << 15;
            mLoadEnd = mLoadPos + length;
            if (mLoadEnd >= mFileSize) {
                mAtEnd = 1;
                length -= mLoadEnd - mFileSize;   // up to the file's end, rounded up to the 32-byte DVD unit
                length += 31;
                length &= ~31;
            }
            mLoadSlot = slot;
            mLoadCount = count;
            asyncFileReadAsync(stream, &mData[slot << 15], length, mLoadPos, gameFileReadAheadDone);
        } else {
            mLoadSlot = -1;
            mLoadCount = 0;
        }
    }
}

// Continues the read-ahead: reads into the free slots from `slot` (-1: from the reader's slot) unless a read is in flight.
inline void cGameFileBuffer::startLoad(cAsyncFile* stream, int slot) {
    if (mLoadSlot == -1) {
        if (slot == -1) {
            slot = mReadSlot;
            for (; slot < 4u; slot++) {
                if (mBlock[slot] == -1) {
                    break;
                }
            }
            if (slot >= 4u) {
                for (slot = 0; slot < mReadSlot; slot++) {
                    if (mBlock[slot] == -1) {
                        break;
                    }
                }
                if (slot >= mReadSlot) {
                    return;
                }
            }
        }
        readAhead(stream, slot);
    }
}

// Frees the blocks the reader has left behind and reads ahead into them.
inline void cGameFileBuffer::releaseBlocks(cAsyncFile* stream) {
    if (mReadOffset >= 0x8000 && mBlock[mReadSlot] != -1) {
        while (mReadOffset >= 0x8000) {
            mBlock[mReadSlot] = -1;
            mReadOffset -= 0x8000;
            mReadSlot = (mReadSlot + 1) & 3;
        }
        startLoad(stream, (mReadSlot + (mReadOffset != 0)) & 3);
    }
}

// Waits until the reader's block has arrived (or part of it) and gives the bytes readable there; false when the file
// ends within them.
inline bool cGameFileBuffer::peek(cAsyncFile* stream, u32& available) {
    if (mBlock[mReadSlot] != -1) {
        available = 0x8000 - mReadOffset;
        for (u32 i = mReadSlot + 1; i < 4u; i++) {
            if (mBlock[i] == -1) {
                break;
            }
            available += 0x8000;
        }
    } else {
        if (mLoadSlot == -1) {
            startLoad(stream, -1);
        }
        u32 waited = 0;
        while (mBlock[mReadSlot] == -1) {
            waited = asyncFileGetTransferredSize(stream);
            if (waited > mReadOffset) {
                break;
            }
        }
        if (mBlock[mReadSlot] != -1) {
            available = 0x8000 - mReadOffset;
            for (u32 i = mReadSlot + 1; i < 4u; i++) {
                if (mBlock[i] == -1) {
                    break;
                }
                available += 0x8000;
            }
        } else {
            available = waited - mReadOffset;
        }
    }
    u32 end = (mBlock[mReadSlot] << 15) + (mReadOffset + available);
    if (end > mFileSize) {
        available -= end - mFileSize;
        return false;
    }
    return true;
}

extern "C" {
// cAsyncFile
int fileHandlerOpen(const char*, u32);
int asyncFileOpen(cAsyncFile*, const char*);
void asyncFileClose(cAsyncFile*);
int asyncFileReadBlocking(cAsyncFile*, void*, u32, u32);
int asyncFileReadAndWait(cAsyncFile*, void*, u32, u32);
u32 asyncFileGetLength(cAsyncFile*);
int fileExists(const char*);
int fileGetDiscSize(const char*);   // -1 when not found
// cGameFile's own functions
void* gameFileAllocate(u32);
cGameFile* gameFileConstruct(cGameFile*);
void gameFileDelete(cGameFile*);
void* zlibAlloc(void*, u32, u32);
void zlibFree(void*, void*);
int memoryFileSeek(cGameFile*, int);
void memoryFileClose(cGameFile*);
int discFileRead(cGameFile*, void*, u32);
// (the calls other units make are in gamefile_calls.h)
void gameFileReadGzHeaderSize(cGameFile*);
cGameFile* gameFileOpenPath(const char*, cGameFile*, int);
void gameFileBuildPath(char*, const char*, const char*);
void discFileClose(cGameFile*);
int discFileSeek(cGameFile*, u32);
cStreamingBufferAllocation* streamingGetCurrentRequest();
int fileThreadIsBusy();
void gameFileStartUpExtra();
void gameFileStartUpDebug();
void gameFileShutDownExtra();
void gameFileFree(void* file);
void streamingBufferWait(cStreamingBufferAllocation* allocation);
void streamingFileReadDone(int, cAsyncFile*);
void streamingRawReadDone(void*);
int gameFileReadSwap2DoublewordsAt20(int handle, u8* out, u32 size);
int gameFileReadSwap2Halfwords(int handle, void* out, u32 size);
int gameFileReadSwap2Words(int handle, void* out, u32 size);
int gameFileReadSwap2WordsAt0And28(int handle, u8* out, u32 size);
int gameFileReadSwap4HalfwordsAnd12WordsAt8(int handle, u8* out, u32 size);
int gameFileReadSwap4Words(int handle, void* out, u32 size);
int gameFileReadSwap4Words2Doublewords9Words(int handle, u8* out, u32 size);
int gameFileReadSwap4WordsWTRH(int handle, void* out, u32 size);
int gameFileReadSwap6Words(int handle, void* out, u32 size);
int gameFileReadSwapHalfwordPairs(int handle, u8* out, u32 size);
void gameFileShutDown();
void gameFileStartUp(const char* name, const u32* streamSize);
void gameFileSwap14Words(void* record);
void* gameFileLoadAndSwap(int handle, u32* outSize, int heap, u32 key);
}

extern u8 sForceLanguageFlag[8];  // first byte set: getLanguageIndex gives 5 (Japanese)
cGameFile* getGameFile(int handle);  // file of a handle, 0 for a negative one
cStreamingBufferAllocation* queueFileRead(int handle, u32 offset, u32 length);  // handle, offset, length: queues a disc read
cStreamingBufferAllocation* queueRawRead(void* source, u32 size);  // source, size: queues a read
// opening, closing and positioning
int gameFileExists(const char* directory, const char* name);  // directory, name: the file exists
int getDiscFileSize(const char* directory, const char* name);  // directory, name: size, -1 when missing
int getLanguageIndex();  // language index of the console's, 0 when there is no text
int isStreamingRequestFinished(cStreamingBufferAllocation* allocation);  // the request is there and has finished
int openGameFile(const char* directory, const char* name, int mode);  // directory, name, mode: handle or negative
int openMemoryFile(void* data, u32 size);  // opens a block of memory: handle or -1
// reads: handle, destination, byte count (the swapping ones return the read's result)
int readGameFile(int handle, void* out, u32 size);
int readGameFileHalfwords(int handle, void* out, u32 size);  // swaps halfwords
int readGameFileWords(int handle, void* out, u32 size);  // swaps words
int seekGameFile(int handle, int position);  // handle, position: seeks
int seekGameFileBy(int handle, int delta);  // handle, delta: moves the position
u32 getGameFilePosition(int handle);  // handle: position
// language, view, render target heap
u32 getLanguageMask();  // languages the game has text for, one bit each
void closeGameFile(int handle);  // handle: closes
// read table and streaming buffer
void noteFileRead(const char* name, u32 size);  // name, size of a read
void releaseStreamingRequest(cStreamingBufferAllocation* allocation);  // waits for the request, gives it back
void restoreSavedView();
void saveCurrentView();  // remembers the current view, makes none current
void setLanguageMask(u32 mask);
void splitGamePath(char* directory, char* name, const char* path);  // directory out, name out, path
void wakeFileThread();  // wakes the file thread
void* readWholeGameFile(int handle, u32* outSize, int kind);  // handle, size out, heap kind: reads the whole file

u32 getGameFileSize(int handle);  // handle: size

#endif
