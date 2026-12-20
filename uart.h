//uart.h
#ifndef UART_H
#define UART_H

#include "types.h"

//primary drivers
void UART0_Init(void);
void UART0_SetBaud(u32 baud);
void UART0_Tx(u8 sDat);
u8   UART0_Rx(void);              // blocking, reads from the RX ring buffer

//interrupt driven receive (ring buffer filled by the UART0 ISR)
u32  UART0_RxReady(void);         // number of bytes waiting
s32  UART0_RxGet(void);           // next byte, or -1 if none (non blocking)
void UART0_RxFlush(void);         // discard everything received so far

//secondary drivers
void U0_TxStr(s8 *);
void U0_TxU32(u32 );
void U0_TxS32(s32 );
void U0_TxF32(f32,u8);
s8 * U0_RxStr(void);

#endif
