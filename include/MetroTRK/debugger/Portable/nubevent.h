#line 1
#ifndef METROTRK_DEBUGGER_PORTABLE_NUBEVENT_H
#define METROTRK_DEBUGGER_PORTABLE_NUBEVENT_H
#include <types.h>

#include <MetroTRK/debugger/portable/dserror.h>
#include <MetroTRK/trk.h>
#ifdef __cplusplus
extern "C" {
#endif

// The event type is the SDK's NubEventType (trk.h: NUBEVENT_Null 0, Shutdown 1, Request 2, Breakpoint 3, Exception 4,
// Support 5), as TRKPostInterruptEvent posts it.
typedef NubEventType TRKEventType;

// TRKEvent: each member under two names (eventType, eventID = NubEventID = u32, msgBufID = MessageBufferID = int),
// the same offsets.
typedef struct TRKEvent {
    union { TRKEventType type; NubEventType eventType; }; // at 0x0
    union { unsigned int id; u32 eventID; };             // at 0x4
    union { int buffer; MessageBufferID msgBufID; };     // at 0x8
} TRKEvent;

void TRKDestructEvent(TRKEvent* event);
void TRKConstructEvent(TRKEvent* event, TRKEventType type);
DSError TRKPostEvent(TRKEvent* event);
BOOL TRKGetNextEvent(TRKEvent* event);
DSError TRKInitializeEventQueue(TRKEvent* event);

#ifdef __cplusplus
}
#endif
#endif
