#include "motor.h"

/* Timer1 PWM 초기화 */
void MOTOR_Init(void)
{
    /* 모터 출력 핀 초기 상태 LOW */
    MOTOR_DIR_PORT &= ~(1 << MOTOR_DIR_PIN);
    MOTOR_PWM_PORT &= ~(1 << MOTOR_PWM_PIN);

    /* 출력 설정 */
    MOTOR_DIR_DDR |= (1 << MOTOR_DIR_PIN);
    MOTOR_PWM_DDR |= (1 << MOTOR_PWM_PIN);

    /* Timer1 정지 및 초기화 */
    TCCR1A = 0;
    TCCR1B = 0;

    TCNT1 = 0;

    /* PWM 주기 설정 */
    ICR1 = MOTOR_PWM_TOP;

    /* 초기 듀티비 0% */
    OCR1A = 0;

    /*
     * Timer1 Fast PWM Mode 14
     * TOP = ICR1
     * OC1A Non-Inverting
     * Prescaler = 8
     */
    TCCR1A =
        (1 << COM1A1) |
        (1 << WGM11);

    TCCR1B =
        (1 << WGM13) |
        (1 << WGM12) |
        (1 << CS11);
}


/* 모터 구동 */
void MOTOR_Start(void)
{
    /* M1A LOW 유지 */
    MOTOR_DIR_PORT &= ~(1 << MOTOR_DIR_PIN);

    /* PWM 듀티비 설정 */
    OCR1A =
        (uint16_t)(
            ((uint32_t)(MOTOR_PWM_TOP + 1U)
            * MOTOR_PWM_DUTY_PERCENT) / 100U
        );
}


/* 모터 정지 */
void MOTOR_Stop(void)
{
    /* PWM 출력 0% */
    OCR1A = 0;
}