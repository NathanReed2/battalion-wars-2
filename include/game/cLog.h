// Log interface. The freelist code reports "Freelist '%s' full!"
// through the active one, gActiveLog.
#ifndef GAME_CLOG_H
#define GAME_CLOG_H

#include "game/gtypes.h"

struct sSlot;

class cFreelist;

class cLog {
public:
    cLog();
    virtual ~cLog();
    virtual int getLevel();
    virtual void print(const char* fmt, ...);
    virtual void printLevel(int level, const char* fmt, ...);
    virtual void flush();
};

extern "C" {
int debugLogEnable();
void freelistChainElements(cFreelist* list);
void wideStrCopy(wchar_t* dst, const wchar_t* src);
void logCreate();
void debugLogShutDown();
void slotChainClearSlots(sSlot* slots);
void slotChainHandOutSteps(sSlot* slots);
f32 parseFloatText(const char* text);
int wideStrcmp(const wchar_t* a, const wchar_t* b);
int wideStrlen(const wchar_t* s);
void stringCopyWideToNarrow(char* dst, const wchar_t* src);  // wide to narrow copy
void wideStrncpy(wchar_t* dst, const wchar_t* src, u32 count);
// freelistTake (takes an element) is declared in cFreelist.h
void freelistReleaseSwapped(void* element, cFreelist* list);
void assertSetHandler(int (*handler)());
void wideStrCat(wchar_t* dst, const wchar_t* src);
int debugLogInit();
void* freelistTake(void* object, int reserve);
}

#endif
