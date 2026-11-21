// Root class of the lobby messages; the interface base follows.
// write/read code the object id as [0, 254]; 4 of the 26 message types
// do not call them.
#ifndef GAME_CNETOBJECTMESSAGE_H
#define GAME_CNETOBJECTMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"

extern "C" void msgQueueDispatch(void* ctx, void* msg, int typeId);  // typeId is the key of ctx's handler list
extern int gNetTypeCounter;     // ++ by the first dispatch of each message type

// Abstract root of the messages; the event base (cOrderMessage) derives from it too.
class cNetMessageRoot {
public:
    virtual void dispatch(void* ctx) = 0;
};

class cNetObjectMessage : public cNetMessageRoot {
public:
    virtual void dispatch(void* ctx);       // registers the object under a type id taken from a shared counter
    void write(cBitStream* stream) const;
    void read(cBitStream* stream);

  u8 mObjectId;                // [0, 254]: index into the net object table cNetObjectTable
  u32 mTimeStamp;                  // copied as a word by the receivers' message copies
};

#endif
