//display_memu.c

#include "types.h"
#include "LCD.h"  
#include "eint.h" 
#include "rtc.h"  
#include "eeprom.h"
#include "KPM.h"   
#include "delay.h"
#include "display_menu.h"

u32 entered_pin;	   
u32 attempts;		   
u32 authenticated;	   
u8 mobile_number[11];  
u8 stored_number[11];

u32 IsLeapYear(u32 year)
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

u32 GetDaysInMonth(u32 month, u32 year)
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

/* Read keypad number

   # = Enter

   * = Backspace

*/

u32 ReadNumber(u32 max_digits)

{

    u32 value = 0;

    u32 count = 0;

    u32 key;

    WRITE_LCD_CMD(0xC0);

    while(1)

    {

        key = KeyScan();

        if(key >= '0' && key <= '9')

        {

            if(count < max_digits)

            {

                value = (value * 10) + (key - '0');

                WRITE_LCD_DATA(key);

                count++;

            }

        }

        else if(key == '*')

        {

            if(count > 0)

            {

                count--;

                value = value / 10;

                WRITE_LCD_CMD(0xC0);

                StrLCD(" ");

                WRITE_LCD_CMD(0xC0);

                if(count > 0)

                    U32LCD(value);

            }

        }

        else if(key == '#')

        {

            if(count > 0)

                return value;

        }

    }

}

/* Continuous RTC display */

void DisplayRTC(void)

{

    u32 hour;

    u32 minute;

    u32 second;

    u32 date;

    u32 month;

    u32 year;

    hour = HOUR;

    minute = MIN;

    second = SEC;

    date = DOM;

    month = MONTH;

    year = YEAR;

    /* First LCD line: TIME HH:MM:SS */

    WRITE_LCD_CMD(0x80);

    StrLCD("TIME ");

    WRITE_LCD_DATA((hour / 10) + '0');

    WRITE_LCD_DATA((hour % 10) + '0');

    WRITE_LCD_DATA(':');

    WRITE_LCD_DATA((minute / 10) + '0');

    WRITE_LCD_DATA((minute % 10) + '0');

    WRITE_LCD_DATA(':');

    WRITE_LCD_DATA((second / 10) + '0');

    WRITE_LCD_DATA((second % 10) + '0');

    StrLCD(" ");

    /* Second LCD line: DD/MM/YYYY */

    WRITE_LCD_CMD(0xC0);

    WRITE_LCD_DATA((date / 10) + '0');

    WRITE_LCD_DATA((date % 10) + '0');

    WRITE_LCD_DATA('/');

    WRITE_LCD_DATA((month / 10) + '0');

    WRITE_LCD_DATA((month % 10) + '0');

    WRITE_LCD_DATA('/');

    U32LCD(year);

    StrLCD(" ");

}

/* Administrator authentication */

u32 CheckPIN(void)

{

    attempts = 0;

    while(attempts < MAX_ATTEMPTS)

    {

        WRITE_LCD_CMD(0x01);

        StrLCD("ENTER ADMIN PIN");
		WRITE_LCD_CMD(0xC0);

        entered_pin = ReadNumber(4);

        if(entered_pin == ADMIN_PIN)

        {

            WRITE_LCD_CMD(0x01);

            StrLCD("ACCESS GRANTED");

            delay_ms(1500);

            authenticated = 1;

            return 1;

        }

        else

        {

            attempts++;

            WRITE_LCD_CMD(0x01);

            StrLCD("WRONG PIN");

            WRITE_LCD_CMD(0xC0);

            StrLCD("ATTEMPTS:");

            U32LCD(attempts);

            delay_ms(1500);

        }

    }

    /* Three incorrect attempts */

    authenticated = 0;

    WRITE_LCD_CMD(0x01);

    StrLCD("SYSTEM LOCKED");

    {

        u32 count;

        for(count = LOCKOUT_TIME; count > 0; count--)

        {

            WRITE_LCD_CMD(0xC0);

            StrLCD("WAIT:");

            U32LCD(count);

            StrLCD(" SEC ");

            delay_ms(1000);

        }

    }

    WRITE_LCD_CMD(0x01);

    StrLCD("TRY AGAIN");

    delay_ms(1500);

    return 0;

}

/* Save mobile number in I2C EEPROM */

void NumberMenu(void)

{

    u32 i = 0;

    u32 key;

    u32 j;

    WRITE_LCD_CMD(0x01);

    StrLCD("ENTER MOBILE NO");

    WRITE_LCD_CMD(0xC0);

    while(1)

    {

        key = KeyScan();

        if(key >= '0' && key <= '9')

        {

            if(i < 10)

            {

                mobile_number[i] = key;

                WRITE_LCD_DATA(key);

                i++;

            }

        }

        else if(key == '*')

        {

            if(i > 0)

            {

                i--;

                WRITE_LCD_CMD(0xC0);

                StrLCD(" ");

                WRITE_LCD_CMD(0xC0);

                for(j = 0; j < i; j++)

                {

                    WRITE_LCD_DATA(mobile_number[j]);

                }

            }

        }

        else if(key == '#')

        {

            if(i == 10)

                break;

        }

    }

    mobile_number[10] = '\0';

    EEPROM_SaveNumber(mobile_number);

    WRITE_LCD_CMD(0x01);

    StrLCD("NUMBER SAVED");

    delay_ms(1500);
    EEPROM_ReadNumber(stored_number);
    WRITE_LCD_CMD(0x01);
    StrLCD("STORED NUMBER:");
    WRITE_LCD_CMD(0xC0);
    StrLCD((u8 *)stored_number);
    delay_ms(2000);
}
/* TIME MENU */
void TimeMenu(void)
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
/* Change hour */
void ChangeHour(void)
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
void ChangeMinute(void)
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
void ChangeSecond(void)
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
 /* DAY MENU */
 void DayMenu(void)
 {
     u32 choice;
     WRITE_LCD_CMD(0x01);
     StrLCD("1.SUN 2.MON");
     WRITE_LCD_CMD(0xC0);
     StrLCD("3.TUE 4.WED");
     choice = KeyScan();
     if(choice == '1')
         RTC_SetDay(0);
     else if(choice == '2')
         RTC_SetDay(1);
     else if(choice == '3')
         RTC_SetDay(2);
     else if(choice == '4')
         RTC_SetDay(3);
     else if(choice == '5')
         RTC_SetDay(4);
     else if(choice == '6')
         RTC_SetDay(5);
     else if(choice == '7')
         RTC_SetDay(6);
     else
         return;
     WRITE_LCD_CMD(0x01);
     StrLCD("DAY UPDATED");
     delay_ms(1500);
}

/* DATE MENU */

void DateMenu(void)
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
/* Change date */
void ChangeDate(void)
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
void ChangeMonth(void)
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
void ChangeYear(void)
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

/* RTC SETTINGS MENU */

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

/* MAIN CONFIGURATION MENU */

void ConfigurationMenu(void)
{
    u32 choice;
    while(1)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("1.NUMBER 2.RTC");
        WRITE_LCD_CMD(0xC0);
        StrLCD("3.EXIT");
        choice = KeyScan();
        switch(choice)
        {
            case '1':
                NumberMenu();
                break;
            case '2':
                RTCMenu();
                break;
            case '3':
                return;
        }
    }
}
 

