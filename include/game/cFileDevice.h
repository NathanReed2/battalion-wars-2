// The file device a volume is mounted on (cFileMount, cFilePath.h).
// Its only instance is mounted as "os"; it forwards to the game-file layer (gamefile_calls.h).
// The last virtual returns the path without its first four characters (the "@os:" prefix) as the system path.
#ifndef GAME_CFILEDEVICE_H
#define GAME_CFILEDEVICE_H

#include "game/cFxString8.h"

class cFxString8;

class cFilePath;

class cFileDevice {
public:
    cFileDevice();
    virtual int open(int* handle, const cFxString8& path, int mode, int flags);   // handle out, true when opened (the last argument is not read)
    virtual void close(int handle);
    virtual int read(int handle, void* buffer, int count);                      // bytes read (at most what is left), -1 on failure
    virtual int write(int handle, const void* buffer, int count);               // -1 (the device cannot write)
    virtual int flush(int handle);
    virtual int getPosition(int handle, int* position);                         // true when a file is open
    virtual int seek(int handle, int position);
    virtual int seekBy(int handle, int delta);
    virtual int getFileSize();
    virtual int fileExists();
    virtual int deleteFile();
    virtual int renameFile();
    virtual int findFirst();
    virtual void findClose();                                                      // empty
    virtual int findNext();
    virtual int makeDirectory();
    virtual int removeDirectory();
    virtual int getFileTime();
    virtual int isReadOnly();
    virtual cFxString8 getSystemPath(const cFilePath& path);
};

extern "C" {
cFxString8 filePathGetText(const cFilePath* path);  // copy of the path's string
}

#endif
