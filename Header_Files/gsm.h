//gsm.h
#ifndef GSM_H
#define GSM_H

#include "types.h"

#define GSM_COUNTRY_CODE        "+91"     /* added in front of the 10 digit EEPROM number */
#define GSM_ANSWERED_HOLD_MS    10000     /* keep an answered call this long, then hang up */

u32  GSM_Init(void);                      /* 1 = modem answers and is configured          */
u32  GSM_IsReady(void);
u32  GSM_CheckNetwork(u32 timeout_s);     /* 1 = registered on the network                */

u32  GSM_SendSMS(u8 *number, s8 *text);   /* number = 10 digits, 1 = modem accepted SMS   */
u32  GSM_Call(u8 *number, u32 ring_ms);   /* 1 = answered, 0 = busy/no answer/failed      */
void GSM_HangUp(void);

void GSM_Poll(void);                      /* call often: collects unsolicited messages     */
u32  GSM_GetNewSMSIndex(void);            /* index of a newly arrived SMS, 0 = none        */
u32  GSM_ReadSMS(u32 index,
                 s8 *sender, u32 sender_size,
                 s8 *body,   u32 body_size);
void GSM_DeleteSMS(u32 index);

u32 GSM_GetLocation(s8 *lat, u32 lat_size, s8 *lon, u32 lon_size); // for longitude and latituide
#endif
