
#include "ultrasonic.h"

#define US_TIMEOUT_TICKS \
    ((uint16_t)((F_CPU / 8UL) * 30UL / 1000UL))

#define US_ECHO_MASK (1 << US_ECHO_PIN)

void US_Init(void)
{
    // PORTC 외부 메모리 인터페이스 비활성화
    MCUCR &= ~(1 << SRE);

    // TRIG: 출력
    US_TRIG_DDR |= (1 << US_TRIG_PIN);

    // ECHO: 입력
    US_ECHO_DDR &= ~(1 << US_ECHO_PIN);

    US_TRIG_PORT &= ~(1 << US_TRIG_PIN);
    US_ECHO_PORT &= ~(1 << US_ECHO_PIN);

    // Timer3 Normal Mode
    TCCR3A = 0;
    TCCR3B = 0;
    TCNT3 = 0;
}

US_Status US_ReadDistance(uint16_t *distance_tenths_cm)
{
    uint16_t ticks;
    uint32_t pulse_us;

    // 이전 측정의 ECHO가 아직 HIGH라면 오류
    if (PINC & US_ECHO_MASK)
    {
        return US_ECHO_STUCK;
    }

    // TRIG 펄스 발생
    US_TRIG_PORT &= ~(1 << US_TRIG_PIN);
    _delay_us(2);

    US_TRIG_PORT |= (1 << US_TRIG_PIN);
    _delay_us(10);

    US_TRIG_PORT &= ~(1 << US_TRIG_PIN);

    // ECHO 상승 대기
    TCNT3 = 0;
    TCCR3B = (1 << CS31);

    while (!(PINC & US_ECHO_MASK))
    {
        if (TCNT3 >= US_TIMEOUT_TICKS)
        {
            TCCR3B = 0;
            return US_NO_ECHO;
        }
    }

    // ECHO HIGH 펄스 폭 측정
    TCNT3 = 0;

    while (PINC & US_ECHO_MASK)
    {
        if (TCNT3 >= US_TIMEOUT_TICKS)
        {
            TCCR3B = 0;
            return US_NO_ECHO;
        }
    }

    ticks = TCNT3;
    TCCR3B = 0;

    // Timer3 tick -> us
    pulse_us = ((uint32_t)ticks * 8UL * 1000UL)
               / (F_CPU / 1000UL);

    // 거리 계산: 0.1cm 단위, 반올림 적용
    *distance_tenths_cm =
        (uint16_t)((pulse_us * 10UL + 29UL) / 58UL);

    return US_OK;
}
