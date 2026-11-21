#line 1
#ifndef METROTRK_DEBUGGER_PORTABLE_DSERROR_H
#define METROTRK_DEBUGGER_PORTABLE_DSERROR_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// DSError: the SDK's enumerators, then alternative names with the same values.
typedef enum {
    DS_NoError = 0x0,
    DS_StepError = 0x1,
    DS_ParameterError = 0x2,

    DS_EventQueueFull = 0x100,

    DS_NoMessageBufferAvailable = 0x300,
    DS_MessageBufferOverflow = 0x301,
    DS_MessageBufferReadError = 0x302,

    DS_DispatchError = 0x500,

    DS_InvalidMemory = 0x700,
    DS_InvalidRegister = 0x701,
    DS_CWDSException = 0x702,
    DS_UnsupportedError = 0x703,
    DS_InvalidProcessID = 0x704,
    DS_InvalidThreadID = 0x705,
    DS_OSError = 0x706,

    DS_Error800 = 0x800,

    kNoError = 0x0000,
    kMsgQueueFull = 0x0100,
    kMsgBufUnavailable = 0x0300,
    kMsgWriteOverflow = 0x0301,
    kMsgReadOverflow = 0x0302,
    kMsgInvalid = 0x500,
    kInvalidMemory = 0x0700,
} DSError;

#ifdef __cplusplus
}
#endif
#endif
