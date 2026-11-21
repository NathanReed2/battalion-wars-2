// The "os" file device: forwards to the game-file layer (gamefile_calls.h).
#include "game/cFileDevice.h"
#include "game/cFilePath.h"
#include "game/cFxString8Buf.h"
#include "game/gamefile_calls.h"
#include "game/cGameFile.h"

// fxString8Substring reads only the handle, cFxString8Buf's first member
static inline const cFxString8Buf& asBuffer(const cFxString8& string) {
    return reinterpret_cast<const cFxString8Buf&>(string);
}

// The second static object: the file host of cAsyncFile.
class cAsyncFileHost {
public:
    cAsyncFileHost();
    ~cAsyncFileHost();

  int mFirstRequest;
  int mLastRequest;
};

cFileDevice gOsFileDevice;       // the device mounted as "os"
u8 gOsFileOpen;                // a file is open
u8 gOsLastOpenWasNormal;                // the last open was a normal one
cAsyncFileHost sAsyncFileHost;

// splits the path at its last separator and opens the file through the game-file layer
int cFileDevice::open(int* handle, const cFxString8& path, int mode, int) {
    if (mode & 8) {
        return 1;
    }
    gOsLastOpenWasNormal = 1;
    const char* text = path.chars();
    int split = path.length();
    const char* c = text + split;
    while (split >= 0 && *c != '\\' && *c != '/') {
        split--;
        c--;
    }
    if (split == 0) {
        return 0;
    }
    cFxString8 directory = fxString8Substring(asBuffer(path), 0, split);
    cFxString8 name = fxString8Substring(asBuffer(path), split + 1, -1);
    *handle = openGameFile(asBuffer(directory).chars(), asBuffer(name).chars(), 1);
    gOsFileOpen = *handle != -1;
    return gOsFileOpen;
}

void cFileDevice::close(int handle) {
    closeGameFile(handle);
    gOsFileOpen = 0;
}

int cFileDevice::read(int handle, void* buffer, int count) {
    int size = getGameFileSize(handle);
    int remaining = size - getGameFilePosition(handle);
    if (count > remaining) {
        count = remaining;
    }
    if (readGameFile(handle, buffer, count)) {
        return count;
    }
    return -1;
}

int cFileDevice::write(int, const void*, int) {
    return -1;
}

int cFileDevice::flush(int) {
    return 0;
}

int cFileDevice::getPosition(int handle, int* position) {
    if (gOsLastOpenWasNormal == 1) {
        *position = getGameFilePosition(handle);
        return 1;
    }
    *position = 0;
    return 0;
}

int cFileDevice::seek(int handle, int position) {
    if (gOsLastOpenWasNormal == 1) {
        return seekGameFile(handle, position);
    }
    return 0;
}

int cFileDevice::seekBy(int handle, int delta) {
    if (gOsLastOpenWasNormal == 1) {
        return seekGameFileBy(handle, delta);
    }
    return 0;
}

int cFileDevice::getFileSize() {
    return 0;
}

int cFileDevice::fileExists() {
    return 0;
}

int cFileDevice::deleteFile() {
    return 0;
}

int cFileDevice::renameFile() {
    return 0;
}

int cFileDevice::findFirst() {
    return 0;
}

void cFileDevice::findClose() {}

int cFileDevice::makeDirectory() {
    return 0;
}

int cFileDevice::findNext() {
    return 0;
}

int cFileDevice::removeDirectory() {
    return 0;
}

int cFileDevice::getFileTime() {
    return 0;
}

int cFileDevice::isReadOnly() {
    return 0;
}

// the path without its first four characters
cFxString8 cFileDevice::getSystemPath(const cFilePath& path) {
    return fxString8Substring(asBuffer(filePathGetText(&path)), 4, -1);
}

extern "C" cFxString8 filePathGetText(const cFilePath* path) {
    return path->mPath;
}

// inline, built only by the static initialiser (gOsFileDevice)
inline cFileDevice::cFileDevice() {}

#pragma dont_inline on
