// The functions of fxString.cpp that other files call.
#ifndef GAME_FXSTRING_H
#define GAME_FXSTRING_H

#include "game/gtypes.h"

struct cLevelDescription;

struct cFxStringRep;

class cFileDevice;
class cFxString8;
class cFxStringBuf;

class cFilePath;
class cNetAllocator;
struct cXmlFileStream;

extern "C" {
int streamOpenFile(cXmlFileStream* stream, const cFilePath& path, int mode, int flags, cNetAllocator* heap, int readSize, int writeSize);
int streamRead(cXmlFileStream* stream, void* buffer, int count);
int streamReadInt(cXmlFileStream* stream, bool* failed);
int streamWrite(cXmlFileStream* stream, const void* data, int count);
int streamWriteInt(cXmlFileStream* stream, int value);
int streamWriteU32(cXmlFileStream* stream, u32 value);
u32 streamReadU32(cXmlFileStream* stream, bool* failed);
int fileStreamAttach(cXmlFileStream* stream, cFileDevice* device, int handle, cNetAllocator* heap, int readSize, int writeSize);
int fileStreamDropReadAhead(cXmlFileStream* stream);
int fileStreamFlush(cXmlFileStream* stream);
int fileStreamFlushWrites(cXmlFileStream* stream);
int fileStreamSeekRelative(cXmlFileStream* stream, int delta);
int fxStringBufEndsWith(const cFxStringBuf& string, const u16* suffix, int length);
s64 fxString8ToS64(const cFxString8& string, int* end, int base);
u64 fxString8ToU64(const cFxString8& string, int* end, int base);
void circularListRemoveFirst(void* list, int offset);
void circularListRemoveNode(void*, void* node, int offset);
void singleListInsertAtLink(void*, void** link, void* node, int offset);
void singleListUnlinkAtLink(void*, void** head, int offset);
void** singleListFindLink(void* list, void* node, int offset);
cFxStringBuf fxStringBufSubstring(const cFxStringBuf& source, int start, int end);
void debugPrintDisabled(const char*, ...);
void fxErrorBreak();
void fxSaveSourceLine(int value);  // the error's line
void stringSaveText(const char* text);  // the error's file
int fxString16EndsWith(const cFxStringBuf& string, const cFxStringBuf& suffix);
int circularListCount(void* list, int offset);
int fxString8FindChar(const cFxString8& string, char c, int start);
int fxString8GetLength(const cFxString8& string);
int fxStringLength16(const u16* text);
int fxStringLength8(const char* text);
u32 fxStringRepGetSize(const cFxStringRep* rep);
void fxSetLastError(int code);
void fxString8CopyChars(cFxString8* string, const char* text);
void fxString8CopyChars16(cFxString8* string, const u16* text);
void fxStringBufCopyChars16(cFxStringBuf* string, const u16* text);
void fxStringBufCopyChars8(cFxStringBuf* string, const char* text);
double fxString16ParseDouble(const cFxStringBuf& buffer, int* end);  // the int receives where the digits ended (0: not wanted)
s64 fxString16ParseSigned(const cFxStringBuf& string, int* end, int base);  // the int receives where the digits ended (0: not wanted)
u64 fxString16ParseUnsigned(const cFxStringBuf& string, int* end, int base);  // the last argument is the base, -1 for any
int singlyLinkedListAppend(void* list, void* node, int offset);  // (list, node, offset); returns 1
int singlyLinkedListCount(void* list, int offset);
void circularListUnlinkAll(void* list, int offset);
void singlyLinkedListUnlink(void* list, void* node, int offset);
void* circularListNodeOrNull(void* list, void* node, int offset);  // (list, link, offset)
int fileMountOsVolume();
int fxString8FindText(const cFxString8& string, const char* needle, int start);
cLevelDescription* circularListGetAt(void* list, int index, int offset);  // the node at that position of the list (link offset)
void slistUnlinkAll(void* list, int offset);  // unlinks every node
}

#endif
