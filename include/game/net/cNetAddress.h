// A peer's network address: two 4-byte parts and two 16-bit numbers (12 bytes). Copied around by value; the stream
// writes it as 32 + 32 + 16 + 16 bits.
#ifndef GAME_CNETADDRESS_H
#define GAME_CNETADDRESS_H

#include "game/gtypes.h"

class cNetAddress {
public:
  u8 mFirst[4];
  u8 mSecond[4];
  u16 mPort;           // cleared by setFrom() when the first part changes
  u16 mSlot;           // taken from the owner passed to setFrom()

    cNetAddress();                     // empty
    const u8* getFirst() const;

    const u8* getSecond() const;
    void setFirst(const u8* src);
    void setSecond(const u8* src);
    u16 getPort() const;
    void setPort(u16 port);
    u16 getSlot() const;
    void setSlot(u16 slot);
    void setFrom(const cNetAddress* src, const u8* owner);
    bool equals(const cNetAddress* other) const;
    void copy(const cNetAddress* src);
    void assign(const cNetAddress& other);
};

#endif
