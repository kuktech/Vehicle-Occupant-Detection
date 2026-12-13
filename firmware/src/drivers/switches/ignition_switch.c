#include "ignition_switch.h"

/* 이전 시동 상태 */
static IgnitionState previous_state = IGNITION_UNKNOWN;


/* ADC 변환: 외부 접근 불가 */
static uint16_t IGNITION_ADC_Convert(void)
{
    ADCSRA |= (1 << ADSC);

    while (ADCSRA & (1 << ADSC));

    return ADC;
}


/* 초기화 */
void IGNITION_Init(void)
{
    /* PF2(ADC2) 입력 설정 */
    DDRF &= ~(1 << IGNITION_ADC_PIN);

    /* 내부 Pull-up 비활성화 */
    PORTF &= ~(1 << IGNITION_ADC_PIN);

    /* 시동 상태 초기화 */
    previous_state = IGNITION_UNKNOWN;
}


/* 시동 상태 판정 */
IgnitionState IGNITION_ReadState(void)
{
    uint8_t previous_admux;
    uint16_t adc_value;

    /* 기존 ADC 설정 저장 */
    previous_admux = ADMUX;

    /* AVCC 기준전압, ADC2 선택 */
    ADMUX = (1 << REFS0) | (1 << MUX1);

    /* 첫 번째 변환 폐기 */
    (void)IGNITION_ADC_Convert();

    /* 실제 ADC 측정 */
    adc_value = IGNITION_ADC_Convert();

    /* 기존 ADC 설정 복구 */
    ADMUX = previous_admux;

    /* 기준전압 및 채널 복구 후 첫 변환 폐기 */
    (void)IGNITION_ADC_Convert();

    /* 시동 ON */
    if (adc_value >= IGNITION_ADC_ON_THRESHOLD)
    {
        previous_state = IGNITION_ON;
    }

    /* 시동 OFF */
    else if (adc_value <= IGNITION_ADC_OFF_THRESHOLD)
    {
        previous_state = IGNITION_OFF;
    }

    /*
     * 21~999:
     * 이전 시동 상태 유지
     */

    return previous_state;
}