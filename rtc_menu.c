//rtc_menu.c

#include <LPC21xx.h>
#include "types.h"
#include "LCD.h"
#include "KPM.h"
#include "rtc.h"
#include "delay.h"
#include "menu.h"
#include "rtc_menu.h"

#define MIN_YEAR  2000
#define MAX_YEAR  2099

/* Leap year validation */

static u32 IsLeapYear(u32 year)
{
    if(year % 400 == 0)
        return 1;

    if(year % 100 == 0)
        return 0;

    if(year % 4 == 0)
        return 1;

    return 0;
}

/* Days in month */

static u32 GetDaysInMonth(u32 month, u32 year)
{
    switch(month)
    {
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;

        case 4:
        case 6:
        case 9:
        case 11:
            return 30;

        case 2:
            if(IsLeapYear(year))
                return 29;
            return 28;

        default:
            return 0;
    }
}

/* Change hour */

static void ChangeHour(void)
{
    u32 hour;

    WRITE_LCD_CMD(0x01);
    StrLCD("ENTER HOUR:");

    hour = ReadNumber(2);

    if(hour > 23)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID HOUR");
        delay_ms(1500);
        return;
    }

    HOUR = hour;

    WRITE_LCD_CMD(0x01);
    StrLCD("HOUR UPDATED");

    delay_ms(1500);
}

/* Change minute */

static void ChangeMinute(void)
{
    u32 minute;

    WRITE_LCD_CMD(0x01);
    StrLCD("ENTER MINUTE:");

    minute = ReadNumber(2);

    if(minute > 59)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID MINUTE");
        delay_ms(1500);
        return;
    }

    MIN = minute;

    WRITE_LCD_CMD(0x01);
    StrLCD("MIN UPDATED");

    delay_ms(1500);
}

/* Change second */

static void ChangeSecond(void)
{
    u32 second;

    WRITE_LCD_CMD(0x01);
    StrLCD("ENTER SECOND:");

    second = ReadNumber(2);

    if(second > 59)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID SECOND");
        delay_ms(1500);
        return;
    }

    SEC = second;

    WRITE_LCD_CMD(0x01);
    StrLCD("SEC UPDATED");

    delay_ms(1500);
}

/* Time menu */

static void TimeMenu(void)
{
    u32 choice;

    while(1)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("1.HOUR 2.MIN");

        WRITE_LCD_CMD(0xC0);
        StrLCD("3.SEC 4.EXIT");

        choice = KeyScan();

        switch(choice)
        {
            case '1':
                ChangeHour();
                break;

            case '2':
                ChangeMinute();
                break;

            case '3':
                ChangeSecond();
                break;

            case '4':
                return;
        }
    }
}

/* Day menu */

static void DayMenu(void)
{
    u32 choice;

    while(1)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("1.SUN 2.MON");

        WRITE_LCD_CMD(0xC0);
        StrLCD("3.TUE 4.WED");

        choice = KeyScan();

        if(choice >= '1' && choice <= '4')
        {
            RTC_SetDay(choice - '1');
            break;
        }

        if(choice == '5')
        {
            RTC_SetDay(4);
            break;
        }

        if(choice == '6')
        {
            RTC_SetDay(5);
            break;
        }

        if(choice == '7')
        {
            RTC_SetDay(6);
            break;
        }

        if(choice == '8')
            return;
    }

    WRITE_LCD_CMD(0x01);
    StrLCD("DAY UPDATED");

    delay_ms(1500);
}

/* Change date */

static void ChangeDate(void)
{
    u32 date;
    u32 month;
    u32 year;

    month = MONTH;
    year = YEAR;

    WRITE_LCD_CMD(0x01);
    StrLCD("ENTER DATE:");

    date = ReadNumber(2);

    if(date < 1 || date > GetDaysInMonth(month, year))
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID DATE");
        delay_ms(1500);
        return;
    }

    DOM = date;

    WRITE_LCD_CMD(0x01);
    StrLCD("DATE UPDATED");

    delay_ms(1500);
}

/* Change month */

static void ChangeMonth(void)
{
    u32 month;
    u32 date;
    u32 year;

    date = DOM;
    year = YEAR;

    WRITE_LCD_CMD(0x01);
    StrLCD("ENTER MONTH:");

    month = ReadNumber(2);

    if(month < 1 || month > 12)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID MONTH");
        delay_ms(1500);
        return;
    }

    if(date > GetDaysInMonth(month, year))
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID DATE");
        delay_ms(1500);
        return;
    }

    MONTH = month;

    WRITE_LCD_CMD(0x01);
    StrLCD("MONTH UPDATED");

    delay_ms(1500);
}

/* Change year */

static void ChangeYear(void)
{
    u32 year;
    u32 date;
    u32 month;

    date = DOM;
    month = MONTH;

    WRITE_LCD_CMD(0x01);
    StrLCD("ENTER YEAR:");

    year = ReadNumber(4);

    if(year < MIN_YEAR || year > MAX_YEAR)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID YEAR");
        delay_ms(1500);
        return;
    }

    if(date > GetDaysInMonth(month, year))
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("INVALID DATE");
        delay_ms(1500);
        return;
    }

    YEAR = year;

    WRITE_LCD_CMD(0x01);
    StrLCD("YEAR UPDATED");

    delay_ms(1500);
}

/* Date menu */

static void DateMenu(void)
{
    u32 choice;

    while(1)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("1.DATE 2.MONTH");

        WRITE_LCD_CMD(0xC0);
        StrLCD("3.YEAR 4.BACK");

        choice = KeyScan();

        switch(choice)
        {
            case '1':
                ChangeDate();
                break;

            case '2':
                ChangeMonth();
                break;

            case '3':
                ChangeYear();
                break;

            case '4':
                return;
        }
    }
}

/* RTC settings menu */

void RTCMenu(void)
{
    u32 choice;

    while(1)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("1.TIME 2.DAY");

        WRITE_LCD_CMD(0xC0);
        StrLCD("3.DATE 4.EXIT");

        choice = KeyScan();

        switch(choice)
        {
            case '1':
                TimeMenu();
                break;

            case '2':
                DayMenu();
                break;

            case '3':
                DateMenu();
                break;

            case '4':
                return;
        }
    }
}
