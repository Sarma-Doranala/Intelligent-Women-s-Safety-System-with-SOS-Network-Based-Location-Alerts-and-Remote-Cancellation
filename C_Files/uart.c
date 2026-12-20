//uart.c
#include <LPC21xx.h>
#include "types.h"
#include "uart_defines.h"
#include "uart.h"

/* RX ring buffer, written by the ISR, read by the main loop */
static volatile u8  rx_buf[UART0_RX_BUF_SIZE];
static volatile u32 rx_head = 0;     /* ISR writes here  */
static volatile u32 rx_tail = 0;     /* main reads here  */

/* UART0 interrupt: move every received byte into the ring buffer */
static void uart0_isr(void) __irq
{
	u32 dummy;
	u32 next;
	u8  b;

	dummy = U0IIR;                   /* reading IIR acknowledges the interrupt */

	while(U0LSR & (1<<DR_BIT))       /* drain the hardware FIFO */
	{
		b = U0RBR;
		next = (rx_head + 1) & (UART0_RX_BUF_SIZE - 1);
		if(next != rx_tail)          /* drop the byte if the buffer is full */
		{
			rx_buf[rx_head] = b;
			rx_head = next;
		}
	}
	VICVectAddr = 0;                 /* end of interrupt */
}

void UART0_SetBaud(u32 baud)
{
	u32 div = PCLK/(16*baud);

	U0LCR |= (1<<DLAB_BIT);
	U0DLL = div;
	U0DLM = div>>8;
	U0LCR &= ~(1<<DLAB_BIT);
}

void UART0_Init(void)
{
	 //cfg p0.0,p0.1 pins as
	 //TXD0 & RXD0 pins respectively
	 PINSEL0&=~((3<<2)|(3<<0));
	 PINSEL0|=TXD0_PIN_FUNC|RXD0_PIN_FUNC;
	 //cfg UxLCR for 8N1,&DLAB sets
	 U0LCR=((1<<DLAB_BIT)|
	        (_8BIT<<WORD_LEN_SEL_BITS));
	 //cfg baudrate
	 U0DLL=DIVISOR;
	 U0DLM=DIVISOR>>8;
	 //reset/clear DLAB bit
	 U0LCR&=~(1<<DLAB_BIT);

	 //enable + reset FIFOs, 1 byte trigger level
	 U0FCR=FIFO_ENABLE_RESET;

	 //RX interrupt through VIC slot UART0_VIC_SLOT
	 VICIntSelect &= ~(1<<UART0_VIC_CHANNEL);        /* IRQ, not FIQ */
	 VICVectAddr2  = (unsigned long)uart0_isr;
	 VICVectCntl2  = (1<<5) | UART0_VIC_CHANNEL;
	 VICIntEnable  = (1<<UART0_VIC_CHANNEL);
	 U0IER = RBR_INT_ENABLE;
}

void UART0_Tx(u8 sDat)
{
   //write to UxTHR,serialization begins
   U0THR=sDat;
   //wait until serialization out completes
   while(((U0LSR>>TEMT_BIT)&1)==0);
}

u32 UART0_RxReady(void)
{
	return (rx_head - rx_tail) & (UART0_RX_BUF_SIZE - 1);
}

s32 UART0_RxGet(void)
{
	u8 b;

	if(rx_head == rx_tail)
		return -1;

	b = rx_buf[rx_tail];
	rx_tail = (rx_tail + 1) & (UART0_RX_BUF_SIZE - 1);
	return b;
}

void UART0_RxFlush(void)
{
	rx_tail = rx_head;
}

u8 UART0_Rx(void)
{
	s32 c;

	//wait until a byte is available in the ring buffer
	while((c = UART0_RxGet()) < 0);
	return (u8)c;
}

void U0_TxStr(s8 *s)
{
	while(*s)
		UART0_Tx(*s++);
}

void U0_TxU32(u32 n)
{
	s32 i=0;	u8 a[10];
	if(n==0)
	{
		UART0_Tx('0');
	}
  else
	{
		while(n>0)
		{
			a[i++]=(n%10)+48;
			n/=10;
		}
		for(--i;i>=0;i--)
		{
			UART0_Tx(a[i]);
		}
	}		
}

void U0_TxS32(s32 n)
{
	if(n<0)
	{
		UART0_Tx('-');
		n=-n;
	}
	U0_TxU32(n);
}

void U0_TxF32(f32 fn,u8 nDP)
{
   u32 n,i;
	 if(fn<0.0)
	 {	 
		 UART0_Tx('-');
		 fn=-fn;
	 }	 
   n=fn;
   U0_TxU32(n);
   UART0_Tx('.');
	 for(i=0;i<nDP;i++)
	 {
		fn=(fn-n)*10;
		n=fn;
    UART0_Tx(n+48);		 
	 }		 
}

s8 * U0_RxStr(void)
{
	static s8 rBuff[100];
  s8 t,i=0;
  while(1)
	{
		t=UART0_Rx();
		rBuff[i]=t;
		UART0_Tx(t);
		if((t=='\n')||(t=='\r'))
		{
			rBuff[i]='\0';
			break;
		}
		i++;
  }
	U0_TxStr("\n\r");
  return rBuff;	
}

