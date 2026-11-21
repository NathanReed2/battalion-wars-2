#line 1
#ifndef _REVOLUTION_OS_INTERNAL_H_
#define _REVOLUTION_OS_INTERNAL_H_

#include <revolution/OS.h>
#include <revolution/ESP.h>

#ifdef __cplusplus
extern "C" {
#endif

// OS
extern char* __OSExceptionNames[17]; // D ONLY

u32 __OSIsDebuggerPresent(void);

// OSAlarm

void __OSCancelInternalAlarms(void* userdata);

// OSAlloc

// OSAudioSystem

// OSCache

// OSContext

// OSError

// OSExec

void __OSSetExecParams(const OSExecParams* params, OSExecParams* addr);
void __OSBootDolSimple(u32 doloffset, u32 restartCode, void* regionStart, void* regionEnd, BOOL argsUseDefault, s32 argc, char** argv);
void __OSBootDol(u32 doloffset, u32 restartCode, const char** argv);

extern u32 __OSNextPartitionType;

// OSInterrupt

extern u64 __OSSpuriousInterrupts; // D ONLY
extern char* __OSInterruptNames[33]; // D ONLY
extern char* __OSPIErrors[8]; // D ONLY

// OSIpc

// OSLaunch
void __OSRelaunchTitle(void);

// OSMemory

void __OSRestoreCodeExecOnMEM1(u32 key);

// OSMutex

int __OSCheckDeadLock(OSThread* thread);
int __OSCheckMutexes(OSThread* thread);

// OSNet

// OSPlayTime
void __OSInitPlayTime(void);

BOOL __OSWriteExpiredFlagIfSet(void);

// OSPlayRecord

// OSReset

void __OSReturnToMenuForError(void);
void __OSHotResetForError(void);

// OSRtc
int __OSGetRTC(u32* rtc);
int __OSSetRTC(u32 rtc);

OSSram* __OSLockSram(void);

int __OSUnlockSram(BOOL commit);

int __OSCheckSram(void);

int __OSReadROMAsync(void* buffer, s32 length, s32 offset, void (*callback)());
u8 __OSGetBootMode(void);
void __OSSetBootMode(u8 ntd);

// OSSync
extern void __OSSystemCallVectorStart();
extern void __OSSystemCallVectorEnd();

// OSStateTM

BOOL __OSWriteExpiredFlag(void);

// OSThread

// OSTime
void __OSSetTime(OSTime time);

void __OSSetTick(__REGISTER OSTick newTicks);

// ppc_eabi_init

// start

__declspec(section ".init") void __start(void);

__declspec(section ".init") extern void __start(void);
__declspec(section ".init") void __copy_rom_section(void* dst, const void* src, u32 size);
__declspec(section ".init") void __init_bss_section(void* dst, u32 size);
__declspec(section ".init") extern void __init_registers(void);
__declspec(section ".init") extern void __init_data(void);

// time.dolphin
OSTime __get_clock(void);
u32 __get_time(void);
int __to_gm_time(void);

#ifdef __cplusplus
}
#endif

#endif // _REVOLUTION_OS_INTERNAL_H_
