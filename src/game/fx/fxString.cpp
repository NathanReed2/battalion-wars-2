// Core library: C string and number helpers on cFxString8 / cFxStringBuf, the "os" volume,
// linked-list helpers and a text file stream.
#include "game/cFxString8Buf.h"
#include "game/cFxStringBuf.h"
#include "game/fxstring_calls.h"
#include "game/net/cNetPool.h"
#include "game/net/placement_new.h"
#include "game/cFilePath.h"
#include "game/cXmlReader.h"
#include "game/cStringTemp.h"
#include "game/cFxStringPool.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"
#include "MSL/errno.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/fxString.h"
#include "game/cFileMount.h"

struct sTextPiece16;
class cFxString16Buf;

extern "C" {
void* memmove(void*, const void*, u32);
void fxString16BufInitWithCapacity(cFxString16Buf*, int);
void fxString16BufDelete(cFxString16Buf*, int);                        // destructor

void fxString16BufInitFromRange(sTextPiece16*, const u16*, int, int);
}

// The 16-bit counterpart of cFxString8Buf: a handle that owns its characters
class cFxString16Buf {
public:
    explicit cFxString16Buf(int capacity) { fxString16BufInitWithCapacity(this, capacity); }
    ~cFxString16Buf() { fxString16BufDelete(this, -1); }

    u16* chars() const { return mpRep ? mpRep->mpChars : fxEmptyString16(); }

  cFxStringRep* mpRep;
};

// The length of a string: the size word is read out of line
static inline int lengthOf(const cFxString8& string) {
    return string.mpRep ? fxStringRepGetSize(string.mpRep) - 1 : 0;
}

static inline int lengthOf(const cFxStringBuf& string) {
    return string.mpRep ? (fxStringRepGetSize(string.mpRep) >> 1) - 1 : 0;
}

// Locks the string pool for the time a temporary text is built
struct sFxStringPoolLock {
    sFxStringPoolLock(int size, int a, int b) {
        fxStringLockPool(size, a, b);
    }
    ~sFxStringPoolLock() {
        fxStringUnlockPool();
    }
};

// Temporary 8-bit and 16-bit text pieces, destroyed through the buffer destructors
struct sTextPiece {
    ~sTextPiece() {
        __dt__13cFxString8BufFv(reinterpret_cast<cFxString8Buf*>(this), -1);
    }

    cFxStringRep* mpRep;
};

struct sTextPiece16 {
    ~sTextPiece16() {
        fxString16BufDelete(reinterpret_cast<cFxString16Buf*>(this), -1);
    }

    cFxStringRep* mpRep;
};

// C strings

int gFxLastError;                       // error code
int gFxSourceLine;
char gErrorSourceFile[0x100];

extern "C" void fxSaveSourceLine(int value) {
    gFxSourceLine = value;
}

extern "C" void stringSaveText(const char* text) {
    strncpy(gErrorSourceFile, text, 0x100);
    gErrorSourceFile[0xFF] = 0;
}

extern "C" void fxSetLastError(int code) {
    gFxLastError = code;
}

extern "C" void debugPrintDisabled(const char*, ...) {}

extern "C" void fxErrorBreak() {}

extern "C" int fxStringLength8(const char* text) {
    int length = 0;
    while (*text) {
        ++length;
        ++text;
    }
    return length;
}

extern "C" int fxStringLength16(const u16* text) {
    int length = 0;
    while (text[length]) {
        ++length;
    }
    return length;
}

// (length: characters of the text to look at, -1 for all)
extern "C" int stringFindSubstring(const char* text, const char* needle, int start, int length) {
    if (length == -1) {
        length = fxStringLength8(text);
    }
    for (int i = start; i < length; ++i) {
        if (needle[0] == text[i]) {
            bool found = true;
            int matched = 1;
            while (needle[matched]) {
                if (text[i + matched] != needle[matched]) {
                    found = false;
                    break;
                }
                ++matched;
            }
            if (found) {
                return i;
            }
        }
    }
    return -1;
}

extern "C" int stringFindChar(const char* text, char c, int start, int length) {
    if (length == -1) {
        length = fxStringLength8(text);
    }
    for (int i = start; i < length; ++i) {
        if (c == text[i]) {
            return i;
        }
    }
    return -1;
}

extern "C" void fxString8BufInitFromRange(cFxString8Buf* buffer, const char* text, int start, int end) {
    if (end == -1) {
        end = fxStringLength8(text);
    }
    fxString8BufInitFromChars(buffer, text + start, end - start);
}

extern "C" void fxString16BufInitFromRange(sTextPiece16* piece, const u16* text, int start, int length) {
    if (length == -1) {
        length = fxStringLength16(text);
    }
    fxString16BufInitFromChars(reinterpret_cast<cFxStringBuf*>(piece), text + start, length - start);
}

extern "C" int stringCompareThreeWay(const char* a, const char* b, int less, int greater, int equal, int lengthA, int lengthB) {
    if (lengthA == -1) {
        lengthA = fxStringLength8(a);
    }
    if (lengthB == -1) {
        lengthB = fxStringLength8(b);
    }
    for (int i = 0;;) {
        if (i == lengthA && i == lengthB) {
            return equal;
        }
        if (i == lengthA) {
            return less;
        }
        if (i == lengthB) {
            return greater;
        }
        if (*a < *b) {
            return less;
        }
        if (*a > *b) {
            return greater;
        }
        ++i;
        ++a;
        ++b;
    }
}

extern "C" int string16CompareThreeWay(const u16* a, const u16* b, int less, int greater, int equal, int lengthA, int lengthB) {
    if (lengthA == -1) {
        lengthA = fxStringLength16(a);
    }
    if (lengthB == -1) {
        lengthB = fxStringLength16(b);
    }
    for (int i = 0;; ++i) {
        if (i == lengthA && i == lengthB) {
            return equal;
        }
        if (i == lengthA) {
            return less;
        }
        if (i == lengthB) {
            return greater;
        }
        if (a[i] < b[i]) {
            return less;
        }
        if (a[i] > b[i]) {
            return greater;
        }
    }
}

extern "C" void fxString8BufConcat(cFxString8Buf* self, const cFxString8* a, const cFxString8* b) {
    int lengthA = lengthOf(*a);
    int lengthB = lengthOf(*b);
    int total = lengthA + lengthB;
    fxString8BufInitWithCapacity(self, total);
    for (u32 i = 0; i != lengthA; ++i) {
        char c = a->chars()[i];
        char* dst = const_cast<char*>(self->chars());
        dst[i] = c;
    }
    char c;
    for (u32 i = 0; i != lengthB; ++i) {
        c = b->chars()[i];
        char* dst = const_cast<char*>(self->chars());
        int index = i + lengthA;
        dst[index] = c;
    }
    const_cast<char*>(self->chars())[total] = 0;
}

extern "C" u32 fxStringRepGetSize(const cFxStringRep* rep) {
    return ((u32*)rep->mpChars)[-1];
}

// the result is returned through the hidden pointer, as a string handle
extern "C" cFxString16Buf fxString16BufConcat(const cFxStringBuf& a, const cFxStringBuf& b) {
    int lengthA = lengthOf(a);
    int lengthB = lengthOf(b);
    int total = lengthA + lengthB;
    cFxString16Buf result(total);
    for (u32 i = 0; i != lengthA; ++i) {
        result.chars()[i] = a.chars()[i];
    }
    for (u32 i = 0; i != lengthB; ++i) {
        u16 c = b.chars()[i];
        u16* dst = result.chars();
        int index = i + lengthA;
        dst[index] = c;
    }
    result.chars()[total] = 0;
    return result;
}

static inline void putChar(cFxString8Buf* buffer, char c, int index) {
    const_cast<char*>(buffer->chars())[index] = c;
}

extern "C" void fxString8BufAppend(cFxString8Buf* buffer, const char* text, int count) {
    cFxString8Counted* self = static_cast<cFxString8Counted*>(buffer);
    int capacity = lengthOf(buffer->string());
    int needed = count + self->mLength;
    if (needed > capacity) {
        fxString8BufGrow(self, needed * 2);
    }
    for (int i = 0; i != count; ++i, ++text) {
        putChar(self, *text, i + self->mLength);
    }
    putChar(self, 0, count + self->mLength);
    self->mLength += count;
}

extern "C" double fxString8ToDouble(const cFxString8& string, int* end) {
    char* stop;
    double value = strtod(string.chars(), &stop);
    if (end) {
        *end = stop - string.chars();
    }
    return value;
}

extern "C" double fxString16ParseDouble(const cFxStringBuf& buffer, int* end) {
    cFxString8 narrow(buffer);
    return fxString8ToDouble(narrow, end);
}

extern "C" int fxString8GetLength(const cFxString8& string) {
    return lengthOf(string);
}

extern "C" int fxString8EndsWith(const cFxString8& string, const char* suffix, int length) {
    if (length <= lengthOf(string)) {
        int size = lengthOf(string);
        return stringCompareThreeWay(string.chars() + size - length, suffix, 0, 0, 1, length, length);
    }
    return 0;
}

extern "C" int fxString8FindText(const cFxString8& string, const char* needle, int start) {
    return stringFindSubstring(string.chars(), needle, start, lengthOf(string));
}

extern "C" int fxString8FindChar(const cFxString8& string, char c, int start) {
    return stringFindChar(string.chars(), c, start, lengthOf(string));
}

extern "C" cFxString8 fxString8Substring(const cFxString8Buf& source, int start, int end) {
    sFxStringPoolLock lock(end == -1 ? lengthOf(source.string()) : end - start, 1, 3);
    sTextPiece piece;
    fxString8BufInitFromRange(reinterpret_cast<cFxString8Buf*>(&piece), source.chars(), start, end);
    return cFxString8(reinterpret_cast<const cFxString8Buf&>(piece));
}

extern "C" s64 fxString8ToS64(const cFxString8& string, int* end, int base) {
    if (lengthOf(string) != 0 && string.chars()[0] == '-') {
        cFxString8 rest = fxString8Substring(reinterpret_cast<const cFxString8Buf&>(string), 1, -1);
        return -(s64)fxString8ToU64(rest, end, base);
    }
    return fxString8ToU64(string, end, base);
}

extern "C" u64 fxString8ToU64(const cFxString8& string, int* end, int base) {
    int i = 0;
    const char* text = string.chars();
    if (base == -1) {
        if (lengthOf(string) != 0 && text[0] == '0') {
            i++;
            if (lengthOf(string) != i && (text[1] == 'x' || text[1] == 'X')) {
                base = 16;
                i++;
            } else if (lengthOf(string) != i && (text[1] == 'b' || text[1] == 'B')) {
                base = 2;
                i++;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    }
    u64 value = 0;
    while (i != lengthOf(string)) {
        char c = text[i];
        u64 digit;
        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'z') {
            digit = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'Z') {
            digit = c - 'A' + 10;
        } else {
            break;
        }
        if (!(digit < base)) {
            break;
        }
        ++i;
        value = value * base + digit;
    }
    if (end) {
        *end = i;
    }
    return value;
}

extern "C" void fxString8CopyChars(cFxString8* string, const char* text) {
    char* p;
    const char* source;
    int i;
    char* destination;
    destination = const_cast<char*>(string->chars());
    source = text;
    i = 0;
    p = destination;
    while (i != lengthOf(*string)) {
        *p = *source;
        ++i;
        ++source;
        ++p;
    }
    destination[i] = 0;
}

extern "C" void fxString8CopyChars16(cFxString8* string, const u16* text) {
    char* p;
    int i;
    char* destination = const_cast<char*>(string->chars());
    i = 0;
    p = destination;
    while (i != lengthOf(*string)) {
        *p = text[i];
        ++i;
        ++p;
    }
    destination[i] = 0;
}

// the string ends with the other (16-bit)
extern "C" int fxString16EndsWith(const cFxStringBuf& string, const cFxStringBuf& suffix) {
    return fxStringBufEndsWith(string, suffix.chars(), lengthOf(suffix));
}

extern "C" int fxStringBufEndsWith(const cFxStringBuf& string, const u16* suffix, int length) {
    if (length <= lengthOf(string)) {
        return string16CompareThreeWay(string.chars() + lengthOf(string) - length, suffix, 0, 0, 1, length, length);
    }
    return 0;
}

extern "C" cFxStringBuf fxStringBufSubstring(const cFxStringBuf& source, int start, int end) {
    sFxStringPoolLock lock(end == -1 ? lengthOf(source) : end - start, 2, 3);
    sTextPiece16 piece;
    fxString16BufInitFromRange(&piece, source.chars(), start, end);
    return cFxStringBuf(reinterpret_cast<const cFxString&>(piece));
}

// The loop runs to `!= length`; the terminator goes at the counter's end value
extern "C" cFxStringBuf fxStringBufToLower(const cFxString& string) {
    const cFxStringBuf& source = asBuffer(string);
    int length = lengthOf(source);
    cFxString16Buf lower(length);
    int i;
    for (i = 0; i != length; ++i) {
        u16 c = source.chars()[i];
        if (c >= 'A' && c <= 'Z') {
            lower.chars()[i] = c + 0x20;
        } else {
            lower.chars()[i] = c;
        }
    }
    lower.chars()[i] = 0;
    return cFxStringBuf(reinterpret_cast<const cFxString&>(lower));
}

extern "C" s64 fxString16ParseSigned(const cFxStringBuf& string, int* end, int base) {
    if (lengthOf(string) != 0 && string.chars()[0] == '-') {
        cFxStringBuf rest = fxStringBufSubstring(string, 1, -1);
        return -(s64)fxString16ParseUnsigned(rest, end, base);
    }
    return fxString16ParseUnsigned(string, end, base);
}

extern "C" u64 fxString16ParseUnsigned(const cFxStringBuf& string, int* end, int base) {
    int i = 0;
    const u16* text = string.chars();
    if (base == -1) {
        if (lengthOf(string) != 0 && text[0] == '0') {
            i++;
            if (lengthOf(string) != i && (text[1] == 'x' || text[1] == 'X')) {
                base = 16;
                i++;
            } else if (lengthOf(string) != i && (text[1] == 'b' || text[1] == 'B')) {
                base = 2;
                i++;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    }
    u64 value = 0;
    while (i != lengthOf(string)) {
        u16 c = text[i];
        u64 digit;
        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'z') {
            digit = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'Z') {
            digit = c - 'A' + 10;
        } else {
            break;
        }
        if (!(digit < base)) {
            break;
        }
        ++i;
        value = value * base + digit;
    }
    if (end) {
        *end = i;
    }
    return value;
}

extern "C" void fxStringBufCopyChars8(cFxStringBuf* string, const char* text) {
    const char* source;
    int i;
    u16* destination = const_cast<u16*>(string->chars());
    i = 0;
    source = text;
    while (i != lengthOf(*string)) {
        destination[i] = *source;
        ++i;
        ++source;
    }
    destination[i] = 0;
}

extern "C" void fxStringBufCopyChars16(cFxStringBuf* string, const u16* text) {
    int i;
    u16* destination = const_cast<u16*>(string->chars());
    i = 0;
    while (i != lengthOf(*string)) {
        destination[i] = text[i];
        ++i;
    }
    destination[i] = 0;
}

class cLevelDescription;

extern cFileDevice gOsFileDevice;        // the device mounted as "os" (cFileDevice)

// text file stream

extern cFileMount gOsFileMount;         // the "os" volume
u8 gOsVolumeMounted;                        // set while fileMountOsVolume runs

extern "C" int fileMountOsVolume() {
    gOsVolumeMounted = 1;
    cStringTemp name("os");
    cFilePath root("@os:");
    return fileMountAdd(&gOsFileMount, name, &gOsFileDevice, root, 0);
}

cXmlFileStream::cXmlFileStream() {
    mpDevice = 0;
    mHandle = -1;
    mpHeap = 0;
    mpReadBuffer = 0;
    mpReadCursor = 0;
    mReadBufferSize = 0;
    mReadAvailable = 0;
    mPending = 0;
    mpWriteBuffer = 0;
    mWriteBufferSize = 0;
    mWriteCount = 0;
}

cXmlFileStream::~cXmlFileStream() {
    close();
}

extern "C" int streamOpenFile(cXmlFileStream* stream, const cFilePath& path, int mode, int flags, cNetAllocator* heap,
                           int readSize, int writeSize) {
    stream->close();
    cFileDevice* device;
    cFxString8 systemPath;
    if (path.getSystemPath(device, systemPath)) {
        int handle;
        if (device->open(&handle, systemPath, mode, flags)) {
            return fileStreamAttach(stream, device, handle, heap, readSize, writeSize);
        }
        stream->close();
    }
    return 0;
}

extern "C" int fileStreamAttach(cXmlFileStream* stream, cFileDevice* device, int handle, cNetAllocator* heap,
                           int readSize, int writeSize) {
    stream->close();
    stream->mpDevice = device;
    stream->mHandle = handle;
    stream->mpHeap = heap;
    if (heap != 0) {
        stream->mReadBufferSize = readSize;
        stream->mpReadBuffer = heap->alloc(readSize);
        if (stream->mpReadBuffer != 0) {
            stream->mWriteBufferSize = writeSize;
            stream->mpWriteBuffer = stream->mpHeap->alloc(writeSize);
            if (stream->mpWriteBuffer != 0) {
                return 1;
            }
        }
    } else {
        return 1;
    }
    stream->close();
    return 0;
}

// flushes, closes the file and gives the buffers back
void cXmlFileStream::close() {
    if (mpDevice != 0) {
        fileStreamFlush(this);
        mpDevice->close(mHandle);
    }
    if (mpReadBuffer != 0) {
        mpHeap->free(mpReadBuffer, mReadBufferSize);
    }
    if (mpWriteBuffer != 0) {
        mpHeap->free(mpWriteBuffer, mWriteBufferSize);
    }
    mpDevice = 0;
    mHandle = -1;
    mpHeap = 0;
    mpReadBuffer = 0;
    mpReadCursor = 0;
    mReadBufferSize = 0;
    mReadAvailable = 0;
    mpWriteBuffer = 0;
    mWriteBufferSize = 0;
    mWriteCount = 0;
}

extern "C" int streamRead(cXmlFileStream* stream, void* buffer, int count) {
    int total = 0;
    while (count != 0) {
        if (stream->mPending != 0) {
            int n = count > stream->mPending ? stream->mPending : count;
            memcpy(buffer, stream->mReadAhead, n);
            memmove(stream->mReadAhead, stream->mReadAhead + n, 8 - n);
            buffer = (char*)buffer + n;
            count -= n;
            total += n;
            stream->mPending -= n;
        } else if (stream->mReadAvailable != 0) {
            int n = count > stream->mReadAvailable ? stream->mReadAvailable : count;
            memcpy(buffer, stream->mpReadCursor, n);
            buffer = (char*)buffer + n;
            count -= n;
            total += n;
            stream->mpReadCursor += n;
            stream->mReadAvailable -= n;
        } else if (count > stream->mReadBufferSize) {
            int got = stream->mpDevice->read(stream->mHandle, buffer, count);
            if (got >= 0) {
                total += got;
                return total;
            }
            return -1;
        } else {
            stream->mpReadCursor = (u8*)stream->mpReadBuffer;
            int got = stream->mpDevice->read(stream->mHandle, stream->mpReadBuffer, stream->mReadBufferSize);
            if (got == 0) {
                return total;
            }
            if (got > 0) {
                stream->mReadAvailable = got;
            } else {
                return -1;
            }
        }
    }
    return total;
}

extern "C" int streamWrite(cXmlFileStream* stream, const void* data, int count) {
    int total;
    stream->mReadAvailable = 0;
    if (!fileStreamDropReadAhead(stream)) {
        return 0;
    }
    total = 0;
    const char* in = (const char*)data;
    while (count != 0) {
        if (stream->mWriteCount + count <= stream->mWriteBufferSize) {
            memcpy((char*)stream->mpWriteBuffer + stream->mWriteCount, in, count);
            total += count;
            in += count;
            stream->mWriteCount += count;
            count = 0;
        } else {
            if (!fileStreamFlushWrites(stream)) {
                return -1;
            }
            if (count > stream->mWriteBufferSize) {
                int written = stream->mpDevice->write(stream->mHandle, in, count);
                if (written == count) {
                    total += count;
                    in += count;
                    count = 0;
                } else {
                    return -1;
                }
            }
        }
    }
    return total;
}

extern "C" int fileStreamFlush(cXmlFileStream* stream) {
    stream->mReadAvailable = 0;
    if (fileStreamDropReadAhead(stream) && fileStreamFlushWrites(stream) && stream->mpWriteBuffer != 0) {
        return stream->mpDevice->flush(stream->mHandle);
    }
    return 0;
}

extern "C" int fileStreamSeekRelative(cXmlFileStream* stream, int delta) {
    stream->mReadAvailable = 0;
    if (fileStreamFlushWrites(stream)) {
        return stream->mpDevice->seekBy(stream->mHandle, delta - stream->mPending);
    }
    return 0;
}

extern "C" int fileStreamFlushWrites(cXmlFileStream* stream) {
    if (stream->mWriteCount != 0) {
        int written = stream->mpDevice->write(stream->mHandle, stream->mpWriteBuffer, stream->mWriteCount);
        if (written == stream->mWriteCount) {
            stream->mWriteCount = 0;
            return 1;
        }
        return 0;
    }
    return 1;
}

extern "C" int fileStreamDropReadAhead(cXmlFileStream* stream) {
    if (stream->mPending != 0) {
        if (!fileStreamSeekRelative(stream, -stream->mPending)) {
            return 0;
        }
        stream->mPending = 0;
    }
    return 1;
}

extern "C" int streamReadInt(cXmlFileStream* stream, bool* failed) {
    int value;
    *failed = (streamRead(stream, &value, 4) != 4) | *failed;
    return value;
}

extern "C" u32 streamReadU32(cXmlFileStream* stream, bool* failed) {
    u32 value;
    *failed = (streamRead(stream, &value, 4) != 4) | *failed;
    return value;
}

extern "C" int streamWriteInt(cXmlFileStream* stream, int value) {
    return streamWrite(stream, &value, 4) == 4;
}

extern "C" int streamWriteU32(cXmlFileStream* stream, u32 value) {
    return streamWrite(stream, &value, 4) == 4;
}

// intrusive lists: the head word holds the first node, the link of a node is at the given offset
// (circular lists: the head sits where a link would, so the last link leads back to the head minus the offset)

extern "C" int circularListCount(void* list, int offset) {
    int count = 0;
    for (void* node = circularListNodeOrNull(list, *(void**)list, offset); node != 0;
         node = circularListNodeOrNull(list, *(void**)((char*)node + offset), offset)) {
        ++count;
    }
    return count;
}

extern "C" void* circularListNodeOrNull(void* list, void* node, int offset) {
    if ((char*)node + offset == list) {
        return 0;
    }
    return node;
}

extern "C" cLevelDescription* circularListGetAt(void* list, int index, int offset) {
    void* node = circularListNodeOrNull(list, *(void**)list, offset);
    for (int i = 0; i != index; ++i) {
        node = circularListNodeOrNull(list, *(void**)((char*)node + offset), offset);
    }
    return (cLevelDescription*)node;
}

extern "C" void circularListRemoveFirst(void* list, int offset) {
    if (*(char**)list != (char*)list - offset) {
        void* node = circularListNodeOrNull(list, *(void**)list, offset);
        circularListRemoveNode(list, node, offset);
    }
}

extern "C" void circularListRemoveNode(void*, void* node, int offset) {
    char* link = (char*)node + offset;
    void* next = *(void**)link;
    void* previous = ((void**)link)[1];
    *(void**)((char*)previous + offset) = next;
    ((void**)((char*)next + offset))[1] = ((void**)link)[1];
    *(void**)link = 0;
    ((void**)link)[1] = 0;
}

extern "C" void circularListUnlinkAll(void* list, int offset) {
    char* end = (char*)list - offset;
    while (*(char**)list != end) {
        circularListRemoveFirst(list, offset);
    }
}

extern "C" int singlyLinkedListCount(void* list, int offset) {
    void* node = *(void**)list;
    int count = 0;
    while (node != 0) {
        node = *(void**)((char*)node + offset);
        ++count;
    }
    return count;
}

extern "C" void singleListUnlinkAtLink(void*, void** head, int offset) {
    void* first = *head;
    *head = *(void**)((char*)first + offset);
    *(void**)((char*)first + offset) = 0;
}

// unlinks the node from a singly linked list
extern "C" void singlyLinkedListUnlink(void* list, void* node, int offset) {
    singleListUnlinkAtLink(list, (void**)singleListFindLink(list, node, offset), offset);
}

extern "C" void slistUnlinkAll(void* list, int offset) {
    while (*(void**)list != 0) {
        if (*(void**)list != 0) {
            singleListUnlinkAtLink(list, (void**)list, offset);
        }
    }
}

// appends the node to a singly linked list
extern "C" int singlyLinkedListAppend(void* list, void* node, int offset) {
    singleListInsertAtLink(list, singleListFindLink(list, 0, offset), node, offset);
    return 1;
}

extern "C" void singleListInsertAtLink(void*, void** link, void* node, int offset) {
    *(void**)((char*)node + offset) = *link;
    *link = node;
}

extern "C" void** singleListFindLink(void* list, void* node, int offset) {
    void** link = (void**)list;
    void* current = *link;
    while (current != node) {
        link = (void**)((char*)current + offset);
        current = *link;
    }
    return link;
}
