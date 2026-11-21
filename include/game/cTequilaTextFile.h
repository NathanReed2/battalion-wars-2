// The file the particle definitions are read from: it opens and closes the engine's text file
// and reads it line by line.
#ifndef GAME_CTEQUILATEXTFILE_H
#define GAME_CTEQUILATEXTFILE_H

#include "game/gtypes.h"

class cTequilaTextFile {
public:
    cTequilaTextFile() {}
    virtual int getStreamSize();
    virtual void readLine(char*, int);                 // reads a line (buffer, size) without its line feed
    virtual void rewind();                           // empty
    virtual int open(const char*);                 // opens the file
    virtual void close();                           // closes it
    u32 mHandle;
};

#endif
