// The game-file layer's functions and globals as other files call them, declarations only.
// A handle is the file object's address halved; a negative handle is none.
#ifndef GAME_GAMEFILE_CALLS_H
#define GAME_GAMEFILE_CALLS_H

#include "game/gtypes.h"

class cGameFile;
class cStreamingBufferAllocation;
struct cChunkHeader;
struct z_stream;

extern int (*gInflateInit2)(z_stream*, int, const char*, int);  // inflateInit2_, from the zlib module
extern int (*gInflateEnd)(z_stream*);                           // inflateEnd
extern int (*gInflate)(z_stream*, int);                         // inflate

// read table and streaming buffer
void setFileReadHook(bool (*)(const char*, u32));               // hook told of the reads the table did not predict
void waitForFileThread();                                       // waits (up to 60 frames) for the file thread to go idle
void cancelStreamingRequests();                                 // drops every request

#endif
