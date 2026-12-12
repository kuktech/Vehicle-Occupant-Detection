#ifndef PC_MONITOR_H
#define PC_MONITOR_H

#include "common.h"
#include "drivers/sensors/ultrasonic.h"

/* PC 모니터 초기화 */
void PCMON_Init(void);

/* 센서 데이터 화면 갱신 */
void PCMON_Update(US_Status us_status,
                  uint16_t distance_cm,
                  uint8_t pir_state);

#endif