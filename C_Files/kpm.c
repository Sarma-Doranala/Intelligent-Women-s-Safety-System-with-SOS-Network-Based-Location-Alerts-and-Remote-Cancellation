//KPM.c
#include <lpc21xx.h>
#include "kpm.h"
#include "types.h"
#include "delay.h"

#define KEY_DEBOUNCE_MS   20   /* settle time for press and release */

u8 kpmLUT[4][4]={{'1','2','3','/'},
                 {'4','5','6','*'},
                 {'7','8','9','-'},
                 {'C','0','#','+'}};

void Init_KPM(void)
{
	IODIR1|=15<<ROW0;
	IOCLR1=15<<ROW0;          /* all rows low -> any key pulls a column low */
}

/* returns 0 if any key is pressed, 1 if none */
u32 ColScan(void)
{
	if(((IOPIN1>>COL0)&15)<15)
		return 0;
	else
		return 1;
}

u32 RowCheck(void)
{
	u32 rno;
	for(rno=0; rno<4; rno++)
	{
		/* drive only row 'rno' low, keep the other rows high */
		IOPIN1=(IOPIN1&~(15<<ROW0))|((((~(1<<rno))&15))<<ROW0);
		if(ColScan()==0)
			break;
	}
	IOCLR1=15<<ROW0;          /* restore: all rows low */
	return rno;               /* 4 = no row found */
}

u32 ColCheck(void)
{
	u32 cno;
	for(cno=0; cno<4; cno++)
	{
		if(((IOPIN1>>(COL0+cno))&1)==0)
			break;
	}
	return cno;               /* 4 = no column found */
}

/* Debounced, blocking key read: returns one key per physical press */
u32 KeyScan(void)
{
	u32 rno, cno, key;

	while(1)
	{
		/* 1. wait for a press */
		while(ColScan());

		/* 2. press debounce: ignore it if it is gone after the settle time */
		delay_ms(KEY_DEBOUNCE_MS);
		if(ColScan())
			continue;

		/* 3. identify the key */
		rno=RowCheck();
		cno=ColCheck();
		if(rno>3 || cno>3)
			continue;         /* glitch, scan again */

		key=kpmLUT[rno][cno];
		break;
	}

	/* 4. wait for release, then debounce the release as well */
	do
	{
		while(!ColScan());
		delay_ms(KEY_DEBOUNCE_MS);
	}while(!ColScan());

	return key;
}

u32 ReadNum(void)
{
	u8 key;
	u32 sum=0;
	while(1)
	{
		key=KeyScan();
		if(key>='0' && key<='9')
		{
			sum=(sum*10)+(key-48);
		}
		else
			break;
	}
	return sum;
}
