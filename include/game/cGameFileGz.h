// The inflate state of a game file whose name ends in ".gz": zlib's z_stream
// with the file's own flags behind it. A pool hands them out.
#ifndef GAME_CGAMEFILEGZ_H
#define GAME_CGAMEFILEGZ_H

#include "game/gtypes.h"

struct z_stream {
  u8* next_in;
  u32 avail_in;
  u32 total_in;
  u8* next_out;
  u32 avail_out;
  u32 total_out;
  char* msg;
  void* state;
  void* (*zalloc)(void* opaque, u32 items, u32 size);
  void (*zfree)(void* opaque, void* address);
  void* opaque;
  int data_type;
  u32 adler;
  u32 reserved;
};

class cGameFileGz {
public:
  z_stream mStream;
  u8 mFinished;    // inflate has reached the end of the stream
  u8 mInflating;   // inflate is set up: closing the file calls inflateEnd (gInflateEnd)
  u32 mSize;       // unpacked length: gzip "LN" extra field, else the trailer;
                                //   set to total_out when inflate ends
};

#endif
