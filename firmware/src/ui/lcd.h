#ifndef LCD_H
#define LCD_H

#include "common.h"

typedef unsigned char Byte;

void LCD_Data(Byte ch);
void LCD_Comm(Byte ch);
void LCD_delay(Byte ms);
void LCD_CHAR(Byte c);
void LCD_Str(Byte *str);
void LCD_Pos(unsigned char col, unsigned char row);
void LCD_Clear(void);
void PortInit(void);
void LCD_Init(void);
void LCD_Shift(char p);
void Cursor_Home(void);
void Cursor_shift(Byte p);

#endif