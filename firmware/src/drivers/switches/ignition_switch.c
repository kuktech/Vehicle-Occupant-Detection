#include "ignition_switch.h"

/* ADC 변환 */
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
}


/* ADC2 원시값 측정 */
uint16_t IGNITION_ReadADC(void)
{
    uint8_t previous_admux;
    uint16_t adc_value;

    /* 기존 ADC 설정 저장 */
    previous_admux = ADMUX;

    /*
     * AVCC 기준전압 선택
     * ADC2 채널 선택
     * ADLAR = 0
     */
    ADMUX = (1 << REFS0) | (1 << MUX1);

    /* 채널 및 기준전압 변경 후 첫 변환 폐기 */
    (void)IGNITION_ADC_Convert();

    /* 실제 측정 */
    adc_value = IGNITION_ADC_Convert();

    /* 기존 ADC 설정 복구 */
    ADMUX = previous_admux;

    /* 기준전압 변경 후 첫 변환 폐기 */
    (void)IGNITION_ADC_Convert();

    return adc_value;
}


/* ADC값 -> 전압(mV) */
uint16_t IGNITION_ReadVoltage_mV(void)
{
    uint16_t adc_value;
    uint32_t voltage;

    adc_value = IGNITION_ReadADC();

    voltage =
        ((uint32_t)adc_value * IGNITION_ADC_REFERENCE_MV + 511UL)
        / 1023UL;

    return (uint16_t)voltage;
}