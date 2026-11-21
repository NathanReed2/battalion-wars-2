// cTequilaTextFile, the file reader of the particle definitions (it forwards to the text file calls of the engine's interface),
// and a zero vector.
#include "game/cTequilaTextFile.h"
#include "game/cParticleInterface.h"
#include "game/sVector4.h"

extern "C" unsigned long strlen(const char*);

extern cParticleInterface* gParticleInterface;      // the particle interface

int cTequilaTextFile::open(const char* name) {
    return gParticleInterface->openFile(name);
}

void cTequilaTextFile::close() {
    gParticleInterface->closeFile();
}

void cTequilaTextFile::readLine(char* buffer, int size) {
    gParticleInterface->readLine(buffer, size);
    int length = strlen(buffer);
    if (length != 0) {
        if (buffer[length - 1] == '\n') {
            buffer[length - 1] = 0;
        }
    }
}

void cTequilaTextFile::rewind() {}

int cTequilaTextFile::getStreamSize() {
    return 0;
}

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the unit's static initialiser
