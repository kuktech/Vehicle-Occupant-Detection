#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include "common.h"

/* 온도센서 초기화 */
void TEMP_Init(void);

/* 온도 측정 : 0.1℃ 단위 반환 */
uint16_t TEMP_ReadTenthsC(void);

#endif