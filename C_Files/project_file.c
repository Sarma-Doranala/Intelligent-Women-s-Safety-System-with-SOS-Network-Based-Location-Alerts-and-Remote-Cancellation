//main.c

#include <LPC21xx.h>
#include "types.h"
#include "defines.h"

/* Peripheral driver headers */
#include "LCD.h"
#include "KPM.h"
#include "delay.h"
#include "rtc.h"
#include "i2c.h"
#include "eint.h"
#include "uart.h"
#include "gsm.h"
#include "sos.h"
#include "i2c_eeprom.h"
#include "settings.h"

/* Application headers */
#include "menu.h"
#include "number_menu.h"
#include "rtc_menu.h"


/* Function declarations */
void DisplayRTC(void);
void HandleSOS(void);


/* Display RTC continuously on LCD */
void DisplayRTC(void)
{
    u32 hour;
    u32 minute;
    u32 second;
    u32 date;
    u32 month;
    u32 year;

    /* Read current RTC values */

    hour   = HOUR;
    minute = MIN;
    second = SEC;

    date   = DOM;
    month  = MONTH;
    year   = YEAR;


    /* First line: TIME HH:MM:SS */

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

    /* Second line: DD/MM/YYYY */

    WRITE_LCD_CMD(0xC0);
    WRITE_LCD_DATA((date / 10) + '0');
    WRITE_LCD_DATA((date % 10) + '0');

    WRITE_LCD_DATA('/');
    WRITE_LCD_DATA((month / 10) + '0');
    WRITE_LCD_DATA((month % 10) + '0');

    WRITE_LCD_DATA('/');
    WRITE_LCD_DATA(((year / 1000) % 10) + '0');
    WRITE_LCD_DATA(((year / 100) % 10) + '0');
    WRITE_LCD_DATA(((year / 10) % 10) + '0');
    WRITE_LCD_DATA((year % 10) + '0');
}


/* SOS (SW2 / EINT2 / P0.7)
   The ISR only sets sos_flag. Debounce, hold check and the real work are
   done here / in sos.c.  A short tap must NOT start an SOS (spec T04). */

#define SOS_DEBOUNCE_MS   30
#define SOS_HOLD_MS       1500      /* press SW2 this long to start SOS (0 = instant) */

void HandleSOS(void)
{
    u32 held = 0;

    /* debounce: the press must still be there after the settle time */
    delay_ms(SOS_DEBOUNCE_MS);

    if(READBIT(IOPIN0, 7) != 0)
    {
        /* false trigger / bounce */
        sos_flag = 0;
        EXTINT = (1 << 2);
        return;
    }

    WRITE_LCD_CMD(0x01);
    StrLCD("HOLD SW2 FOR SOS");

    while(READBIT(IOPIN0, 7) == 0 && held < SOS_HOLD_MS)
    {
        delay_ms(10);
        held += 10;
    }

    if(held < SOS_HOLD_MS)
    {
        /* released too early: no SOS */
        delay_ms(SOS_DEBOUNCE_MS);
        sos_flag = 0;
        EXTINT = (1 << 2);
        return;
    }

    /* long enough: wait (max 5 s) for release so the release bounce is not seen as a new press */
    WRITE_LCD_CMD(0xC0);
    StrLCD("RELEASE SW2     ");

    held = 0;
    while(READBIT(IOPIN0, 7) == 0 && held < 5000)
    {
        delay_ms(10);
        held += 10;
    }
    delay_ms(SOS_DEBOUNCE_MS);

    sos_flag = 0;
    EXTINT = (1 << 2);

    /* reads numbers from EEPROM, creates session code; SMS + call are sent by SOS_Task() */
    SOS_Start();
}


/* MAIN FUNCTION */

int main(void)
{
    u32 previous_second = 60;
    u32 was_active = 0;
    u32 current_second;
    u32 init_status;
    /* Initialize peripherals */

    Init_LCD();
    Init_KPM();
    Init_i2c();
    RTC_Init();
    UART0_Init();                /* interrupt driven RX, ring buffer */
    SOS_Init();
    Init_EINT();

    /* EEPROM defaults: on a brand new EEPROM the PRIMARY number becomes
       9502072838 and the message gap its default. The secondary number is
       added later from the SW1 configuration menu. */
    init_status = Settings_Init();
    if(init_status == SETTINGS_INIT_FIRST_RUN || init_status == SETTINGS_INIT_PRIMARY_RESTORED)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("EEPROM INIT DONE");
        WRITE_LCD_CMD(0xC0);
        StrLCD("PRI:");
        StrLCD(DEFAULT_PRIMARY_NUMBER);
        delay_ms(2000);
    }

    /* Initial LCD message */

    WRITE_LCD_CMD(0x01);
    StrLCD("SYSTEM READY");
    delay_ms(1000);

    /* modem check (SOS_Task() retries it later if the modem was not ready yet) */
    WRITE_LCD_CMD(0x01);
    StrLCD("GSM INIT...");
    WRITE_LCD_CMD(0xC0);
    if(GSM_Init())
        StrLCD("GSM READY");
    else
        StrLCD("GSM NOT FOUND");
    delay_ms(1500);
    WRITE_LCD_CMD(0x01);
 	WRITE_LCD_CMD(0x80);
	StrLCD("EEPROM CHECK");
	WRITE_LCD_CMD(0xC0);
	if(!i2c_eepro_present(0x50))
	{
		StrLCD("NOT FOUND");
	}
	else if(!i2c_eepro_selftest(0x50))
	{
		StrLCD("WRITE FAILED");
	}
	else
	{
		StrLCD("FOUND OK");
	}
	delay_ms(1500);	
    /* Main application loop */

    while(1)
    {
        /* SOS has priority over the configuration menu */

        if(sos_flag == 1 && SOS_IsActive() == 0)
        {
            HandleSOS();

            previous_second = 60;
            WRITE_LCD_CMD(0x01);
            DisplayRTC();
        }
        /* (while SOS is active, SOS_Task() handles SW2 = local cancel) */

        /* Configuration is deferred while an SOS is active (spec T14) */

        if(menu_flag == 1 && SOS_IsActive())
        {
            menu_flag = 0;
            EXTINT = (1 << 3);
        }

        /* Check menu interrupt flag */

        if(menu_flag == 1)
        {
            /* Clear interrupt flag */
            delay_ms(30);               /* switch debounce */
            menu_flag = 0;
            EXTINT = (1 << 3);          /* drop bounce-generated pending flag */
            WRITE_LCD_CMD(0x01);
            StrLCD("ENTER PASSWORD");
						WRITE_LCD_CMD(0xC0);
            delay_ms(500);

            /* Password authentication */
            if(CheckPIN())
            {
                WRITE_LCD_CMD(0x01);
                StrLCD("ACCESS GRANTED");
                delay_ms(1000);
                /*
                   ConfigurationMenu() is in menu.c.

                   menu.c calls:
                   NumberMenu() -> number_menu.c
                   RTCMenu()    -> rtc_menu.c
                */

                ConfigurationMenu();
            }
            else
            {
                WRITE_LCD_CMD(0x01);
                StrLCD("ACCESS DENIED");
                delay_ms(1500);
            }

            /*
               Force LCD refresh after exiting
               the configuration menu.
            */
            menu_flag = 0;
            EXTINT = (1 << 3);
            previous_second = 60;
            WRITE_LCD_CMD(0x01);
            DisplayRTC();
        }
        /* SOS session: periodic updates, incoming STOP/STATUS SMS, local cancel */
        SOS_Task();

        if(SOS_IsActive())
        {
            was_active = 1;         /* SOS_Task() owns the LCD now */
        }
        else
        {
            if(was_active)
            {
                was_active = 0;
                previous_second = 60;
                WRITE_LCD_CMD(0x01);
            }

            /* Continuous RTC display */
            current_second = SEC;
            if(current_second != previous_second)
            {
                previous_second = current_second;
                DisplayRTC();
            }
        }
        delay_ms(50);
    }
}
