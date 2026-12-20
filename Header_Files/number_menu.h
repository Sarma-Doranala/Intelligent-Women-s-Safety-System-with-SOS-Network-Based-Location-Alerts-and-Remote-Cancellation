//number_menu.h


#ifndef NUMBER_MENU_H
#define NUMBER_MENU_H

#include "types.h"

void NumberMenu(void);

/* Reads the primary number from EEPROM into buf (min 11 bytes).
   Returns 1 if a valid 10-digit number is stored, else 0. */
u32 GetPrimaryNumber(u8 *buf);

/* Same for the secondary number */
u32 GetSecondaryNumber(u8 *buf);

/* Writes a 10 digit number to the PRIMARY slot (verified, one retry).
   Used by Settings_Init() for the factory default. 1 = OK */
u32 SavePrimaryNumber(u8 *number10);

#endif
