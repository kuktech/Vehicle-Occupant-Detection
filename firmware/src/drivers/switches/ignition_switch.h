#ifndef IGNITION_SWITCH_H
#define IGNITION_SWITCH_H

#include "common.h"

/* 시동 스위치 ADC 입력 초기화 */
void IGNITION_Init(void);

/* ADC2 원시값 반환 */
uint16_t IGNITION_ReadADC(void);

/* ADC 원시값을 mV로 환산 */
uint16_t IGNITION_ReadVoltage_mV(void);

#endif