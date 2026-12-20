//settings.c  -  EEPROM defaults + message gap setting + its LCD menu
//
//EEPROM map (24C256, device 0x50):
//   0x0000 .. 0x000A   PRIMARY number   (10 digits + 0)   - number_menu.c
//   0x0010 .. 0x001A   SECONDARY number (10 digits + 0)   - number_menu.c
//   0x0020 .. 0x0023   settings block   (this file)
//                       [0] magic 0xA5  [1] gap low byte  [2] gap high byte  [3] checksum
//   0x7FF0             self-test byte   - i2c_eeprom.c

#include <LPC21xx.h>
#include <string.h>
#include "types.h"
#include "LCD.h"
#include "KPM.h"
#include "delay.h"
#include "i2c_eeprom.h"
#include "number_menu.h"
#include "settings.h"

#define EEPROM_DEVICE_ADDR   0x50
#define SETTINGS_ADDR        0x0020
#define SETTINGS_LEN         4
#define SETTINGS_MAGIC       0xA5

#define BLOCK_OK             0
#define BLOCK_NO_MAGIC       1      /* never initialised (blank EEPROM)       */
#define BLOCK_CORRUPT        2      /* magic present but checksum/range wrong */
#define BLOCK_I2C_ERR        3

#define GAP_MAX_DIGITS       3      /* 600 -> 3 digits */

static u8 Checksum(u8 lo, u8 hi)
{
    return (u8)(0x5A + lo + hi);
}

static u32 ReadBlock(u32 *seconds)
{
    u8  b[SETTINGS_LEN];
    u32 v;

    i2c_eepro_seqread(EEPROM_DEVICE_ADDR, SETTINGS_ADDR, b, SETTINGS_LEN);
    if(i2c_eeprom_error != 0)
        return BLOCK_I2C_ERR;

    if(b[0] != SETTINGS_MAGIC)
        return BLOCK_NO_MAGIC;

    v = (u32)b[1] | ((u32)b[2] << 8);

    if(b[3] != Checksum(b[1], b[2]) ||
       v < SETTINGS_INTERVAL_MIN_S || v > SETTINGS_INTERVAL_MAX_S)
        return BLOCK_CORRUPT;

    *seconds = v;
    return BLOCK_OK;
}

/* write the block (magic LAST, so a power cut in the middle is detected as
   "not initialised"), read it back and compare. one retry. 1 = OK */
static u32 WriteBlock(u32 seconds)
{
    u8  b[SETTINGS_LEN];
    u8  r[SETTINGS_LEN];
    u32 i;
    u32 attempt;
    u32 ok;

    b[0] = SETTINGS_MAGIC;
    b[1] = (u8)(seconds & 0xFF);
    b[2] = (u8)((seconds >> 8) & 0xFF);
    b[3] = Checksum(b[1], b[2]);

    for(attempt = 0; attempt < 2; attempt++)
    {
        ok = 1;

        /* bytes 1,2,3 first, byte 0 (magic) last */
        for(i = 1; i <= SETTINGS_LEN; i++)
        {
            u32 k = (i == SETTINGS_LEN) ? 0 : i;

            i2c_eepro_bytewrite(EEPROM_DEVICE_ADDR, (u16)(SETTINGS_ADDR + k), b[k]);
            if(i2c_eeprom_error != 0)
            {
                ok = 0;
                break;
            }
        }

        if(ok)
        {
            i2c_eepro_seqread(EEPROM_DEVICE_ADDR, SETTINGS_ADDR, r, SETTINGS_LEN);
            if(i2c_eeprom_error == 0 && memcmp(b, r, SETTINGS_LEN) == 0)
                return 1;
        }
    }
    return 0;
}

u32 Settings_Init(void)
{
    u32 state;
    u32 seconds = 0;
    u8  number[11];

    if(!i2c_eepro_present(EEPROM_DEVICE_ADDR))
        return SETTINGS_INIT_EEPROM_ERR;

    state = ReadBlock(&seconds);

    if(state == BLOCK_I2C_ERR)
        return SETTINGS_INIT_EEPROM_ERR;

    if(state == BLOCK_NO_MAGIC)
    {
        /* brand new EEPROM: factory defaults */
        if(!SavePrimaryNumber((u8 *)DEFAULT_PRIMARY_NUMBER))
            return SETTINGS_INIT_EEPROM_ERR;
        if(!WriteBlock(SETTINGS_INTERVAL_DEFAULT_S))
            return SETTINGS_INIT_EEPROM_ERR;

        return SETTINGS_INIT_FIRST_RUN;
    }

    if(state == BLOCK_CORRUPT)
        WriteBlock(SETTINGS_INTERVAL_DEFAULT_S);        /* only the gap is reset */

    /* the unit must always have a primary number: restore the default if it is gone */
    if(!GetPrimaryNumber(number))
    {
        if(!SavePrimaryNumber((u8 *)DEFAULT_PRIMARY_NUMBER))
            return SETTINGS_INIT_EEPROM_ERR;

        return SETTINGS_INIT_PRIMARY_RESTORED;
    }

    return SETTINGS_INIT_OK;
}

u32 Settings_GetInterval(void)
{
    u32 seconds = 0;

    if(ReadBlock(&seconds) == BLOCK_OK)
        return seconds;

    return SETTINGS_INTERVAL_DEFAULT_S;
}

u32 Settings_SetInterval(u32 seconds)
{
    if(seconds < SETTINGS_INTERVAL_MIN_S || seconds > SETTINGS_INTERVAL_MAX_S)
        return 0;

    return WriteBlock(seconds);
}

/* ---------------------------------------------------------------- */
/* LCD menu                                                         */
/* ---------------------------------------------------------------- */

static void ShowGapRange(void)
{
    U32LCD(SETTINGS_INTERVAL_MIN_S);
    WRITE_LCD_DATA('-');
    U32LCD(SETTINGS_INTERVAL_MAX_S);
}

static void ShowTypedGap(u8 *digits, u32 count)
{
    u32 j;

    WRITE_LCD_CMD(0xC0);
    for(j = 0; j < 16; j++)
        WRITE_LCD_DATA(' ');

    WRITE_LCD_CMD(0xC0);
    for(j = 0; j < count; j++)
        WRITE_LCD_DATA(digits[j]);
}

static void DrawGapHeader(void)
{
    WRITE_LCD_CMD(0x01);
    StrLCD("GAP ");
    ShowGapRange();
    StrLCD(" SEC:");
}

/* Enter the gap on the keypad:  # = save   * = backspace (on an empty line = cancel)
   returns 1 and the value, or 0 if cancelled */
static u32 ReadGapSeconds(u32 *out)
{
    u8  digits[GAP_MAX_DIGITS + 1];
    u32 count = 0;
    u32 value;
    u32 i;
    u32 key;

    DrawGapHeader();
    ShowTypedGap(digits, 0);

    while(1)
    {
        key = KeyScan();

        if(key >= '0' && key <= '9')
        {
            if(count < GAP_MAX_DIGITS)
            {
                digits[count++] = (u8)key;
                WRITE_LCD_DATA((u8)key);
            }
        }
        else if(key == '*')
        {
            if(count == 0)
                return 0;                       /* cancel */

            count--;
            ShowTypedGap(digits, count);
        }
        else if(key == '#')
        {
            if(count == 0)
                continue;

            value = 0;
            for(i = 0; i < count; i++)
                value = (value * 10) + (digits[i] - '0');

            if(value >= SETTINGS_INTERVAL_MIN_S && value <= SETTINGS_INTERVAL_MAX_S)
            {
                *out = value;
                return 1;
            }

            /* out of range: say so, then let the user type again */
            WRITE_LCD_CMD(0x01);
            StrLCD("OUT OF RANGE");
            WRITE_LCD_CMD(0xC0);
            ShowGapRange();
            StrLCD(" SEC");
            delay_ms(1500);

            count = 0;
            DrawGapHeader();
            ShowTypedGap(digits, 0);
        }
    }
}

static void ShowHexByte(u8 v)
{
    u8 h = (u8)(v >> 4);
    u8 l = (u8)(v & 0x0F);

    WRITE_LCD_DATA((u8)(h < 10 ? '0' + h : 'A' + h - 10));
    WRITE_LCD_DATA((u8)(l < 10 ? '0' + l : 'A' + l - 10));
}

static void ChangeGap(void)
{
    u32 seconds;

    if(ReadGapSeconds(&seconds) == 0)
        return;

    WRITE_LCD_CMD(0x01);
    StrLCD("SAVING...");

    if(Settings_SetInterval(seconds))
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("MSG GAP");
        WRITE_LCD_CMD(0xC0);
        StrLCD("UPDATED ");
        U32LCD(seconds);
        StrLCD(" SEC");
    }
    else
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("EEPROM ERROR");
        WRITE_LCD_CMD(0xC0);
        StrLCD("I2C ST=");
        ShowHexByte(i2c_eeprom_error);
        delay_ms(1500);
    }
    delay_ms(1500);
}

static void ViewGap(void)
{
    WRITE_LCD_CMD(0x01);
    StrLCD("MSG GAP:");
    WRITE_LCD_CMD(0xC0);
    U32LCD(Settings_GetInterval());
    StrLCD(" SEC");
    delay_ms(2000);
}

void IntervalMenu(void)
{
    u32 choice;

    while(1)
    {
        WRITE_LCD_CMD(0x01);
        StrLCD("1.CHANGE 2.VIEW");
        WRITE_LCD_CMD(0xC0);
        StrLCD("3.RETURN");

        choice = KeyScan();

        switch(choice)
        {
            case '1':
                ChangeGap();
                break;

            case '2':
                ViewGap();
                break;

            case '3':
                return;                 /* back to ConfigurationMenu() */
        }
    }
}
