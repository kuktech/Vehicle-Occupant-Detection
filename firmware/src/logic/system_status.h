#ifndef SYSTEM_STATUS_H
#define SYSTEM_STATUS_H

#include "common.h"

/* 시스템 상태 초기화 */
void SYSTEM_STATUS_Init(void);

/* 시동 상태와 차량 문 상태로 시스템 모드 판정 */
SystemMode SYSTEM_STATUS_Update(
    IgnitionState ignition,
    uint8_t door_closed,
    uint8_t schedule_allowed
);
/* 현재 시동 상태 */
IgnitionState SYSTEM_STATUS_GetIgnition(void);

/* 현재 시스템 모드 */
SystemMode SYSTEM_STATUS_GetMode(void);

#endif