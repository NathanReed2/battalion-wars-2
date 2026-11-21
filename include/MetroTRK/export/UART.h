#line 1
#ifndef METROTRK_EXPORT_UART_H
#define METROTRK_EXPORT_UART_H

// UARTBaudRate, UARTError and the kUART* enum: defined in MSL's UART.h.
#include <MSL/internal/UART.h>

int TRKPollUART(void);
int TRKReadUARTN(void*, unsigned long);
int TRKWriteUARTN(const void*, unsigned long);

#endif  // METROTRK_EXPORT_UART_H
