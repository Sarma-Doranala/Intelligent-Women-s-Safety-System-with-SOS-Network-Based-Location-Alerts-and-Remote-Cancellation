
#include "types.h"
#include "i2c.h"
#include "i2c_eeprom.h"
#include "eeprom.h"
#include "delay.h"

#define EEPROM_SA       0x50
#define EEPROM_ADDRESS  0x0010
#define NUMBER_LENGTH   10
#define PIN 6
void EEPROM_SaveNumber(u8 *number)
{
    u32 i;

    for(i = 0; i < NUMBER_LENGTH; i++)
    {
        i2c_eepro_bytewrite(
            EEPROM_SA,
            EEPROM_ADDRESS + i,
            number[i]
        );

        // EEPROM internal write cycle
        delay_ms(10);
    }

    // Null terminator
    i2c_eepro_bytewrite(
        EEPROM_SA,
        EEPROM_ADDRESS + NUMBER_LENGTH,
        '\0'
    );

    delay_ms(10);
}

void EEPROM_ReadNumber(u8 *number)
{
    i2c_eepro_seqread(EEPROM_SA,EEPROM_ADDRESS,number,NUMBER_LENGTH
    );

    number[NUMBER_LENGTH] = '\0';
}
