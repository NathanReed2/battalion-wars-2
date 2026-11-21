// Bit-packed network stream: a big-endian bit cursor over a byte buffer (KNET's serialiser). The static helpers read and
// write a 64-bit window of two words; the members move the cursor.
#ifndef GAME_CBITSTREAM_H
#define GAME_CBITSTREAM_H

#include "game/gtypes.h"

class cNetAddress;
struct sNetPeer;

class cBitStream {
public:
    cBitStream(void* data, int sizeInBits);
    inline cBitStream(u8*, int);

    static u32 peekBits(const u8* data, u32 sizeInBits, u32 bitPos, u32 numBits);
    static u32 readBE32(const u8* bytes);
    static void pokeBits(u8* data, u32 sizeInBits, u32 bitPos, u32 value, u32 numBits);
    static void writeBE32(u8* bytes, u32 value);
    static u32 bitLength(u32 value);                                    // bits needed for value

    void writeBit(int bit);
    bool readBit();
    f32 readFloat();
    void writeFloat(f32 value);
    f32 readQuantized(f32 min, f32 max, int bits);
    void writeQuantized(f32 value, f32 min, f32 max, int bits);
    int readSigned(int bits);
    void writeSigned(int value, int bits);
    u32 readBits(int bits);
    void writeBits(u32 value, int bits);
    void writeVarUInt(u32 value);
    u32 readVarUInt();
    void writeBitArray(const void* src, u32 numBits);
    void readBitArray(void* dest, u32 numBits);
    void writeAddress(const cNetAddress* address);
    void readAddress(cNetAddress* address);
    void writeHost(const sNetPeer* host);
    void readHost(sNetPeer* host);
    void writeVarSInt(int value);
    int readVarSInt();
    int readRange(int low, int high);
    void writeRange(int value, int low, int high);
    u32 readRangeU(u32 low, u32 high);                                  // unsigned form of readRange
    void writeRangeU(u32 value, u32 low, u32 high);                     // unsigned form of writeRange

  u8* mData;
  u32 mSizeInBits;
  u32 mPosition;                                            // in bits

    // Returns the bits written so far and rewinds.
    int takeBits() {
        int bits = mPosition;
        mPosition = 0;
        return bits;
    }
};

#endif
