// A game file path "@volume:dir/file": the string after '@' and the volume name up
// to ':' (at least two characters, so a drive letter is no volume), then components separated by '/', "." dropped and
// ".." cancelling the component before it. A volume is mounted on a device and a root path (cFileMount).
#ifndef GAME_CFILEPATH_H
#define GAME_CFILEPATH_H

#include "game/cFxString8.h"
#include "game/cFileDevice.h"
#include "game/cStringTemp.h"

class cFilePath;

class cFilePath {
public:
    cFilePath();
    cFilePath(const cFilePath& other);
    cFilePath& operator=(const cFilePath& other);
    cFilePath(const cFxString8& text);
    cFilePath(const char* text);
    cFilePath& operator=(const char* text);
    cFilePath resolve(const cFxString8& relative) const;
    cFxString8 getVolume() const;
    cFxString8 getLocalPath() const;
    bool getSystemPath(cFileDevice*& device, cFxString8& path) const;
    void set(const cFxString8& text);
    void parse(const cFxString8& text);
    bool skipAt(const cFxString8& text, int& pos) const;
    bool readVolume(const cFxString8& text, cFxString8& volume, int& pos) const;
    int readComponents(const cFxString8& text, cFxString8& rest, int& pos, bool& invalid) const;

  u8 mbValid;      // set when the text parsed
  cFxString8 mPath;   // the normalised path, or the text that did not parse
};

// One entry of the volume table.
class cFileMount {
public:
    cFileMount();
    ~cFileMount();
    cFilePath getRoot() const;

  cStringTemp mName;            // the volume's interned name
  cFileDevice* mpDevice;       // 0 while the entry is free
  cFilePath mRoot;
  int mFlag;
  cFileMount* mpNext;          // the next mount of the list
};

#endif
