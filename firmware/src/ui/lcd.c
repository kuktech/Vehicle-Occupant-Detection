#include "lcd.h"

typedef unsigned char Byte;

void PortInit(void)
{
	DDRA = 0xFF; // PORTA를 출력으로
	DDRG = 0x0F; // PORTG의 하위 4비트를 출력으로
}

void LCD_Data(Byte ch)
{
	LCD_CTRL |= (1 << LCD_RS); // RS=1, R/W=0으로 데이터 쓰기 사이클
	LCD_CTRL &= ~(1 << LCD_RW);
	LCD_CTRL |= (1 << LCD_EN); // LCD Enable
	_delay_us(50); // 시간 지연
	LCD_WDATA = ch; // 데이터 출력
	_delay_us(50); // 시간 지연
	LCD_CTRL &= ~(1 << LCD_EN); // LCD Disable
}

void LCD_Comm(Byte ch)
{
	LCD_CTRL &= ~(1 << LCD_RS); // RS=R/W=0으로 명령어 쓰기 사이클
	LCD_CTRL &= ~(1 << LCD_RW);
	LCD_CTRL |= (1 << LCD_EN); // LCD Enable
	_delay_us(50); // 시간 지연
	LCD_WINST = ch; // 명령어 쓰기
	_delay_us(50); // 시간 지연
	LCD_CTRL &= ~(1 << LCD_EN); // LCD Disable
}


void LCD_CHAR(Byte c) // 한 문자 출력
{
	LCD_Data(c);
	_delay_ms(1);
}

void LCD_Str(Byte *str) // 문자열 출력
{
	while(*str != 0) {
		LCD_CHAR(*str);
		str++;
	}
}

void LCD_Pos(unsigned char col, unsigned char row) // LCD 포지션 설정
{
	LCD_Comm(0x80|(0x40*col + row)); // row = 문자행, col = 문자열
}

/*
void LCD_Pos(unsigned char row, unsigned char col) // LCD 포지션 설정
{
	// 0번째 행일 경우 0x80부터 시작, 1번째 행일 경우 0xC0부터 시작
	if (row == 0)
	{
		LCD_Comm(0x80 | (col & 0x0F));  // 첫 번째 줄 주소 범위: 0x80 ~ 0x8F
	}
	else if (row == 1)
	{
		LCD_Comm(0xC0 | (col & 0x0F));  // 두 번째 줄 주소 범위: 0xC0 ~ 0xCF
	}
}*/

void Cursor_Home(void)
{
	LCD_Comm(0x02); // Cursor Home
	_delay_ms(2); // 2ms 지연
}

void LCD_Clear(void) // 화면 클리어 (1)
{
	LCD_Comm(0x01);
	_delay_ms(2);
}

void LCD_Shift(char p) // 디스플레이 시프트 (5)
{
	// 표시 화면 전체를 오른쪽으로 이동
	if(p == RIGHT) {
		LCD_Comm(0x1C);
		_delay_ms(1); // 시간 지연
	}
	// 표시 화면 전체를 왼쪽으로 이동
	else if(p == LEFT) {
		LCD_Comm(0x18);
		_delay_ms(1);
	}
}

void Cursor_shift(Byte p)
{
	if(p == RIGHT) {
		LCD_Comm(0x14);
		_delay_ms(1);
	}
	else if(p == LEFT) {
		LCD_Comm(0x10);
		_delay_ms(1);
	}
}

void LCD_Init(void) 	// LCD 초기화
{
	PortInit();
	
	LCD_Comm(0x30);		// 초기화 Set, 데이터 길이 8Bit 설정, 표시라인 1행 설정
	_delay_us(4100);    // 4.1ms 지연
	LCD_Comm(0x30);   	// 초기화 Set, 데이터 길이 8Bit 설정, 표시라인 1행 설정
	_delay_us(100); 	// 100us 지연
	LCD_Comm(0x30); 	// 초기화 Set, 데이터 길이 8Bit 설정, 표시라인 1행 설정
	_delay_us(100); 	// 100us 지연
	LCD_Comm(0x38); 	// 초기화 Set, 데이터 길이 8Bit, 표시라인 2행 사용을 위한 기능 설정
	_delay_us(1000); 	// 명령을 처리 하는데 최소 40us 지연이 발생하기에 여유를 고려하여 설정
	LCD_Comm(0x0e); 	// Display ON, Cursor On, Blink Off
	_delay_us(1000); 	// 40㎲ 이상을 기다림
	LCD_Comm(0x01); 	// LCD Clear
	_delay_us(2000); 	// 1.64㎳ 이상을 기다림
	LCD_Comm(0x06); 	// Cursor Entry Mode Set, 표시 위치 +1씩 증가
	_delay_us(1000); 	// 40㎲ 이상을 기다림
}





#ifndef LCD_H
#define LCD_H

#include "common.h"

void LCD_Init(void);
void LCD_Clear(void);
void LCD_CHAR(uint8_t c);
void LCD_Str(const char *str);
void LCD_Pos(uint8_t row, uint8_t col);

#endif