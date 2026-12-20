
#include <LPC21xx.h>
#include "types.h"
#include "rtc.h"
#include "lcd.h"

void RTC_Init(void)
{
    // Enable RTC
	//PCONP|=(1<<9);
    CCR = (1<<1);
	CCR = (1<<0)|(1<<4);
}

void RTC_GetDate(
    u32 *date,
    u32 *month,
    u32 *year
)
{
    *date  = DOM;
    *month = MONTH;
    *year  = YEAR;
}

void RTC_SetDate(
    u32 date,
    u32 month,
    u32 year
)
{
    CCR = 0x00;

    DOM   = date;
    MONTH = month;
    YEAR  = year;
    CCR = 0x01;
}

void RTC_GetDay(u32 *day)
{
    *day = DOW;
}

void RTC_SetDay(u32 day)
{
    if(day <= 6)
    {
        CCR = 0x00;

        DOW = day;

        CCR = 0x01;
    }
}
