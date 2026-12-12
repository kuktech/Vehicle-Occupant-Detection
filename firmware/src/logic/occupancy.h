
#ifndef OCCUPANCY_H
#define OCCUPANCY_H

#include "common.h"
#include "drivers/sensors/ultrasonic.h"

/* 초음파 센서 내부 감지 필터 상태 */
typedef enum
{
    OCC_FILTER_CLEAR = 0,
    OCC_FILTER_CANDIDATE,
    OCC_FILTER_CONFIRMED
} OccupancyFilterStatus;

/* 초기화 */
void Occupancy_Init(void);

/* 초음파 센서 감지 필터 */
OccupancyFilterStatus Occupancy_Update(
    US_Status us_status,
    uint16_t distance_tenths_cm
);

/* 초음파 감지 후보 지속 시간 */
uint16_t Occupancy_GetElapsedTime(void);

/* 초음파 + PIR 최종 센서 융합 판정 */
OccupancyState Occupancy_Classify(
    US_Status us_status,
    OccupancyFilterStatus us_filter_status,
    uint8_t pir_detected
);

void Occupancy_ResetDetection(void);

#endif
