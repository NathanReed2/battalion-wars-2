#line 1
#ifndef _REVOLUTION_DVD_INTERNAL_H_
#define _REVOLUTION_DVD_INTERNAL_H_

#include <revolution/OS.h>
#include <revolution/DVD.h>

#ifdef __cplusplus
extern "C" {
#endif

// DVD
DVDCommandChecker __DVDSetOptionalCommandChecker(DVDCommandChecker func);
void __DVDSetImmCommand(u32 command);
void __DVDAudioBufferConfig(DVDCommandBlock* block, u32 enable, u32 size, DVDCBCallback callback);

// DVD ERROR

BOOL __DVDCheckDevice(void);

// DVD FATAL

// DVD FS

// DVD BROADWAY

// DVD QUEUE

int __DVDIsBlockInWaitingQueue(DVDCommandBlock* block);

#ifdef __cplusplus
}
#endif

#endif // _REVOLUTION_DVD_INTERNAL_H_
