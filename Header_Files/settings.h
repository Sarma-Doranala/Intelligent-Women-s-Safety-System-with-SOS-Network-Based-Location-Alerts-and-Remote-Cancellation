//settings.h  -  EEPROM defaults + "message gap" (seconds between SOS update SMS)

#ifndef SETTINGS_H
#define SETTINGS_H

#include "types.h"

/* Factory default PRIMARY number (10 digits, +91 is added by gsm.c) */
#define DEFAULT_PRIMARY_NUMBER        "9*********"

/* Gap between the SOS update messages, in seconds.
   If your specification says 30..60 s only, set SETTINGS_INTERVAL_MAX_S to 60. */
#define SETTINGS_INTERVAL_MIN_S       30
#define SETTINGS_INTERVAL_MAX_S       600
#define SETTINGS_INTERVAL_DEFAULT_S   45

/* result of Settings_Init() */
#define SETTINGS_INIT_OK                 0   /* EEPROM was already initialised, nothing changed   */
#define SETTINGS_INIT_FIRST_RUN          1   /* new EEPROM: default primary + default gap written */
#define SETTINGS_INIT_EEPROM_ERR         2   /* EEPROM missing / not answering                    */
#define SETTINGS_INIT_PRIMARY_RESTORED   3   /* primary slot was empty/corrupt: default restored  */

u32  Settings_Init(void);                  /* call once at start-up, after Init_i2c()          */
u32  Settings_GetInterval(void);           /* seconds; default if EEPROM unreadable/corrupt    */
u32  Settings_SetInterval(u32 seconds);    /* 1 = written and verified                         */
void IntervalMenu(void);                   /* 1.CHANGE 2.VIEW 3.RETURN  (called from menu.c)   */

#endif
