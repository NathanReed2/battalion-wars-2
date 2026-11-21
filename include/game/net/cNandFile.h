// cNandFile: the Wii NAND file object. Works one file operation at a
// time for cNandQueue: a request pushes operation codes on a small stack, update() runs the top one as a state
// machine of asynchronous SDK calls, and the operation pops itself when it is done.
#ifndef GAME_CNANDFILE_H
#define GAME_CNANDFILE_H

#include "game/gtypes.h"
#include "game/gamefile_calls.h"
#include "revolution/NAND.h"
#include "revolution/TPL.h"
#include "revolution/VI.h"
#include <string.h>

// mCardError: the codes 0-0x10 are the SDK's NAND_RESULT_* numbers (nand.h), mapped by translateResult; the rest are
// the object's own. The script functions GetCardError / ClearCardError read and clear it;
// while operations are pending GetCardError reports CARDERR_BUSY instead.
enum eCardError {
    CARDERR_OK = 0,
    CARDERR_ACCESS = 1,
    CARDERR_ALLOC_FAILED = 2,
    CARDERR_BUSY = 3,
    CARDERR_CORRUPT = 4,
    CARDERR_ECC_CRIT = 5,
    CARDERR_EXISTS = 6,
    CARDERR_INVALID = 7,
    CARDERR_MAXBLOCKS = 8,
    CARDERR_MAXFD = 9,
    CARDERR_MAXFILES = 10,
    CARDERR_NOEXISTS = 11,
    CARDERR_NOTEMPTY = 12,
    CARDERR_OPENFD = 13,
    CARDERR_AUTHENTICATION = 14,
    CARDERR_UNKNOWN = 15,
    CARDERR_FATAL_ERROR = 16,
    CARDERR_NOT_INITIALISED = 17,       // constructor value; request functions refuse while the stack is non-empty
    CARDERR_INIT_FAILED = 18,           // NANDInit failed
    CARDERR_NO_MEMORY = 19,             // a buffer allocation failed
    CARDERR_TOO_MANY_APP_FILES = 20,    // NANDCheck: NAND_CHECK_TOO_MANY_APP_FILES
    CARDERR_TOO_MANY_APP_BLOCKS = 21,   // NANDCheck: NAND_CHECK_TOO_MANY_APP_BLOCKS
    CARDERR_WRITE_SIZE = 22,            // the write transferred another byte count than asked
    CARDERR_READ_SIZE = 23,             // the read transferred another byte count than asked
    CARDERR_BAD_CHECKSUM = 24,          // the file's checksum word does not match its data
    CARDERR_BAD_OPERATION = 25,         // update(): operation code outside 0-9
    CARDERR_BAD_STATE = 26,             // an operation's state variable outside its states
    CARDERR_UNMAPPED_RESULT = 27        // translateResult: an SDK result with no code
};

// Operation codes on the stack (mOps), dispatched by update(). A request pushes the last step
// first.
enum eNandFileOp {
    NANDFILE_OP_NONE = 0,
    NANDFILE_OP_HOME_DIR = 1,       // opHomeDir: go to the home directory (no request pushes it)
    NANDFILE_OP_LIST_DIR = 2,       // nandFileOpListDir: list the home directory, look for mFileName
    NANDFILE_OP_READ = 3,           // nandFileOpRead: open, read, close, check the checksum, copy out
    NANDFILE_OP_WRITE = 4,          // nandFileOpWrite: copy in, add the checksum, open, write, close
    NANDFILE_OP_CREATE_FILE = 5,    // nandFileOpCreateFile: space check, create mFileName, get its status
    NANDFILE_OP_DELETE = 6,         // nandFileOpDelete: delete mFileName
    NANDFILE_OP_CREATE_DIR = 7,     // nandFileOpCreateDir: space check, create mDirPath
    NANDFILE_OP_CHANGE_DIR = 8,     // nandFileOpChangeDir: change to mDirPath
    NANDFILE_OP_CHECK_SPACE = 9     // nandFileOpCheckSpace: space check for mCheckBlocks / mCheckInodes
};

class cNandFile {
public:
    cNandFile();
    ~cNandFile();
    int init();                                                     // NANDInit, buffers
    int translateResult(int);                                       // nandResult -> eCardError
    int translateCheck(u32);                                        // NANDCheck answer bits -> code
    void update();                                                  // runs the top operation
    void shutdown();                                                // (empty)
    int setFileName(const char*);                                   // name
    int setDirPath(const char*);                                    // name
    int requestCreate(const char*, void*, u32, u8);                 // name, data, size, withChecksum; create, then write
    int requestWrite(const char*, void*, u32);                      // name, data, size
    int requestRead(const char*, void*, u32);                       // name, data, size
    int requestDelete(const char*);                                 // name
    int requestCheck(int, int);                                     // inodes, blocks
    int requestCreateDir(const char*);                              // name
    int requestChangeDir(const char*);                              // name
    static void onNandDone(s32, NANDCommandBlock*);                 // SDK callback (result, block)
    void opHomeDir();                                               // operation 1
    void pushOp(int);
    void popOp();

    // The state the request queue waits for: CARDERR_BUSY while operations are pending, else the object's own error
    // (0 = idle).
    int getBusyState() const { return mOpCount > 0 ? CARDERR_BUSY : mCardError; }

  u8 mInitialised;            // 1 after init(); update() does nothing before
  s32 mNandResult;            // result of the last asynchronous call, from onNandDone
  u8 mCallbackDone;           // set by onNandDone, cleared when the step has taken the result
  u8 mCallIssued;             // the current state has started its SDK call
  int mOps[32];               // operation stack, mOps[mOpCount] runs; [0] = NANDFILE_OP_NONE (idle)
  int mOpCount;               // depth of the stack, 0 = idle
  char* mpNameList;           // 64 names of 13 bytes (alloc 0x340 + 0x20), 32-byte aligned
  u8* mpBuffer;               // file data (alloc 0x16820), 32-byte aligned; 0x16800 are used
  char mFileName[13];         // set by setFileName: at most 12 characters
  char mDirPath[0x41];        // home directory + name, set by setDirPath: at most 0x40 characters
  void* mpUserData;           // caller's data; cleared when the stack runs empty
    u32 mUserSize;              // its size
  u8 mWithChecksum;           // write appends a checksum word (requestCreate's last argument)
  u8 pad_F1[7];
  u32 mCheckBlocks;           // NANDCheckAsync's first argument
    u32 mCheckInodes;           // NANDCheckAsync's second argument
  u32 mCheckAnswer;           // NANDCheckAsync's answer bits (low 4 are errors, translateCheck)
  NANDStatus* mpStatus;       // alloc 0x28, 32-byte aligned, cleared 8
  NANDFileInfo* mpFileInfo;   // alloc 0xAC, 32-byte aligned, cleared 0x8C
  NANDCommandBlock* mpBlock;  // alloc 0xD8, 32-byte aligned, cleared 0xB8; its user data is this object
  int mCardError;             // eCardError; GetCardError / ClearCardError
};

extern cNandFile gNandFile;

extern "C" {
void nandFileOpChangeDir(cNandFile* self);
void nandFileOpCheckSpace(cNandFile* self);
void nandFileOpCreateDir(cNandFile* self);
void nandFileOpCreateFile(cNandFile* self);
void nandFileOpDelete(cNandFile* self);
void nandFileOpListDir(cNandFile* self);
void nandFileOpRead(cNandFile* self);
void nandFileOpWrite(cNandFile* self);
}

#endif
