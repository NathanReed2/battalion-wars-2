// KNET's bit stream and the node pool and list under it.
#include "game/net/cBitStream.h"
#include "game/net/cNetPool.h"
#include "game/net/cNodeList.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/cNetAddress.h"
#include "game/net/sNetPeer.h"
#include "game/net/netheap.h"
#include "game/net/libc.h"
#include "game/net/sdk_calls.h"

// ---- bit stream -------------------------------------------------------------------------------------------------

static u8 sBitLengthTable[16] = {0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4};

// reads numBits bits at bitPos through a 64-bit window of two words
u32 cBitStream::peekBits(const u8* data, u32 sizeInBits, u32 bitPos, u32 numBits) {
    u64 word = bitPos >> 5;
    u32 high;
    u32 shift = 64 - (bitPos & 31) - numBits;
    high = readBE32(data + word * 4);
    u32 low = readBE32(data + (word + 1) * 4);
    u64 mask = (((u64)1 << numBits) - 1) << shift;
    // each half masked on its own, the low one also with 0xFFFFFFFF (as pokeBits writes its low half)
    return (u32)((((u64)high << 32 & mask) | ((u64)low & mask & 0xFFFFFFFF)) >> shift);
}

u32 cBitStream::readBE32(const u8* bytes) {
    return ((bytes[0] << 24) | (bytes[1] << 16)) | ((bytes[2] << 8) | bytes[3]);
}

// stores the low numBits bits of value at bitPos
void cBitStream::pokeBits(u8* data, u32 sizeInBits, u32 bitPos, u32 value, u32 numBits) {
    u64 word = bitPos >> 5;
    u8* first;
    u8* second;
    u32 shift = 64 - (bitPos & 31) - numBits;
    u64 bits = (u64)value << shift;
    u32 bitsHigh;
    u64 mask = ~((((u64)1 << numBits) - 1) << shift);
    bitsHigh = (u32)(bits >> 32);
    first = data + word * 4;
    u64 window = (u64)readBE32(first) << 32;
    second = data + (word + 1) * 4;
    u32 oldLow = readBE32(second);
    window &= mask;
    window |= (u64)bitsHigh << 32;
    u32 low = (u32)(((u64)oldLow & mask) & 0xFFFFFFFF);
    low |= (u32)(bits & 0xFFFFFFFF);
    writeBE32(first, (u32)(window >> 32));
    writeBE32(second, low);
}

void cBitStream::writeBE32(u8* bytes, u32 value) {
    bytes[3] = value;
    bytes[2] = value >> 8;
    bytes[1] = value >> 16;
    bytes[0] = value >> 24;
}

// number of bits needed to hold value (0 for 0)
u32 cBitStream::bitLength(u32 value) {
    u32 length = 0;
    if (value >= 0x10000) {
        value >>= 16;
        length = 16;
    }
    if (value >= 0x100) {
        value >>= 8;
        length += 8;
    }
    if (value >= 0x10) {
        value >>= 4;
        length += 4;
    }
    return length + sBitLengthTable[value];
}

void cBitStream::writeBit(int bit) {
    pokeBits(mData, mSizeInBits, mPosition, bit, 1);
    mPosition += 1;
}

bool cBitStream::readBit() {
    bool bit = peekBits(mData, mSizeInBits, mPosition, 1) != 0;
    mPosition += 1;
    return bit;
}

f32 cBitStream::readFloat() {
    union {
        u32 bits;
        f32 value;
    } convert;
    convert.bits = peekBits(mData, mSizeInBits, mPosition, 32);
    mPosition += 32;
    return convert.value;
}

void cBitStream::writeFloat(f32 value) {
    union {
        u32 bits;
        f32 value;
    } convert;
    convert.value = value;
    pokeBits(mData, mSizeInBits, mPosition, convert.bits, 32);
    mPosition += 32;
}

// a float stored as a bits-wide fraction of [min, max]
f32 cBitStream::readQuantized(f32 min, f32 max, int bits) {
    f32 range = max - min;
    f32 steps = (f32)(1 << bits) - 1.0f;
    f32 fraction = (f32)peekBits(mData, mSizeInBits, mPosition, bits) / steps;
    mPosition += bits;
    return min + range * fraction;
}

void cBitStream::writeQuantized(f32 value, f32 min, f32 max, int bits) {
    f32 range = max - min;
    u32 quantized = (u32)(((f32)(1 << bits) - 1.0f) * (value - min) / range);
    pokeBits(mData, mSizeInBits, mPosition, quantized, bits);
    mPosition += bits;
}

// sign bit, then bits - 1 magnitude bits
int cBitStream::readSigned(int bits) {
    int negative = readBit();
    int magnitude = peekBits(mData, mSizeInBits, mPosition, bits - 1);
    mPosition += bits;
    if (negative) {
        return -magnitude;
    }
    return magnitude;
}

void cBitStream::writeSigned(int value, int bits) {
    writeBit((u32)value >> 31);
    u32 magnitude = labs(value);
    pokeBits(mData, mSizeInBits, mPosition, magnitude, bits - 1);
    mPosition += bits;
}

u32 cBitStream::readBits(int bits) {
    u32 value = peekBits(mData, mSizeInBits, mPosition, bits);
    mPosition += bits;
    return value;
}

void cBitStream::writeBits(u32 value, int bits) {
    pokeBits(mData, mSizeInBits, mPosition, value, bits);
    mPosition += bits;
}

// a length in nibbles (3 bits, minus one), then the value
void cBitStream::writeVarUInt(u32 value) {
    u32 nibbles = (bitLength(value) + 3) >> 2;
    if (nibbles == 0) {
        nibbles = 1;
    }
    pokeBits(mData, mSizeInBits, mPosition, nibbles - 1, 3);
    mPosition += 3;
    u32 bits = nibbles * 4;
    pokeBits(mData, mSizeInBits, mPosition, value, bits);
    mPosition += bits;
}

u32 cBitStream::readVarUInt() {
    u32 nibbles = peekBits(mData, mSizeInBits, mPosition, 3) + 1;
    mPosition += 3;
    u32 bits = nibbles * 4;
    u32 value = peekBits(mData, mSizeInBits, mPosition, bits);
    mPosition += bits;
    return value;
}

void cBitStream::writeBitArray(const void* src, u32 numBits) {
    cBitStream source((void*)src, numBits + 64);
    while (numBits >= 32) {
        writeBits(source.readBits(32), 32);
        numBits -= 32;
    }
    if (numBits != 0) {
        writeBits(source.readBits(numBits), numBits);
    }
}

void cBitStream::readBitArray(void* dest, u32 numBits) {
    cBitStream target(dest, numBits + 64);
    while (numBits >= 32) {
        target.writeBits(readBits(32), 32);
        numBits -= 32;
    }
    if (numBits != 0) {
        target.writeBits(readBits(numBits), numBits);
    }
}

void cBitStream::writeAddress(const cNetAddress* address) {
    writeBitArray(address->getFirst(), 32);
    writeBitArray(address->getSecond(), 32);
    writeBits(address->getPort() & 0xFFFF, 16);
    writeBits(address->getSlot() & 0xFFFF, 16);
}

void cBitStream::readAddress(cNetAddress* address) {
    u8 block[8];
    readBitArray(block, 32);
    address->setFirst(block);
    readBitArray(block, 32);
    address->setSecond(block);
    address->setPort(readBits(16) & 0xFFFF);
    address->setSlot(readBits(16) & 0xFFFF);
}

// name (length 0-24, then the characters), address, id
void cBitStream::writeHost(const sNetPeer* host) {
    int length = strlen(host->mName);
    writeRangeU(length, 0, 24);
    writeBitArray(host->mName, length * 8);
    writeAddress(&host->mAddress);
    writeBits(host->mId, 32);
}

void cBitStream::readHost(sNetPeer* host) {
    int length = readRangeU(0, 24);
    readBitArray(host->mName, length * 8);
    host->mName[length] = 0;
    readAddress(&host->mAddress);
    host->mId = readBits(32);
}

// sign bit, then the magnitude
void cBitStream::writeVarSInt(int value) {
    writeBit((u32)value >> 31);
    writeVarUInt(value < 0 ? -value : value);
}

int cBitStream::readVarSInt() {
    int negative = readBit();
    int magnitude = readVarUInt();
    if (negative) {
        return -magnitude;
    }
    return magnitude;
}

// a value in [low, high] as an offset in bitLength(high - low) bits
int cBitStream::readRange(int low, int high) {
    u32 bits = bitLength(high - low);
    u32 offset = peekBits(mData, mSizeInBits, mPosition, bits);
    mPosition += bits;
    return offset + low;
}

void cBitStream::writeRange(int value, int low, int high) {
    u32 bits = bitLength(high - low);
    pokeBits(mData, mSizeInBits, mPosition, value - low, bits);
    mPosition += bits;
}

u32 cBitStream::readRangeU(u32 low, u32 high) {
    u32 bits = bitLength(high - low);
    u32 offset = peekBits(mData, mSizeInBits, mPosition, bits);
    mPosition += bits;
    return offset + low;
}

void cBitStream::writeRangeU(u32 value, u32 low, u32 high) {
    u32 bits = bitLength(high - low);
    pokeBits(mData, mSizeInBits, mPosition, value - low, bits);
    mPosition += bits;
}

// ---- node pool and list -----------------------------------------------------------------------------------------

void* cNetPool::alloc(u32 size) {
    void* block = doAlloc(size);
    if (block) {
        mLiveBlocks++;
    }
    return block;
}

void cNetPool::free(void* block) {
    if (block != 0) {
        mLiveBlocks--;
    } else {
        return;
    }
    doFree(block);
}

cNetPool::cNetPool(u32 size, const char* name, cNetAllocator* parent) : mParent(parent) {
    mHeap = new (parent->alloc(sizeof(cFxMemoryHeapDougLea))) cFxMemoryHeapDougLea;
    mHeap->init(name, parent, size);
}

cNetPool::~cNetPool() {
    mHeap->shutdown();
    mHeap->~cFxMemoryHeapDougLea();
    mParent->free(mHeap, sizeof(cFxMemoryHeapDougLea));
    mHeap = 0;
    mParent = 0;
}

void* cNetPool::doAlloc(u32 size) {
    return mHeap->alloc(size);
}

void cNetPool::doFree(void* block) {
    mHeap->free(block, 0);
}

// gives the heap back its whole region
void cNetPool::reset() {
    sHeapInfo info;
    heapInfoInit(&info);
    mHeap->getInfo(&info);
    mHeap->shutdown();
    mHeap->init(info.name, mParent, info.freeSize + info.usedSize);
    heapInfoDelete(&info, -1);
}

sListNode* cNetPool::allocNode(sListNode* prev, sListNode* next, u32 payloadSize) {
    void* block = alloc(payloadSize + sizeof(sListNode));
    if (!block) {
        return 0;
    }
    return new (block) sListNode(prev, next);
}

cNodeList::cNodeList(cNetPool* pool) {
    mPool = pool;
    mHead = 0;
    mTail = 0;
    mCursor = 0;
    mFree = 0;
    mCount = 0;
}

cNodeList::~cNodeList() {
    clear();
    releaseFree();
}

void cNodeList::clear() {
    mCursor = mHead;
    while (mCursor) {
        sListNode* node = mCursor;
        mCursor = node->next;
        pushFree(node);
    }
    mCount = 0;
    mTail = 0;
    mHead = 0;
    mCursor = 0;
}

int cNodeList::getCount() const {
    return mCount;
}

void* cNodeList::append(u32 payloadSize) {
    sListNode* node = newNode(mTail, 0, payloadSize);
    if (!node) {
        return 0;
    }
    mTail = node;
    if (node->prev) {
        node->prev->next = node;
    }
    if (mCount++ == 0) {
        mHead = mTail;
    }
    return mTail + 1;
}

void cNodeList::removeHead() {
    if (mCursor == mHead) {
        mCursor = 0;
    }
    sListNode* second = mHead->next;
    pushFree(mHead);
    mHead = second;
    if (second) {
        second->prev = 0;
    }
    if (--mCount == 0) {
        mTail = 0;
    }
}

void cNodeList::removeTail() {
    if (mCursor == mTail) {
        mCursor = 0;
    }
    sListNode* previous = mTail->prev;
    pushFree(mTail);
    mTail = previous;
    if (previous) {
        previous->next = 0;
    }
    if (--mCount == 0) {
        mHead = 0;
    }
}

void* cNodeList::removeCursor() {
    sListNode* node = mCursor;
    if (node) {
        sListNode* next = node->next;
        if (node == mHead) {
            removeHead();
            if (next) {
                mCursor = next;
                return next + 1;
            }
            return 0;
        }
        if (node == mTail) {
            removeTail();
            return 0;
        }
        sListNode* previous = node->prev;
        pushFree(node);
        if (next) {
            next->prev = previous;
        }
        if (previous) {
            previous->next = next;
        }
        mCursor = next;
        mCount--;
        return next ? (void*)(next + 1) : 0;
    }
    return 0;
}

int cNodeList::hasCursor() const {
    return mCursor != 0;
}

void cNodeList::freeNodes() {
    releaseFree();
}

void cNodeList::pushFree(sListNode* node) {
    node->next = mFree;
    node->prev = 0;
    mFree = node;
}

sListNode* cNodeList::popFree(sListNode* prev, sListNode* next) {
    sListNode* node = mFree;
    mFree = node->next;
    node->next = next;
    node->prev = prev;
    return node;
}

// returns the free nodes to the pool
void cNodeList::releaseFree() {
    sListNode* node = mFree;
    while (node) {
        sListNode* current = node;
        node = node->next;
        mPool->free(current);
    }
    mFree = 0;
}

sListNode* cNodeList::newNode(sListNode* prev, sListNode* next, u32 payloadSize) {
    if (mFree) {
        return popFree(prev, next);
    }
    return mPool->allocNode(prev, next, payloadSize);
}
