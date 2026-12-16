#ifndef EVENT_SYNC_H
#define EVENT_SYNC_H

#include "common.h"

/* 이벤트 송신 모듈 초기화 */
void EVENT_SYNC_Init(void);

/* 현재 상태와 이전 상태를 비교하여 이벤트 송신 */
void EVENT_SYNC_Update(
    OccupancyState occupancy,
    TemperatureState temperature,
    CollisionState collision
);

/* 개별 이벤트 재감지를 위한 상태 초기화 */
void EVENT_SYNC_ResetSeat(void);
void EVENT_SYNC_ResetTemperature(void);
void EVENT_SYNC_ResetCollision(void);

/* 전체 이벤트 상태 초기화 */
void EVENT_SYNC_ResetAll(void);

#endif