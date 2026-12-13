#include "buzzer.h"

#define BUZZER_TIMER_PRESCALER 64UL

void BUZZER_Init(void)
{
    DDRB |= (1 << PB7);

    TCCR2 = 0;
    TCNT2 = 0;

    PORTB &= ~(1 << PB7);
}


/* 지정 주파수 출력 */
void BUZZER_StartTone(uint16_t frequency)
{
    uint32_t compare_value;

    if (frequency == 0)
    {
        BUZZER_Stop();
        return;
    }

    compare_value =
        (F_CPU / (2UL * BUZZER_TIMER_PRESCALER * frequency)) - 1UL;

    if (compare_value > 255UL)
    {
        BUZZER_Stop();
        return;
    }

    TCCR2 = 0;

    OCR2 = (uint8_t)compare_value;
    TCNT2 = 0;

    TCCR2 =
        (1 << WGM21) |
        (1 << COM20) |
        (1 << CS21) |
        (1 << CS20);
}


/* 출력 정지 */
void BUZZER_Stop(void)
{
    TCCR2 = 0;

    PORTB &= ~(1 << PB7);
}