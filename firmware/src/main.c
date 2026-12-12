#include "common.h"


#include <avr/io.h>
#include <util/delay.h>

#define UART1_BAUD 115200UL
#define UART1_UBRR ((F_CPU / (16UL * UART1_BAUD)) - 1)

void UART1_Init(void)
{
    // PD2(RXD1): Input
    // PD3(TXD1): Output
    DDRD &= ~(1 << PD2);
    DDRD |= (1 << PD3);

    // Baud rate 설정
    UBRR1H = (uint8_t)(UART1_UBRR >> 8);
    UBRR1L = (uint8_t)UART1_UBRR;

    // 비동기, 8비트 데이터, 패리티 없음, 1 Stop bit
    UCSR1A = 0x00;
    UCSR1B = (1 << RXEN1) | (1 << TXEN1);
    UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);
}

void UART1_Transmit(char data)
{
    // 송신 버퍼가 빌 때까지 대기
    while (!(UCSR1A & (1 << UDRE1)));

    UDR1 = data;
}

void UART1_Print(const char *str)
{
    while (*str)
    {
        UART1_Transmit(*str++);
    }
}

int main(void)
{
    UART1_Init();

    while (1)
    {
        UART1_Print("ATmega128 USART1 Test OK\r\n");

        _delay_ms(1000);
    }
}
