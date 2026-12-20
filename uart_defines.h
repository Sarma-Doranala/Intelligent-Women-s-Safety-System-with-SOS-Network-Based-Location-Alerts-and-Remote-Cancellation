//uart_defines.h
#ifndef UART_DEFINES_H
#define UART_DEFINES_H

#define TXD0_PIN_FUNC 0x00000001
#define RXD0_PIN_FUNC 0x00000004
#define BAUD 9600
#define FOSC 12000000
#define CCLK (FOSC*5)
#define PCLK (CCLK/4)
#define DIVISOR (PCLK/(16 * BAUD))

//defines for UxLCR sfr
#define _8BIT             3
#define WORD_LEN_SEL_BITS 0
#define DLAB_BIT          7

//defines for UxLSR sfr
#define TEMT_BIT          6
#define DR_BIT            0

//defines for UxFCR / UxIER sfr
#define FIFO_ENABLE_RESET 0x07   // FIFO enable + RX/TX FIFO reset, trigger = 1 byte
#define RBR_INT_ENABLE    0x01   // RX data available interrupt

//VIC
#define UART0_VIC_CHANNEL 6
#define UART0_VIC_SLOT    2      // slot 0 = EINT2 (SOS), slot 1 = EINT3 (menu)

//receive ring buffer (must be a power of two)
#define UART0_RX_BUF_SIZE 256

//add more defines as & when required
#endif
