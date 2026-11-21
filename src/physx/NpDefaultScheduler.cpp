// NpDefaultScheduler: the scene's task scheduler: two task rings (A, B) under one recursive lock, the events
// that wake the workers, the polls that run the tasks (pollForWork) and the stop / resume calls.

#include "game/kuju_ps.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxThread.h"
#include "physx/NpDefaultScheduler.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"

extern "C" void reset__6NxSyncFv(u8*);      // FPU.cpp, empty: the event's reset
extern "C" void set__6NxSyncFv(u8*);      // FPU.cpp, empty: the event's set
extern "C" void wait__6NxSyncFUi(u8*, int); // FPU.cpp: the event's wait (-1: no time limit)
extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp

extern "C" NxThread* getTask__18NpDefaultSchedulerFv(NpDefaultScheduler*);
extern "C" NxThread* getBkTask__18NpDefaultSchedulerFv(NpDefaultScheduler*);
extern "C" int pollForWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler*, int);
extern "C" int pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler*, int);
extern "C" void flushBackgroundTasks__18NpDefaultSchedulerFv(NpDefaultScheduler*);

// Reads the word twice and stores `desired` when the second read equals `expected`; the first read is the result.
static inline s32 compareAndSwap(volatile s32* word, s32 expected, s32 desired)
{
    s32 old = *word;
    if (*word == expected) {
        *word = desired;
    }
    return old;
}

// Stores `value` and returns the word it replaced.
static inline s32 exchange(volatile s32* word, s32 value)
{
    s32 old = *word;
    *word = value;
    return old;
}

// Recursive lock: the state word is -1 when free; the owner thread and a count follow.
static inline bool tryAcquire(NxSpinMutex* lock, OSThread* thread)
{
    if (compareAndSwap((volatile s32*)&lock->mLockState, -1, 0) == -1) {
        lock->mOwnerThread = (u32)thread;
        lock->mRecursionCount = 1;
        return true;
    }
    if (lock->mOwnerThread == (u32)thread) {
        lock->mRecursionCount++;
        return true;
    }
    return false;
}

static inline void release(NxSpinMutex* lock)
{
    if (--lock->mRecursionCount == 0) {
        lock->mOwnerThread = 0;
        s32 freeState = -1;
        exchange((volatile s32*)&lock->mLockState, freeState);
    }
}

static inline void acquire(NxSpinMutex* lock)
{
    OSThread* thread = OSGetCurrentThread();
    while (!tryAcquire(lock, thread)) {
        spinNop();
    }
}

// The lock held for a scope: taken by the constructor, released by the destructor
struct sPxSchedulerLock {
    sPxSchedulerLock(NxSpinMutex* lock)
        : lock(lock)
    {
        acquire(this->lock);
    }
    ~sPxSchedulerLock() { release(lock); }
    NxSpinMutex* lock;
};

// The buffer freed (the SDK's NX_FREE inside a null test)
static inline void freeTasks(NxThread**& data)
{
    if (data) {
        gPxAllocator->free(data);
        data = 0;
    }
}

static inline void freeRing(sPxTaskRing& ring)
{
    if (ring.data) {
        freeTasks(ring.data);
        ring.data = 0;
    }
}

// Appends a task, growing the buffer (16, then double) with the tasks copied to its start in ring order; true when the
// ring was empty.
static inline bool pushTask(sPxTaskRing& ring, NxThread* task)
{
    if (ring.count >= ring.capacity) {
        u32 head;
        u32 capacity;
        if (ring.capacity == 0) {
            capacity = 16;
        } else {
            capacity = ring.capacity * 2;
        }
        NxThread** data = (NxThread**)gPxAllocator->malloc(capacity * sizeof(NxThread*), 0);
        head = ring.head;
        for (u32 i = 0; i < ring.count; i++) {
            data[i] = ring.data[head];
            head = (head + 1) % ring.capacity;
        }
        if (ring.data) {
            freeTasks(ring.data);
        }
        ring.head = 0;
        ring.tail = ring.count;
        ring.data = data;
        ring.capacity = capacity;
    }
    bool wasEmpty = ring.count == 0;
    ring.data[ring.tail] = task;
    ring.tail = (ring.tail + 1) % ring.capacity;
    ring.count++;
    return wasEmpty;
}

// Takes the task at the head (the ring must not be empty), the head advanced before the count drops; counts it
// `taken`
static inline NxThread* popTask(sPxTaskRing& ring, u32& taken)
{
    NxThread* task = ring.data[ring.head];
    ring.head = (ring.head + 1) % ring.capacity;
    ring.count--;
    taken++;
    return task;
}

NpDefaultScheduler::NpDefaultScheduler()
{
    mRingATaskCount = 0;
    mRingBTaskCount = 0;
    mbSimulationEnded = 1;
    mbShutdown = 0;
    mRingA.data = 0;
    mRingA.count = 0;
    mRingA.capacity = 0;
    mRingA.tail = 0;
    mRingA.head = 0;
    mRingB.data = 0;
    mRingB.count = 0;
    mRingB.capacity = 0;
    mRingB.tail = 0;
    mRingB.head = 0;
}

NpDefaultScheduler::~NpDefaultScheduler()
{
    {
        sPxSchedulerLock lock(&mLock);
    }
    freeRing(mRingA);
    freeRing(mRingB);
}

// a task into ring A; the ring A events are set when it was empty
void NpDefaultScheduler::addTask(void* task)
{
    acquire(&mLock);
    bool wasEmpty = pushTask(mRingA, (NxThread*)task);
    release(&mLock);
    if (wasEmpty) {
        set__6NxSyncFv(&mShutdownWaitEvent.mHandle);
        set__6NxSyncFv(&mSimulationEndWaitEvent.mHandle);
    }
}

// a task into ring B; its event is set when it was empty
void NpDefaultScheduler::addBackgroundTask(void* task)
{
    acquire(&mLock);
    bool wasEmpty = pushTask(mRingB, (NxThread*)task);
    release(&mLock);
    if (wasEmpty) {
        set__6NxSyncFv(&mRingBWorkEvent.mHandle);
    }
}

// the next task of ring A, none while the scheduler is stopped or shut down; an empty ring resets its
// events, set again if a task came in meanwhile
extern "C" NxThread* getTask__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler)
{
    NxThread* task = 0;
    acquire(&scheduler->mLock);
    if (scheduler->mbSimulationEnded || scheduler->mbShutdown) {
        release(&scheduler->mLock);
        return 0;
    }
    bool wasEmpty = scheduler->mRingA.count == 0;
    if (scheduler->mRingA.count) {
        task = popTask(scheduler->mRingA, scheduler->mRingATaskCount);
    }
    release(&scheduler->mLock);
    if (wasEmpty) {
        reset__6NxSyncFv(&scheduler->mSimulationEndWaitEvent.mHandle);
        reset__6NxSyncFv(&scheduler->mShutdownWaitEvent.mHandle);
        {
            sPxSchedulerLock lock(&scheduler->mLock);
            wasEmpty = scheduler->mRingA.count == 0;
        }
        if (!wasEmpty) {
            set__6NxSyncFv(&scheduler->mSimulationEndWaitEvent.mHandle);
            set__6NxSyncFv(&scheduler->mShutdownWaitEvent.mHandle);
        }
        return 0;
    }
    return task;
}

// the next task of ring B, as getTask (stopped by the shutdown flag only)
extern "C" NxThread* getBkTask__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler)
{
    NxThread* task = 0;
    acquire(&scheduler->mLock);
    if (scheduler->mbShutdown) {
        release(&scheduler->mLock);
        return 0;
    }
    bool wasEmpty = scheduler->mRingB.count == 0;
    if (scheduler->mRingB.count) {
        task = popTask(scheduler->mRingB, scheduler->mRingBTaskCount);
    }
    release(&scheduler->mLock);
    if (wasEmpty) {
        reset__6NxSyncFv(&scheduler->mRingBWorkEvent.mHandle);
        {
            sPxSchedulerLock lock(&scheduler->mLock);
            wasEmpty = scheduler->mRingB.count == 0;
        }
        if (!wasEmpty) {
            set__6NxSyncFv(&scheduler->mRingBWorkEvent.mHandle);
        }
        return 0;
    }
    return task;
}

// runs ring A's tasks while there are any, then spins until its counter reads 0
void NpDefaultScheduler::waitTasksComplete()
{
    while (pollForWork__18NpDefaultSchedulerF12NxThreadWait(this, 0) == 1) {
    }
    while (compareAndSwap((volatile s32*)&mRingATaskCount, 0, 0) != 0) {
        spinNop();
        spinNop();
        spinNop();
        spinNop();
        spinNop();
        spinNop();
    }
}

// pollForWork on ring A: runs one task (1); wait type 0 returns 0 when there is none, 1 and 2 wait on the
// ring's events until one comes, returning 3 once the scheduler is shut down, wait type 1 also 2 while it is
// stopped
extern "C" int pollForWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler* scheduler, int waitType)
{
    if (waitType == 0) {
        NxThread* task = getTask__18NpDefaultSchedulerFv(scheduler);
        if (task) {
            task->execute();
            scheduler->mRingATaskCount++;
            return 1;
        }
        return 0;
    } else if (waitType == 1) {
        for (;;) {
            NxThread* task = getTask__18NpDefaultSchedulerFv(scheduler);
            if (task) {
                task->execute();
                scheduler->mRingATaskCount++;
                return 1;
            }
            {
                sPxSchedulerLock lock(&scheduler->mLock);
                if (scheduler->mbShutdown) {
                    return 3;
                }
                if (scheduler->mbSimulationEnded) {
                    return 2;
                }
            }
            wait__6NxSyncFUi(&scheduler->mSimulationEndWaitEvent.mHandle, -1);
        }
    } else if (waitType == 2) {
        for (;;) {
            NxThread* task = getTask__18NpDefaultSchedulerFv(scheduler);
            if (task) {
                task->execute();
                scheduler->mRingATaskCount++;
                return 1;
            }
            {
                sPxSchedulerLock lock(&scheduler->mLock);
                if (scheduler->mbShutdown) {
                    return 3;
                }
            }
            wait__6NxSyncFUi(&scheduler->mShutdownWaitEvent.mHandle, -1);
        }
    } else {
        PxReportError(1, "NpDefaultScheduler.cpp", 406, 0, "Invalid wait type passed to pollForWork()");
        return 0;
    }
}

// pollForWork on ring B (wait types 0 and 2)
extern "C" int pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler* scheduler, int waitType)
{
    if (waitType == 0) {
        NxThread* task = getBkTask__18NpDefaultSchedulerFv(scheduler);
        if (task) {
            task->execute();
            scheduler->mRingBTaskCount++;
            return 1;
        }
        return 0;
    } else if (waitType == 2) {
        for (;;) {
            NxThread* task = getBkTask__18NpDefaultSchedulerFv(scheduler);
            if (task) {
                task->execute();
                scheduler->mRingBTaskCount++;
                return 1;
            }
            {
                sPxSchedulerLock lock(&scheduler->mLock);
                if (scheduler->mbShutdown) {
                    return 3;
                }
            }
            wait__6NxSyncFUi(&scheduler->mRingBWorkEvent.mHandle, -1);
        }
    } else {
        PxReportError(1, "NpDefaultScheduler.cpp", 455, 0, "Invalid wait type passed to pollForWork()");
        return 0;
    }
}

// resumes ring A (clears the stop flag; its event reset while it is empty), unless shut down
extern "C" void resetSimulation__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler)
{
    sPxSchedulerLock lock(&scheduler->mLock);
    if (scheduler->mbShutdown) {
        return;
    }
    scheduler->mbSimulationEnded = 0;
    if (scheduler->mRingA.count == 0) {
        reset__6NxSyncFv(&scheduler->mSimulationEndWaitEvent.mHandle);
    }
}

extern "C" void shutdownWorkerThreads__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler)
{
    scheduler->waitTasksComplete();
    flushBackgroundTasks__18NpDefaultSchedulerFv(scheduler);
    sPxSchedulerLock lock(&scheduler->mLock);
    scheduler->mbSimulationEnded = 1;
    scheduler->mbShutdown = 1;
    set__6NxSyncFv(&scheduler->mShutdownWaitEvent.mHandle);
    set__6NxSyncFv(&scheduler->mSimulationEndWaitEvent.mHandle);
    set__6NxSyncFv(&scheduler->mRingBWorkEvent.mHandle);
}

// stops ring A (slot 2 run first; the stop flag set, its event set to wake the waiters), unless shut down
extern "C" void endSimulation__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler)
{
    scheduler->waitTasksComplete();
    sPxSchedulerLock lock(&scheduler->mLock);
    if (scheduler->mbShutdown) {
        return;
    }
    scheduler->mbSimulationEnded = 1;
    set__6NxSyncFv(&scheduler->mSimulationEndWaitEvent.mHandle);
}

// as endSimulation for ring B
extern "C" void flushBackgroundTasks__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler)
{
    while (pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(scheduler, 0) == 1) {
    }
    while (compareAndSwap((volatile s32*)&scheduler->mRingBTaskCount, 0, 0) != 0) {
        spinNop();
        spinNop();
        spinNop();
        spinNop();
        spinNop();
        spinNop();
    }
}
