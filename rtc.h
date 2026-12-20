
#ifndef RTC_H
#define RTC_H

#include "types.h"

void RTC_Init(void);

void RTC_GetDate(
    u32 *date,
    u32 *month,
    u32 *year
);

void RTC_SetDate(
    u32 date,
    u32 month,
    u32 year
);

void RTC_GetDay(u32 *day);

void RTC_SetDay(u32 day);


#endif
