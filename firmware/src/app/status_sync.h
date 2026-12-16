#ifndef STATUS_SYNC_H
#define STATUS_SYNC_H

#include "common.h"

/* 현재 상태를 앱으로 전송 */
void STATUS_SYNC_Send(
    SystemMode mode,
    OccupancyState occupancy,
    uint16_t temperature,
    TemperatureState temperature_status,
    CollisionState collision_status
);

#endif