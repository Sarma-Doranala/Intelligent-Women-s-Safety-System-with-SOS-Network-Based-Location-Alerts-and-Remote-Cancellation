#include "i2c_defines.h"
#include <lpc21xx.h>
#include "types.h"
void Init_i2c(void)

{

	PINSEL0 &=~((3<<4)|(3<<6));

	PINSEL0|=SDA_PIN_FUNC|SCL_PIN_FUNC;

	I2SCLL=DIVIDER;

	I2SCLH=DIVIDER;

	I2CONSET=1<<I2EN_BIT;

}


void i2c_start(void)

{

	I2CONSET=1<<STA_BIT;

	while(((I2CONSET>>SI_BIT)&1)==0);

	I2CONCLR=1<<STAC_BIT;

}


void i2c_restart(void)

{

	I2CONSET=1<<STA_BIT;

	I2CONCLR=1<<SIC_BIT;

	while(((I2CONSET>>SI_BIT)&1)==0);

	I2CONCLR=1<<STAC_BIT;

}


void i2c_write(u8 data)

{

	I2DAT=data;

	I2CONCLR=1<<SIC_BIT;

	while(((I2CONSET>>SI_BIT)&1)==0);

}


void i2c_stop(void)

{

	u32 t=200000;

	I2CONSET=1<<STO_BIT;

	I2CONCLR=1<<SIC_BIT;

	/* wait until the STOP condition has really gone out on the bus
	   (hardware clears STO). Without this, a following i2c_start()
	   can collide with the STOP that is still being sent. */
	while((I2CONSET&(1<<STO_BIT)) && --t);

}


u8 i2c_ack(void)

{

	I2CONSET=1<<AA_BIT;

	I2CONCLR=1<<SIC_BIT;

	while(((I2CONSET>>SI_BIT)&1)==0);

	I2CONCLR=1<<AAC_BIT;

	return I2DAT;

}


u8 i2c_nack(void)

{

	I2CONCLR=1<<AAC_BIT;

	I2CONCLR=1<<SIC_BIT;

	while(((I2CONSET>>SI_BIT)&1)==0);

  return I2DAT;

}
