// The Wii NAND file object (cNandFile): requests, SDK callback and the operations' state machines.
#include "game/net/cNandFile.h"
#include "game/sChecksum.h"
#include "game/sHeapArena.h"
#include "game/cInputHelpers.h"

// bss order: the object, then its home directory name
cNandFile gNandFile;
static char sHomeDir[0x48] __attribute__((aligned(32)));   // NANDGetHomeDir writes 0x40 at most

#define ALIGN32(p) (((u32)(p) + 31) & ~31)

// An operation is done: take it off the stack; the caller's data goes with the last one.
inline void cNandFile::popOp() {
    if (mOpCount != 0) {
        mOpCount--;
    }
    if (mOpCount == 0) {
        mpUserData = 0;
        mUserSize = 0;
    }
}

inline void cNandFile::pushOp(int op) {
    if (mOpCount < 31) {
        mOpCount++;
        mOps[mOpCount] = op;
    }
}

cNandFile::cNandFile() {
    mInitialised = 0;
    mNandResult = 0;
    mCallbackDone = 0;
    mCallIssued = 0;
    mOpCount = 1;
    mpNameList = 0;
    mpBuffer = 0;
    mpUserData = 0;
    mUserSize = 0;
    mWithChecksum = 1;
    mpStatus = 0;
    mpFileInfo = 0;
    mpBlock = 0;
    mCardError = CARDERR_NOT_INITIALISED;
    for (int i = 0; i < 32; i++) {
        mOps[i] = 0;
    }
    memset(mFileName, 0, sizeof(mFileName));
}

cNandFile::~cNandFile() {
}

int cNandFile::init() {
    mCardError = translateResult(NANDInit());
    if (mCardError == 0) {
        mpNameList = (char*)heapAlloc(0x340 + 0x20, 1, 4);
        mpBuffer = (u8*)heapAlloc(0x16800 + 0x20, 1, 4);
        mpStatus = (NANDStatus*)heapAlloc(8 + 0x20, 1, 4);
        mpFileInfo = (NANDFileInfo*)heapAlloc(0x8C + 0x20, 1, 4);
        mpBlock = (NANDCommandBlock*)heapAlloc(0xB8 + 0x20, 1, 4);
        if (mpNameList && mpBuffer && mpStatus && mpFileInfo && mpBlock) {
            mpNameList = (char*)ALIGN32(mpNameList);
            mpBuffer = (u8*)ALIGN32(mpBuffer);
            mpStatus = (NANDStatus*)ALIGN32(mpStatus);
            mpFileInfo = (NANDFileInfo*)ALIGN32(mpFileInfo);
            mpBlock = (NANDCommandBlock*)ALIGN32(mpBlock);
            memset(mpBuffer, 0, 0x16800);
            memset(mpStatus, 0, 8);
            memset(mpFileInfo, 0, 0x8C);
            memset(mpBlock, 0, 0xB8);
            NANDSetUserData(mpBlock, this);
            mInitialised = 1;
            mOpCount = 0;
            mOps[0] = 0;
            return 1;
        }
        mCardError = CARDERR_NO_MEMORY;
    } else {
        mCardError = CARDERR_INIT_FAILED;
    }
    return 0;
}

// SDK NANDResult (nand.h) -> eNandFileError
int cNandFile::translateResult(int nandResult) {
    switch (nandResult) {
    case 0:
        return CARDERR_OK;
    case -1:
        return CARDERR_ACCESS;
    case -2:
        return CARDERR_ALLOC_FAILED;
    case -3:
        return CARDERR_BUSY;
    case -4:
        return CARDERR_CORRUPT;
    case -5:
        return CARDERR_ECC_CRIT;
    case -6:
        return CARDERR_EXISTS;
    case -8:
        return CARDERR_INVALID;
    case -9:
        return CARDERR_MAXBLOCKS;
    case -10:
        return CARDERR_MAXFD;
    case -11:
        return CARDERR_MAXFILES;
    case -12:
        return CARDERR_NOEXISTS;
    case -13:
        return CARDERR_NOTEMPTY;
    case -14:
        return CARDERR_OPENFD;
    case -15:
        return CARDERR_AUTHENTICATION;
    case -64:
        return CARDERR_UNKNOWN;
    case -128:
        return CARDERR_FATAL_ERROR;
    default:
        return CARDERR_UNMAPPED_RESULT;
    }
}

// NANDCheck answer bits (NANDCheckFlags)
int cNandFile::translateCheck(u32 answer) {
    if (answer & 1) {
        return CARDERR_TOO_MANY_APP_BLOCKS;
    }
    if (answer & 4) {
        return CARDERR_MAXBLOCKS;
    }
    if (answer & 2) {
        return CARDERR_TOO_MANY_APP_FILES;
    }
    int code = CARDERR_OK;
    if (answer & 8) {
        code = CARDERR_MAXFILES;
    }
    return code;
}

void cNandFile::update() {
    if (!mInitialised) {
        return;
    }
    switch (mOps[mOpCount]) {
    case NANDFILE_OP_NONE:
        break;
    case NANDFILE_OP_HOME_DIR:
        opHomeDir();
        break;
    case NANDFILE_OP_LIST_DIR:
        nandFileOpListDir(this);
        break;
    case NANDFILE_OP_READ:
        nandFileOpRead(this);
        break;
    case NANDFILE_OP_WRITE:
        nandFileOpWrite(this);
        break;
    case NANDFILE_OP_CREATE_FILE:
        nandFileOpCreateFile(this);
        break;
    case NANDFILE_OP_DELETE:
        nandFileOpDelete(this);
        break;
    case NANDFILE_OP_CREATE_DIR:
        nandFileOpCreateDir(this);
        break;
    case NANDFILE_OP_CHANGE_DIR:
        nandFileOpChangeDir(this);
        break;
    case NANDFILE_OP_CHECK_SPACE:
        nandFileOpCheckSpace(this);
        break;
    default:
        mCardError = CARDERR_BAD_OPERATION;
        break;
    }
}

void cNandFile::shutdown() {
}

int cNandFile::setFileName(const char* name) {
    if (name && *name) {
        strncpy(mFileName, name, 12);
        mFileName[12] = 0;
        return 1;
    }
    return 0;
}

// the name below the home directory
int cNandFile::setDirPath(const char* name) {
    mCardError = translateResult(NANDGetHomeDir(sHomeDir));
    if (mCardError == 0 && name && *name) {
        strncpy(mDirPath, sHomeDir, 0x40);
        strncat(mDirPath, name, 0x40 - strlen(sHomeDir));
        mDirPath[0x40] = 0;
        return 1;
    }
    return 0;
}

int cNandFile::requestCreate(const char* name, void* data, u32 size, u8 withChecksum) {
    if (mOpCount != 0) {
        return 0;
    }
    if (!setFileName(name)) {
        return 0;
    }
    if (data && size) {
        mCardError = 0;
        mpUserData = data;
        mUserSize = size;
        mWithChecksum = withChecksum;
        pushOp(NANDFILE_OP_WRITE);
        pushOp(NANDFILE_OP_CREATE_FILE);
        return 1;
    }
    return 0;
}

int cNandFile::requestWrite(const char* name, void* data, u32 size) {
    if (mOpCount != 0) {
        return 0;
    }
    if (!setFileName(name)) {
        return 0;
    }
    if (data && size) {
        mCardError = 0;
        mpUserData = data;
        mUserSize = size;
        pushOp(NANDFILE_OP_WRITE);
        return 1;
    }
    return 0;
}

int cNandFile::requestRead(const char* name, void* data, u32 size) {
    if (mOpCount != 0) {
        return 0;
    }
    if (!setFileName(name)) {
        return 0;
    }
    if (data && size) {
        mCardError = 0;
        mpUserData = data;
        mUserSize = size;
        pushOp(NANDFILE_OP_READ);
        return 1;
    }
    return 0;
}

int cNandFile::requestDelete(const char* name) {
    if (mOpCount != 0) {
        return 0;
    }
    if (!setFileName(name)) {
        return 0;
    }
    mCardError = 0;
    pushOp(NANDFILE_OP_DELETE);
    return 1;
}

int cNandFile::requestCheck(int inodes, int blocks) {
    if (mOpCount != 0) {
        return 0;
    }
    mCardError = 0;
    mCheckInodes = inodes;
    mCheckBlocks = blocks;
    pushOp(NANDFILE_OP_CHECK_SPACE);
    return 1;
}

int cNandFile::requestCreateDir(const char* name) {
    if (mOpCount != 0) {
        return 0;
    }
    if (!setDirPath(name)) {
        return 0;
    }
    mCardError = 0;
    pushOp(NANDFILE_OP_CREATE_DIR);
    return 1;
}

int cNandFile::requestChangeDir(const char* name) {
    if (mOpCount != 0) {
        return 0;
    }
    if (!setDirPath(name)) {
        return 0;
    }
    mCardError = 0;
    pushOp(NANDFILE_OP_CHANGE_DIR);
    return 1;
}

void cNandFile::onNandDone(s32 result, NANDCommandBlock* block) {
    cNandFile* file = (cNandFile*)NANDGetUserData(block);
    file->mCallbackDone = 1;
    file->mNandResult = result;
}

void cNandFile::opHomeDir() {
    if (mCardError != 0) {
        popOp();
        return;
    }
    if (!mCallIssued) {
        mCallIssued = 1;
        mCardError = translateResult(NANDGetHomeDir(sHomeDir));
        if (mCardError == 0) {
            mCardError = translateResult(NANDChangeDirAsync(sHomeDir, onNandDone, mpBlock));
        }
    }
    if (mCallbackDone && mCardError == 0) {
        mCallIssued = 0;
        mCallbackDone = 0;
        mCardError = translateResult(mNandResult);
        popOp();
    }
}

void nandFileOpListDir(cNandFile* self) {
    static u32 sFileCount = 0x40;
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 3;
    }
    switch (sStep) {
    case 0:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDReadDirAsync(sHomeDir, 0, &sFileCount, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 1;
        }
        break;
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            memset(self->mpNameList, 0, 0x340);
            self->mCardError = self->translateResult(NANDReadDirAsync(sHomeDir, self->mpNameList, &sFileCount, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 2;
        }
        break;
    case 2: {
        const char* name = self->mpNameList;
        self->mCardError = CARDERR_NOEXISTS;
        while (name && *name) {
            if (strcmp(name, self->mFileName) == 0) {
                self->mCardError = 0;
                name = 0;
            } else {
                while (*name) {
                    name++;
                }
                name++;
            }
        }
        sStep = 3;
        break;
    }
    case 3:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}

void nandFileOpRead(cNandFile* self) {
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 5;
    }
    switch (sStep) {
    case 0:
        sStep = 1;
        break;
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDOpenAsync(self->mFileName, self->mpFileInfo, 1, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 2;
        }
        break;
    case 2:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            // data + checksum, rounded up to the next 32 bytes
            u32 length = (self->mUserSize + 0x24) & ~0x1FLL;
            self->mCardError = self->translateResult(NANDReadAsync(self->mpFileInfo, self->mpBuffer, length, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            if (self->mNandResult == self->mUserSize + 4) {
                self->mCardError = 0;
                sStep = 3;
            } else {
                self->mCardError = CARDERR_READ_SIZE;
                NANDClose(self->mpFileInfo);
            }
        }
        break;
    case 3:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCloseAsync(self->mpFileInfo, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 4;
        }
        break;
    case 4: {
        sChecksum checksum;
        checksumInitFromData(&checksum, self->mpBuffer, self->mUserSize);
        u32 stored = *(u32*)(self->mpBuffer + self->mUserSize);
        if (stored != checksum.mValue) {
            self->mCardError = CARDERR_BAD_CHECKSUM;
        } else {
            memcpy(self->mpUserData, self->mpBuffer, self->mUserSize);
        }
        __dt__9sChecksumFv(&checksum, -1);
        sStep = 5;
        break;
    }
    case 5:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}

void nandFileOpWrite(cNandFile* self) {
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 4;
    }
    switch (sStep) {
    case 0: {
        memset(self->mpBuffer, 0xFF, 0x16800);
        u32 size = self->mUserSize > 0x16800 ? 0x16800 : self->mUserSize;
        memcpy(self->mpBuffer, self->mpUserData, size);
        if (self->mWithChecksum) {
            sChecksum checksum;
            checksumInitFromData(&checksum, self->mpBuffer, self->mUserSize);
            *(u32*)(self->mpBuffer + self->mUserSize) = checksum.mValue;
            self->mUserSize += 4;
            __dt__9sChecksumFv(&checksum, -1);
        }
        sStep = 1;
        break;
    }
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDOpenAsync(self->mFileName, self->mpFileInfo, 2, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 2;
        }
        break;
    case 2:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDWriteAsync(self->mpFileInfo, self->mpBuffer, self->mUserSize, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            if (self->mNandResult == self->mUserSize) {
                self->mCardError = 0;
                sStep = 3;
            } else {
                self->mCardError = CARDERR_WRITE_SIZE;
                NANDClose(self->mpFileInfo);
            }
        }
        break;
    case 3:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCloseAsync(self->mpFileInfo, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 4;
        }
        break;
    case 4:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}

void nandFileOpCreateFile(cNandFile* self) {
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 4;
    }
    switch (sStep) {
    case 0:
        self->mCheckInodes = 1;
        if (self->mWithChecksum) {
            self->mCheckBlocks = ((self->mUserSize + 4) >> 14) + 1;
        } else {
            self->mCheckBlocks = (self->mUserSize >> 14) + 1;
        }
        self->mCheckAnswer = 0;
        sStep = 1;
        break;
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCheckAsync(self->mCheckBlocks, self->mCheckInodes, &self->mCheckAnswer, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            if (self->mCheckAnswer & 0xF) {
                sStep = 4;
                self->mCardError = self->translateCheck(self->mCheckAnswer);
            } else {
                self->mCardError = 0;
                sStep = 2;
            }
        }
        break;
    case 2:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCreateAsync(self->mFileName, 0x3F, 3, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            if (self->mCardError == CARDERR_EXISTS) {
                self->mCardError = 0;
            }
            sStep = 3;
        }
        break;
    case 3:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDGetStatusAsync(self->mFileName, self->mpStatus, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 4;
        }
        break;
    case 4:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}

void nandFileOpDelete(cNandFile* self) {
    if (self->mCardError != 0) {
        self->popOp();
    } else {
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDDeleteAsync(self->mFileName, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            if (self->mCardError == CARDERR_NOEXISTS) {
                self->mCardError = 0;
            }
            self->popOp();
        }
    }
}

void nandFileOpCreateDir(cNandFile* self) {
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 3;
    }
    switch (sStep) {
    case 0:
        self->mCheckInodes = 1;
        self->mCheckBlocks = 0;
        sStep = 1;
        break;
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCheckAsync(self->mCheckBlocks, self->mCheckInodes, &self->mCheckAnswer, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            if (self->mCheckAnswer & 0xF) {
                sStep = 3;
                self->mCardError = self->translateCheck(self->mCheckAnswer);
            } else {
                self->mCardError = 0;
                sStep = 2;
            }
        }
        break;
    case 2:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCreateDirAsync(self->mDirPath, 0x30, 3, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            if (self->mCardError == CARDERR_EXISTS) {
                self->mCardError = 0;
            }
            sStep = 3;
        }
        break;
    case 3:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}

void nandFileOpChangeDir(cNandFile* self) {
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 2;
    }
    switch (sStep) {
    case 0:
        sStep = 1;
        break;
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDChangeDirAsync(self->mDirPath, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone && self->mCardError == 0) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            sStep = 2;
        }
        break;
    case 2:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}

void nandFileOpCheckSpace(cNandFile* self) {
    static int sStep;

    if (self->mCardError != 0) {
        sStep = 2;
    }
    switch (sStep) {
    case 0:
        self->mCheckAnswer = 0;
        sStep = 1;
        break;
    case 1:
        if (!self->mCallIssued) {
            self->mCallIssued = 1;
            self->mCardError = self->translateResult(NANDCheckAsync(self->mCheckBlocks, self->mCheckInodes, &self->mCheckAnswer, cNandFile::onNandDone, self->mpBlock));
        }
        if (self->mCallbackDone) {
            self->mCallIssued = 0;
            self->mCallbackDone = 0;
            self->mCardError = self->translateResult(self->mNandResult);
            if (self->mCheckAnswer & 0xF) {
                sStep = 2;
                self->mCardError = self->translateCheck(self->mCheckAnswer);
            } else {
                self->mCardError = 0;
                sStep = 2;
            }
        }
        break;
    case 2:
        sStep = 0;
        self->popOp();
        break;
    default:
        self->mCardError = CARDERR_BAD_STATE;
        break;
    }
}
