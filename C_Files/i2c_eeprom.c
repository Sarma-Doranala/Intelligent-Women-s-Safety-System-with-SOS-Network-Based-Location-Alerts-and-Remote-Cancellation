#include <lpc21xx.h>
#include "types.h"
#include "i2c.h"
#include "i2c_eeprom.h"
#include "delay.h"

#define I2C_STAT_START        0x08   /* START transmitted                  */
#define I2C_STAT_RESTART      0x10   /* repeated START transmitted         */
#define I2C_STAT_SLAW_ACK     0x18   /* SLA+W transmitted, ACK received    */
#define I2C_STAT_DATA_ACK     0x28   /* data byte transmitted, ACK received*/
#define I2C_STAT_SLAR_ACK     0x40   /* SLA+R transmitted, ACK received    */
#define EEPROM_TEST_ADDR 0x7FF0 /* a spare byte near the end of the 32 KB */

#define EEPROM_WRITE_WAIT_MS  5      /* AT24C256 tWR = 5 ms max            */
#define EEPROM_POLL_TRIES     100    /* ACK polling, ~100 ms worst case    */

u8 i2c_eeprom_error = 0;

/* Remember the first failure only, so the caller sees the real cause */
static void eeprom_fail(u8 status)
{
    if(i2c_eeprom_error == 0)
        i2c_eeprom_error = status;
}

/* 1 if I2STAT equals 'expected', else record the error and return 0 */
static u8 eeprom_expect(u8 expected)
{
    u8 st = (u8)(I2STAT & 0xF8);

    if(st == expected)
        return 1;

    eeprom_fail(st);
    return 0;
}

/* Wait for the internal write cycle to finish.
   First a fixed wait (the chip cannot be ready earlier), then ACK polling.
   Returns 1 when the EEPROM answers, 0 on timeout. */
static u8 i2c_eepro_waitready(u8 sAddr)
{
    u32 tries;

    delay_ms(EEPROM_WRITE_WAIT_MS);

    for(tries = 0; tries < EEPROM_POLL_TRIES; tries++)
    {
        i2c_start();
        i2c_write(sAddr << 1);               /* SLA+W */

        if((I2STAT & 0xF8) == I2C_STAT_SLAW_ACK)
        {
            i2c_stop();
            delay_us(50);
            return 1;                        /* write cycle finished */
        }

        i2c_stop();
        delay_ms(1);                         /* still busy, retry */
    }

    eeprom_fail(0xFE);                       /* never became ready */
    return 0;
}

/* Send START + SLA+W + 16-bit memory address.
   Returns 1 if the EEPROM ACKed everything; on failure the bus is released. */
static u8 eeprom_begin_write(u8 sAddr, u16 addr)
{
    i2c_start();
    if(!eeprom_expect(I2C_STAT_START))
        goto fail;

    i2c_write(sAddr << 1);                   /* slave address + write */
    if(!eeprom_expect(I2C_STAT_SLAW_ACK))
        goto fail;

    i2c_write(addr >> 8);                    /* memory address high byte */
    if(!eeprom_expect(I2C_STAT_DATA_ACK))
        goto fail;

    i2c_write(addr);                         /* memory address low byte */
    if(!eeprom_expect(I2C_STAT_DATA_ACK))
        goto fail;

    return 1;

fail:
    i2c_stop();
    return 0;
}

/* Send START + SLA+W + address, then repeated START + SLA+R */
static u8 eeprom_begin_read(u8 sAddr, u16 addr)
{
    if(!eeprom_begin_write(sAddr, addr))
        return 0;

    i2c_restart();
    if(!eeprom_expect(I2C_STAT_RESTART))
        goto fail;

    i2c_write((sAddr << 1) | 1);             /* slave address + read */
    if(!eeprom_expect(I2C_STAT_SLAR_ACK))
        goto fail;

    return 1;

fail:
    i2c_stop();
    return 0;
}

/* Write a single byte into EEPROM */
void i2c_eepro_bytewrite(u8 sAddr, u16 wBufAddr, u8 wByte)
{
    i2c_eeprom_error = 0;

    if(!eeprom_begin_write(sAddr, wBufAddr))
        return;

    i2c_write(wByte);                        /* data byte */
    eeprom_expect(I2C_STAT_DATA_ACK);

    i2c_stop();

    i2c_eepro_waitready(sAddr);              /* EEPROM write cycle */
}

/* Read a single byte from EEPROM */
u8 i2c_eepro_randomread(u8 sAddr, u16 rBufAddr)
{
    u8 dat = 0;

    i2c_eeprom_error = 0;

    if(!eeprom_begin_read(sAddr, rBufAddr))
        return 0;

    dat = i2c_nack();                        /* read final byte and send NACK */
    i2c_stop();
    return dat;
}

/* Write multiple bytes into EEPROM (must not cross a page boundary) */
void i2c_eepro_pagewrite(u8 sAddr,
                         u16 wBufStartAddr,
                         u8 *wP,
                         u8 nBytes)
{
    u8 i;

    i2c_eeprom_error = 0;

    if(nBytes == 0)
        return;

    if(!eeprom_begin_write(sAddr, wBufStartAddr))
        return;

    for(i = 0; i < nBytes; i++)
    {
        i2c_write(wP[i]);                    /* data bytes */
        if(!eeprom_expect(I2C_STAT_DATA_ACK))
            break;
    }

    i2c_stop();

    i2c_eepro_waitready(sAddr);              /* EEPROM write cycle */
}

/* Read multiple bytes from EEPROM */
void i2c_eepro_seqread(u8 sAddr,
                       u16 rBufStartAddr,
                       u8 *rP,
                       u8 nBytes)
{
    u8 i;

    i2c_eeprom_error = 0;

    if(nBytes == 0)
        return;

    for(i = 0; i < nBytes; i++)              /* defined contents on failure */
        rP[i] = 0xFF;

    if(!eeprom_begin_read(sAddr, rBufStartAddr))
        return;

    for(i = 0; i < (nBytes - 1); i++)
    {
        rP[i] = i2c_ack();                   /* read byte and send ACK */
    }
    rP[i] = i2c_nack();                      /* read final byte and send NACK */
    i2c_stop();
}

u32 i2c_eepro_present(u8 sAddr)
{
    u32 ack;
    i2c_start();
    i2c_write(sAddr << 1); /* SLA+W */
    ack = ((I2STAT & 0xF8) == I2C_STAT_SLAW_ACK);
    i2c_stop();
    delay_us(50);
    return ack;
}

/* 1 = a byte can be written and read back (so WP is not blocking writes).
   The original value is restored afterwards. */

u32 i2c_eepro_selftest(u8 sAddr)
{
    u8 old;
    u8 test;
    u8 back;
    old = i2c_eepro_randomread(sAddr, EEPROM_TEST_ADDR);
    test = (u8)(~old);
    i2c_eepro_bytewrite(sAddr, EEPROM_TEST_ADDR, test);
    back = i2c_eepro_randomread(sAddr, EEPROM_TEST_ADDR);
    i2c_eepro_bytewrite(sAddr, EEPROM_TEST_ADDR, old); /* restore */
    return (back == test);
}