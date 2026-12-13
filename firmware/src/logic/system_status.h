#ifndef SYSTEM_STATUS_H
#define SYSTEM_STATUS_H

#include "common.h"

/* 시스템 상태 초기화 */
void SYSTEM_STATUS_Init(void);

/* 시동 ADC와 차량 문 상태를 이용해 시스템 모드 판정 */
SystemMode SYSTEM_STATUS_Update(
    uint16_t ignition_adc,
    uint8_t door_closed
);

/* 현재 시동 상태 반환 */
IgnitionState SYSTEM_STATUS_GetIgnition(void);

/* 현재 시스템 모드 반환 */
SystemMode SYSTEM_STATUS_GetMode(void);

#endif