//menu.c

#include <LPC21xx.h>

#include "types.h"

#include "LCD.h"

#include "KPM.h"

#include "delay.h"

#include "menu.h"

#include "number_menu.h"

#include "rtc_menu.h"

#include "settings.h"

#define ADMIN_PIN 1234

#define MAX_ATTEMPTS 3

#define LOCKOUT_TIME 30

u32 entered_pin;

u32 attempts;

u32 authenticated;

#define PIN_SHOW_MS 1000 /* a typed PIN digit stays visible this long, then becomes '*' */

/* Read keypad digits

   # = Enter (only when max_digits digits are entered)

   * = Backspace

   mask = 0 : digits stay visible (RTC time, date, month, year)

   mask = 1 : digit is shown briefly and then replaced by '*' (PIN)

*/

static u32 ReadDigits(u32 max_digits, u32 mask)

{

    u32 value = 0;

    u32 count = 0;

    u32 key;

    u32 i;

    u8 digits[10];

    if(max_digits > 10)

        max_digits = 10;

    WRITE_LCD_CMD(0xC0);

    while(1)

    {

        key = KeyScan();

        if(key >= '0' && key <= '9')

        {

            if(count < max_digits)

            {

                value = (value * 10) + (key - '0');

                digits[count] = (u8)key;

                count++;

                WRITE_LCD_DATA((u8)key);

                if(mask)

                {

                    delay_ms(PIN_SHOW_MS);

                    WRITE_LCD_CMD(0x10); /* cursor back onto the digit */

                    WRITE_LCD_DATA('*'); /* overwrite it, cursor is now on the */

                                            /* next cell: no extra gap between '*' */

                }

            }

        }

        else if(key == '*')

        {

            if(count > 0)

            {

                count--;

                value = value / 10;

                /* clear line 2 and redraw what is left */

                WRITE_LCD_CMD(0xC0);

                for(i = 0; i < 16; i++)

                    WRITE_LCD_DATA(' ');

                WRITE_LCD_CMD(0xC0);

                for(i = 0; i < count; i++)

                {

                    if(mask)

                        WRITE_LCD_DATA('*');

                    else

                        WRITE_LCD_DATA(digits[i]);

                }

            }

        }

        else if(key == '#')

        {

            if(count == max_digits)

                return value;

        }

    }

}

/* digits stay visible (RTC and date entry) */

u32 ReadNumber(u32 max_digits)

{

    return ReadDigits(max_digits, 0);

}

/* masked entry for the PIN */

u32 ReadPassword(u32 max_digits)

{

    return ReadDigits(max_digits, 1);

}

/* Administrator PIN */

u32 CheckPIN(void)

{

    u32 count;

    attempts = 0;

    while(attempts < MAX_ATTEMPTS)

    {

        //WRITE_LCD_CMD(0x01);

        //StrLCD("ENTER ADMIN PIN");

    WRITE_LCD_CMD(0xC0);

        entered_pin = ReadPassword(4);

        if(entered_pin == ADMIN_PIN)

        {

            WRITE_LCD_CMD(0x01);

            StrLCD("ACCESS GRANTED");

            delay_ms(1000);

            authenticated = 1;

            return 1;

        }

        attempts++;

        WRITE_LCD_CMD(0x01);

        StrLCD("WRONG PIN");

        WRITE_LCD_CMD(0xC0);

        StrLCD("ATTEMPTS:");

        U32LCD(attempts);

        delay_ms(1000);

    WRITE_LCD_CMD(0x01);

    WRITE_LCD_CMD(0x80);

    StrLCD("ENTER PASSWORD :");

    WRITE_LCD_CMD(0xC0);

    }

    authenticated = 0;

    WRITE_LCD_CMD(0x01);

    StrLCD("SYSTEM LOCKED");

    for(count = LOCKOUT_TIME; count > 0; count--)

    {

        WRITE_LCD_CMD(0xC0);

        StrLCD("WAIT:");

        U32LCD(count);

        StrLCD(" SEC ");

        delay_ms(1000);

    }

    WRITE_LCD_CMD(0x01);

    StrLCD("TRY AGAIN");

    delay_ms(1000);

    return 0;

}

/* Main configuration menu */

void ConfigurationMenu(void)

{

    u32 choice;

    while(1)

    {

        WRITE_LCD_CMD(0x01);

        StrLCD("1.NUMBER 2.RTC");

        WRITE_LCD_CMD(0xC0);

        StrLCD("3.MSG GAP 4.EXIT");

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

                IntervalMenu();   /* settings.c : change / view the gap between SOS SMS */

                break;

            case '4':

                authenticated = 0;

                return;

        }

    }

}

