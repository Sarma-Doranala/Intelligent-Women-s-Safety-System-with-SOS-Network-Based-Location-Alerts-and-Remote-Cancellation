//menu.h


#ifndef MENU_H
#define MENU_H

#include "types.h"

u32 ReadNumber(u32 max_digits);
u32 ReadPassword(u32 max_digits); /* digits shown as * */
u32 CheckPIN(void);
void ConfigurationMenu(void);

#endif
