#ifndef TEMPERATURE_STATUS_H
#define TEMPERATURE_STATUS_H

#include "common.h"

/* 온도 상태 판정 초기화 */
void TEMP_STATUS_Init(void);

/* 온도 상태 갱신 */
TemperatureState TEMP_STATUS_Update(uint16_t temperature_tenths_c);

/* 현재 온도 상태 반환 */
TemperatureState TEMP_STATUS_Get(void);

#endif