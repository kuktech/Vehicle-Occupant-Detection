#include "hc06.h"

/* HC-06 통신 설정 */
#define HC06_BAUD 9600UL

#define HC06_UBRR \
    ((F_CPU / (16UL * HC06_BAUD)) - 1UL)

/* 수신 버퍼 */
#define RX_BUFFER_SIZE 64

static volatile char rx_buffer[RX_BUFFER_SIZE];

static volatile uint8_t rx_head = 0;
static volatile uint8_t rx_tail = 0;


/* USART0 수신 인터럽트 */
ISR(USART0_RX_vect)
{
    char data = UDR0;

    uint8_t next =
        (rx_head + 1) & (RX_BUFFER_SIZE - 1);

    if (next != rx_tail)
    {
        rx_buffer[rx_head] = data;
        rx_head = next;
    }
}


/* HC-06 초기화 */
void HC06_Init(void)
{
    /* PE0 = RXD0 입력 */
    DDRE &= ~(1 << PE0);

    /* PE1 = TXD0 출력 */
    DDRE |= (1 << PE1);

    /* Baud Rate 설정 */
    UBRR0H = (uint8_t)(HC06_UBRR >> 8);
    UBRR0L = (uint8_t)HC06_UBRR;

    /* 비동기 통신, 8bit, 1 stop, None parity */
    UCSR0A = 0;

    UCSR0C =
        (1 << UCSZ01) |
        (1 << UCSZ00);

    /* 송수신 및 수신 인터럽트 활성화 */
    UCSR0B =
        (1 << RXEN0) |
        (1 << TXEN0) |
        (1 << RXCIE0);
}


/* 문자 송신 */
void HC06_SendChar(char data)
{
    while (!(UCSR0A & (1 << UDRE0)));

    UDR0 = data;
}


/* 문자열 송신 */
void HC06_SendString(const char *str)
{
    while (*str)
    {
        HC06_SendChar(*str++);
    }
}


/* 수신 버퍼에서 문자 읽기 */
uint8_t HC06_ReadByte(char *data)
{
    if (rx_head == rx_tail)
    {
        return 0;
    }

    *data = rx_buffer[rx_tail];

    rx_tail =
        (rx_tail + 1) & (RX_BUFFER_SIZE - 1);

    return 1;
}