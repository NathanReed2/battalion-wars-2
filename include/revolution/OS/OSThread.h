#line 1
#ifndef RVL_SDK_OS_THREAD_H
#define RVL_SDK_OS_THREAD_H
#include <types.h>

#include <revolution/OS/OSContext.h>
#ifdef __cplusplus
extern "C" {
#endif

#define OS_PRIORITY_MIN 0
#define OS_PRIORITY_MAX 31

#define OS_THREAD_STACK_MAGIC 0xDEADBABE

typedef enum {
    OS_THREAD_STATE_EXITED = 0,
    OS_THREAD_STATE_READY = 1,
    OS_THREAD_STATE_RUNNING = 2,
    OS_THREAD_STATE_SLEEPING = 4,
    OS_THREAD_STATE_MORIBUND = 8
} OSThreadState;

typedef enum { OS_THREAD_DETACHED = (1 << 0) } OSThreadFlag;

typedef struct OSThreadQueue {
    struct OSThread* head; // at 0x0
    struct OSThread* tail; // at 0x4
} OSThreadQueue;

typedef struct OSMutexQueue {
    struct OSMutex* head; // at 0x0
    struct OSMutex* tail; // at 0x4
} OSMutexQueue;

/* The SDK's names next to the short ones, through anonymous unions; same offsets. */
typedef struct OSThreadLink {
    struct OSThread* next; // at 0x0
    struct OSThread* prev; // at 0x4
} OSThreadLink;

typedef struct OSMutexLink {
    struct OSMutex* next; // at 0x0
    struct OSMutex* prev; // at 0x4
} OSMutexLink;

typedef s32 OSPriority;

typedef struct OSThread {
    OSContext context;
    u16 state;                                                  // at 0x2C8
    union { u16 flags; u16 attr; };                             // at 0x2CA
    s32 suspend;                                                // at 0x2CC
    s32 priority;                                               // at 0x2D0
    s32 base;                                                   // at 0x2D4
    union { u32 val; void* value; };                            // at 0x2D8
    OSThreadQueue* queue;                                       // at 0x2DC
    union {
        struct {
            struct OSThread* next; // at 0x2E0
            struct OSThread* prev; // at 0x2E4
        };
        OSThreadLink link;
    };                                                          // at 0x2E0
    union { OSThreadQueue joinQueue; OSThreadQueue queueJoin; }; // at 0x2E8
    struct OSMutex* mutex;                                       // at 0x2F0
    union { OSMutexQueue mutexQueue; OSMutexQueue queueMutex; }; // at 0x2F4
    union {
        struct {
            struct OSThread* nextActive; // at 0x2FC
            struct OSThread* prevActive; // at 0x300
        };
        OSThreadLink linkActive;
    };                                                           // at 0x2FC
    union { u32* stackBegin; u8* stackBase; };                   // at 0x304
    u32* stackEnd;                                               // at 0x308
    s32 error;                                                   // at 0x30C
    void* specific[2];                                           // at 0x310
} OSThread;

typedef void (*OSSwitchThreadCallback)(OSThread* currThread,
                                       OSThread* newThread);
typedef void* (*OSThreadFunc)(void* arg);

OSSwitchThreadCallback
OSSetSwitchThreadCallback(OSSwitchThreadCallback callback);
void __OSThreadInit(void);
void OSSetCurrentThread(OSThread* thread);
void OSInitMutexQueue(OSMutexQueue* queue);
void OSInitThreadQueue(OSThreadQueue* queue);
OSThread* OSGetCurrentThread(void);
BOOL OSIsThreadTerminated(OSThread* thread);
s32 OSDisableScheduler(void);
s32 OSEnableScheduler(void);
s32 __OSGetEffectivePriority(OSThread* thread);
void __OSPromoteThread(OSThread* thread, s32 prio);
void __OSReschedule(void);
void OSYieldThread(void);
BOOL OSCreateThread(OSThread* thread, OSThreadFunc func, void* funcArg,
                    void* stackBegin, u32 stackSize, s32 prio, u16 flags);
void OSExitThread(OSThread* thread);
void OSCancelThread(OSThread* thread);
BOOL OSJoinThread(OSThread* thread, void* val);
void OSDetachThread(OSThread* thread);
s32 OSResumeThread(OSThread* thread);
s32 OSSuspendThread(OSThread* thread);
void OSSleepThread(OSThreadQueue* queue);
void OSWakeupThread(OSThreadQueue* queue);
BOOL OSSetThreadPriority(OSThread* thread, s32 prio);
void OSClearStack(u8 val);
void OSSleepTicks(s64 ticks);

#ifdef __cplusplus
}
#endif
#endif
