//eint.c

#include <lpc21xx.h>
#include "types.h"
#include "defines.h"

volatile u32 sos_flag = 0;
volatile u32 menu_flag = 0;

/* EINT2 : P0.7 : SW2 -> SOS (highest priority, VIC slot 0) */
void eint2_isr(void) __irq
{
    sos_flag = 1;
    EXTINT = (1 << 2);          /* write-1-to-clear ONLY this flag */
    VICVectAddr = 0;
}

/* EINT3 : P0.9 : SW1 -> configuration menu (VIC slot 1) */
void eint3_isr(void) __irq
{
    menu_flag = 1;
    EXTINT = (1 << 3);          /* write-1-to-clear ONLY this flag */
    VICVectAddr = 0;
}

void Init_EINT(void)
{
    /* P0.7 -> EINT2 (PINSEL0[15:14] = 11), P0.9 -> EINT3 (PINSEL0[19:18] = 11) */
    PINSEL0 &= ~((3 << 14) | (3 << 18));
    PINSEL0 |=  ((3 << 14) | (3 << 18));

    /* Edge sensitive, falling edge (switch pulls pin to GND) */
    EXTMODE  |=  ((1 << 2) | (1 << 3));
    EXTPOLAR &= ~((1 << 2) | (1 << 3));

    /* Clear flags that changing the mode may have set */
    EXTINT = (1 << 2) | (1 << 3);

    /* Both as IRQ (not FIQ) */
    VICIntSelect &= ~((1 << 16) | (1 << 17));

    /* Slot 0 : EINT2 (SOS)  - highest priority */
    VICVectAddr0 = (unsigned long)eint2_isr;
    VICVectCntl0 = (1 << 5) | 16;

    /* Slot 1 : EINT3 (menu) - lower priority */
    VICVectAddr1 = (unsigned long)eint3_isr;
    VICVectCntl1 = (1 << 5) | 17;

    VICIntEnable = (1 << 16) | (1 << 17);
}
