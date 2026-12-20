//sos.h
#ifndef SOS_H
#define SOS_H

#include "types.h"

/* The period between update SMS is no longer fixed: it is stored in EEPROM and
   changed from the SW1 menu (3.MSG GAP). Default / limits: see settings.h      */
#define SOS_CALL_RING_MS         20000   /* ring time before the call is dropped        */
#define SOS_CANCEL_HOLD_MS       5000    /* hold SW2 this long, then PIN, to cancel     */
#define SOS_MAX_INITIAL_TRIES    3       /* attempts for the very first SMS             */

void SOS_Init(void);          /* call once at start-up (starts Timer0 for the token)   */
void SOS_Start(void);         /* begin an SOS session                                  */
void SOS_Task(void);          /* call from the main loop: updates, incoming SMS, cancel */
u32  SOS_IsActive(void);

#endif
