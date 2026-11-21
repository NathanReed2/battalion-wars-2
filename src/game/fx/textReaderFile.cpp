// Opening a text file into a reader (cXmlReader, the XML-like markup reader), and a static Doug Lea heap that nothing
// names (its constructor runs at start-up).
#include "game/cXmlReader.h"
#include "game/cFilePath.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/fxString.h"

static bool sUsed;

extern "C" int textReaderOpenFile(cXmlReader* reader, const char* path) {
    if (!sUsed) {
        sUsed = true;
    }
    int ok = streamOpenFile(&reader->mStream, cFilePath(path), 1, 0, 0, 0x1000, 0x1000);
    if (ok) {
        u8* mark = &reader->mParser.mBuffer[0x3D];      // the bytes go to the end of the parser's buffer
        reader->mParser.mBufferLength = 0x40;
        reader->mParser.mBufferPos = 0x3D;
        streamRead(&reader->mStream, mark, 3);
        if (mark[0] == 0xEF && mark[1] == 0xBB && mark[2] == 0xBF) {
            reader->mParser.mBufferPos = 0x40;
            reader->mParser.mBufferLength = 0;
        }
        reader->mParser.open((int)&reader->mStream);
    }
    return ok;
}

static cFxMemoryHeapDougLea sDougLeaHeap;
