#include "temperature.h"

/* ADC 초기화 */
void TEMP_Init(void)
{
    /* PF1(ADC1) 입력 설정 */
    DDRF &= ~(1 << PF1);

    /* 내부 Pull-up 비활성화 */
    PORTF &= ~(1 << PF1);


    /* ADC 기준전압 : 내부 2.56V */
    /* ADC 채널 : ADC1 */
    ADMUX =
        (1 << REFS1) |
        (1 << REFS0) |
        (1 << MUX0);


    /* ADC 활성화 */
    /* Prescaler : 128 */
    ADCSRA =
        (1 << ADEN)  |
        (1 << ADPS2) |
        (1 << ADPS1) |
        (1 << ADPS0);


    /* 초기 변환 결과 폐기 */
    ADCSRA |= (1 << ADSC);

    while (ADCSRA & (1 << ADSC));

    (void)ADC;
}


/* ADC 변환 */
static uint16_t TEMP_ReadADC(void)
{
    /* 변환 시작 */
    ADCSRA |= (1 << ADSC);

    /* 변환 완료 대기 */
    while (ADCSRA & (1 << ADSC));

    /* 10비트 ADC 결과 반환 */
    return ADC;
}


/* 온도 측정 : 0.1℃ 단위 */
uint16_t TEMP_ReadTenthsC(void)
{
    uint16_t adc_value;

    uint32_t temperature;


    adc_value = TEMP_ReadADC();


    /* ADC값 -> 0.1℃ */
    temperature =
        ((uint32_t)adc_value * 2560UL + 512UL) / 1024UL;


    return (uint16_t)temperature;
}