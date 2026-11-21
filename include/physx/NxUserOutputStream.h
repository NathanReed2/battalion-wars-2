// NxUserOutputStream: the message sink the foundation reports through. The foundation sends code 0x6B to
// reportAssertViolation and acts on its answer, code 0xD0 to print, every other code to reportError with the
// code, the formatted text, the file and the line.
#ifndef PHYSX_NXUSEROUTPUTSTREAM_H
#define PHYSX_NXUSEROUTPUTSTREAM_H

#include "physx/px_types.h"

class NxUserOutputStream {
public:
    virtual void reportError(int, const char*, const char*, int) = 0;  // code, message, file, line
    virtual int reportAssertViolation(char*, char*, int) = 0;  // answer 1 / 2 / other
    virtual void print(const char*) = 0;
};

#endif
