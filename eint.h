#ifndef EINT_H
#define EINT_H

extern volatile unsigned int menu_flag;   /* set by EINT3 (P0.9) : SW1 */
extern volatile unsigned int sos_flag;    /* set by EINT2 (P0.7) : SW2 */

void Init_EINT(void);

#endif
