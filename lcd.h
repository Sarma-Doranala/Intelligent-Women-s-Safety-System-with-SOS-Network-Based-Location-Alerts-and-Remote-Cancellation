//lcd.h
#ifndef LCD_H
#define LCD_H

#include "types.h"

//LCD pin defines
#define LCD_DATA 16 //p0.16 to p0.23
#define LCD_RW 4 //p0.4
#define LCD_RS 5 //p0.5
#define LCD_EN 6 //p0.6

//LCD_commands
#define CLEAR_LCD 0x01
#define MODE_8BIT_1LINE 0x30
#define MODE_8BIT_2LINE 0x38
#define DISP_OFF 0x08
#define DISP_ON_CUR_OFF 0x0C
#define DISP_ON_CUR_ON 0x0E
#define DISP_ON_CUR_BLINK 0x0F
#define SHIFT_CUR_RIGHT 0x06
#define GOTO_LINE1_POS0 0x80
#define GOTO_LINE2_POS0 0xC0

void Init_LCD(void);
void WRITE_LCD_DATA(u8 ascii);
void WRITE_LCD_CMD(u8 cmd);
void F32LCD(f32 fn, u8 nDP);
void S32LCD(s32 n);
void U32LCD(u32 n);
void StrLCD(u8* str);

#endif
