#ifndef I2C_EEPRO_H
#define I2C_EEPRO_H

#include "types.h"

/* 0 = last EEPROM transfer was OK.
   Otherwise the I2C status code (I2STAT) of the step that failed:
     0x20 = EEPROM did not ACK its address for writing (no chip / wrong address / bus problem)
     0x30 = EEPROM NACKed a data or memory-address byte (write protected?)
     0x48 = EEPROM did not ACK its address for reading
     other = unexpected bus state                                              */
extern u8 i2c_eeprom_error;

void i2c_eepro_bytewrite(u8 sAddr, u16 wBufAddr, u8 wByte);

u8 i2c_eepro_randomread(u8 sAddr, u16 rBufAddr);

void i2c_eepro_pagewrite(u8 sAddr,
                         u16 wBufStartAddr,
                         u8 *wP,
                         u8 nBytes);

void i2c_eepro_seqread(u8 sAddr,
                       u16 rBufStartAddr,
                       u8 *rP,
                       u8 nBytes);

u32 i2c_eepro_present(u8 sAddr);
u32 i2c_eepro_selftest(u8 sAddr);
#endif
