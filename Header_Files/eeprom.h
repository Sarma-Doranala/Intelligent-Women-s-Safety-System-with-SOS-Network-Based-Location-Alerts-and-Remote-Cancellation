
#ifndef EEPROM_H
#define EEPROM_H

#include "types.h"

void i2c_eepro_bytewrite(u8 sAddr, u16 addr, u8 data);

u8 i2c_eepro_randomread(u8 sAddr, u16 addr);

void EEPROM_SaveNumber(u8 *number);

void EEPROM_ReadNumber(u8 *number);

#endif
