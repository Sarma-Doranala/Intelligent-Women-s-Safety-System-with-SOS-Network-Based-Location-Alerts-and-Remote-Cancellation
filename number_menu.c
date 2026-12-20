//number_menu.c

#include <LPC21xx.h>
#include "types.h"
#include "LCD.h"
#include "KPM.h"
#include "delay.h"
#include "number_menu.h"
#include "i2c_eeprom.h"

#define EEPROM_DEVICE_ADDR     0x50
#define PRIMARY_NUM_ADDR       0x0000
#define SECONDARY_NUM_ADDR     0x0010
#define PHONE_LENGTH           10
#define PHONE_BUFFER_SIZE      11

u8 primary_number[PHONE_BUFFER_SIZE];
u8 secondary_number[PHONE_BUFFER_SIZE];

/* Redraw the digits typed so far on line 2 */

static void ShowTypedDigits(u8 *number, u32 count)
{
    u32 j;

    WRITE_LCD_CMD(0xC0);
    for(j = 0; j < 16; j++)
        WRITE_LCD_DATA(' ');

    WRITE_LCD_CMD(0xC0);
    for(j = 0; j < count; j++)
        WRITE_LCD_DATA(number[j]);
}

/* Read 10 digits from keypad
   # = Save (only when 10 digits are entered)
   * = Backspace
   Key bounce is handled inside KeyScan().
*/

static u32 ReadPhoneNumber(u8 *number)
{
    u32 i;
    u32 key;

    for(i = 0; i < PHONE_BUFFER_SIZE; i++)
        number[i] = '\0';

    i = 0;
    ShowTypedDigits(number, 0);

    while(1)
    {
        key = KeyScan();

        if(key >= '0' && key <= '9')
        {
            if(i < PHONE_LENGTH)
            {
                number[i] = (u8)key;
                WRITE_LCD_DATA((u8)key);
                i++;
            }
        }
        else if(key == '*')
        {
            if(i > 0)
            {
                i--;
                number[i] = '\0';
                ShowTypedDigits(number, i);
            }
        }
        else if(key == '#')
        {
            if(i == PHONE_LENGTH)
            {
                number[PHONE_LENGTH] = '\0';
                return 1;
            }

            /* not enough digits: tell the user, then restore the digits */
            WRITE_LCD_CMD(0xC0);
            StrLCD("NEED 10 DIGITS  ");
            delay_ms(800);
            ShowTypedDigits(number, i);
        }
    }
}

/* Read primary and secondary numbers from EEPROM */

static void ReadSavedNumbers(void)
{
    i2c_eepro_seqread(
        EEPROM_DEVICE_ADDR,
        PRIMARY_NUM_ADDR,
        primary_number,
        PHONE_BUFFER_SIZE
    );

    i2c_eepro_seqread(
        EEPROM_DEVICE_ADDR,
        SECONDARY_NUM_ADDR,
        secondary_number,
        PHONE_BUFFER_SIZE
    );

    primary_number[PHONE_LENGTH] = '\0';
    secondary_number[PHONE_LENGTH] = '\0';
}

/* 1 if the first 10 bytes are all ASCII digits */

static u32 IsValidNumber(u8 *number)
{
    u32 i;

    for(i = 0; i < PHONE_LENGTH; i++)
    {
        if(number[i] < '0' || number[i] > '9')
            return 0;
    }
    return 1;
}

/* Used by the SOS routine */

u32 GetPrimaryNumber(u8 *buf)
{
    i2c_eepro_seqread(
        EEPROM_DEVICE_ADDR,
        PRIMARY_NUM_ADDR,
        buf,
        PHONE_BUFFER_SIZE
    );

    buf[PHONE_LENGTH] = '\0';

    return IsValidNumber(buf);
}

u32 GetSecondaryNumber(u8 *buf)
{
    i2c_eepro_seqread(
        EEPROM_DEVICE_ADDR,
        SECONDARY_NUM_ADDR,
        buf,
        PHONE_BUFFER_SIZE
    );

    buf[PHONE_LENGTH] = '\0';

    return IsValidNumber(buf);
}

/* Display one saved number */

static void DisplayOneNumber(u8 *number, u8 *title)
{
    WRITE_LCD_CMD(0x01);
    StrLCD((u8 *)title);

    WRITE_LCD_CMD(0xC0);

    if(IsValidNumber(number))
        StrLCD(number);
    else
        StrLCD("NOT SET");

    delay_ms(2000);
}

/* two hex digits on the LCD (used for error codes) */

static void ShowHexByte(u8 v)
{
    u8 h = (u8)(v >> 4);
    u8 l = (u8)(v & 0x0F);

    WRITE_LCD_DATA((u8)(h < 10 ? '0' + h : 'A' + h - 10));
    WRITE_LCD_DATA((u8)(l < 10 ? '0' + l : 'A' + l - 10));
}

/* Write PHONE_BUFFER_SIZE bytes one by one (works for any EEPROM page size),
   read them back and compare.
   Returns 0 = OK, 1 = I2C error (code in i2c_eeprom_error),
           2 = data mismatch (*bad_index = first wrong byte, *bad_value = what was read) */

static u32 WriteAndVerify(u16 addr, u8 *data, u32 *bad_index, u8 *bad_value)
{
    u8 readback[PHONE_BUFFER_SIZE];
    u32 i;

    for(i = 0; i < PHONE_BUFFER_SIZE; i++)
    {
        i2c_eepro_bytewrite(EEPROM_DEVICE_ADDR, (u16)(addr + i), data[i]);
        if(i2c_eeprom_error != 0)
            return 1;
    }

    i2c_eepro_seqread(EEPROM_DEVICE_ADDR, addr, readback, PHONE_BUFFER_SIZE);
    if(i2c_eeprom_error != 0)
        return 1;

    for(i = 0; i < PHONE_BUFFER_SIZE; i++)
    {
        if(data[i] != readback[i])
        {
            *bad_index = i;
            *bad_value = readback[i];
            return 2;
        }
    }
    return 0;
}

/* Public: store a 10 digit number in the PRIMARY slot (used for the factory default) */

u32 SavePrimaryNumber(u8 *number10)
{
    u8  buf[PHONE_BUFFER_SIZE];
    u32 i;
    u32 bad_index = 0;
    u8  bad_value = 0;
    u32 result;

    for(i = 0; i < PHONE_LENGTH; i++)
        buf[i] = number10[i];
    buf[PHONE_LENGTH] = '\0';

    result = WriteAndVerify(PRIMARY_NUM_ADDR, buf, &bad_index, &bad_value);
    if(result != 0)
        result = WriteAndVerify(PRIMARY_NUM_ADDR, buf, &bad_index, &bad_value);

    return (result == 0);
}

/* Change selected number.
   The number is written ONLY at eeprom_address (primary 0x0000 or
   secondary 0x0010), read back and verified.
   On success LCD shows:   line1 = PRIMARY / SECONDARY
                           line2 = UPDATED
*/

static void ChangePhoneNumber(u16 eeprom_address, u8 *title)
{
    u8 new_number[PHONE_BUFFER_SIZE];
    u32 result;
    u32 bad_index = 0;
    u8 bad_value = 0;

    WRITE_LCD_CMD(0x01);
    StrLCD((u8 *)title);

    if(ReadPhoneNumber(new_number) == 0)
        return;

    new_number[PHONE_LENGTH] = '\0';

    WRITE_LCD_CMD(0x01);
    StrLCD("SAVING...");

    /* Write only to the selected EEPROM address, read back and verify.
       One retry before reporting an error. */

    result = WriteAndVerify(eeprom_address, new_number, &bad_index, &bad_value);
    if(result != 0)
        result = WriteAndVerify(eeprom_address, new_number, &bad_index, &bad_value);

    WRITE_LCD_CMD(0x01);

    if(result == 0)
    {
        if(eeprom_address == PRIMARY_NUM_ADDR)
            StrLCD("PRIMARY");
        else
            StrLCD("SECONDARY");

        WRITE_LCD_CMD(0xC0);
        StrLCD("UPDATED");
    }
    else
    {
        StrLCD("EEPROM ERROR");
        WRITE_LCD_CMD(0xC0);

        if(result == 1)
        {
            StrLCD("I2C ST=");              /* see i2c_eeprom.h for codes */
            ShowHexByte(i2c_eeprom_error);
        }
        else
        {
            StrLCD("VERIFY @");
            WRITE_LCD_DATA((u8)('0' + bad_index / 10));
            WRITE_LCD_DATA((u8)('0' + bad_index % 10));
            StrLCD(" R=");
            ShowHexByte(bad_value);
        }
        delay_ms(2500);
    }

    delay_ms(1500);
}

/* Number configuration menu */

void NumberMenu(void)
{
    u32 choice;

    while(1)
    {
        WRITE_LCD_CMD(0x01);

        StrLCD("1.PRIMARY 2.SEC");

        WRITE_LCD_CMD(0xC0);

        StrLCD("3.VIEW 4.RETURN");

        choice = KeyScan();

        switch(choice)
        {
            case '1':
                ChangePhoneNumber(
                    PRIMARY_NUM_ADDR,
                    "PRIMARY NUMBER:"
                );
                break;

            case '2':
                ChangePhoneNumber(
                    SECONDARY_NUM_ADDR,
                    "SECONDARY NO:"
                );
                break;

            case '3':
                ReadSavedNumbers();
                DisplayOneNumber(
                    primary_number,
                    "PRIMARY NUMBER:"
                );

                DisplayOneNumber(
                    secondary_number,
                    "SECONDARY NO:"
                );
                break;

            case '4':
                return;          /* back to ConfigurationMenu() */
        }
    }
}
